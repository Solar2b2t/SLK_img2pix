#include "slk_canvas.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "HLH_gui.h"

struct SlkCanvas
{
   HLH_gui_element e;

   SDL_Texture *source_tex;
   int source_tex_w;
   int source_tex_h;
   const uint32_t *source_pixels;
   int source_w;
   int source_h;
   char image_key[1024];

   SDL_Texture *output_tex;
   int output_tex_w;
   int output_tex_h;
   const uint32_t *output_pixels;
   const uint8_t *output_indexed;
   const uint32_t *palette;
   int palette_colors;
   int output_w;
   int output_h;

   SlkCamera camera;
   //Split position is stored in world (image) space, not viewport space, so
   //zooming and panning keep the divider locked to the same image pixel.
   double split_x;
   bool split_valid;
   bool compare;
   bool needs_fit;
   bool pending_restore;
   SlkViewportRecord saved_view;

   bool panning;
   bool split_drag;
   bool space_down;
   bool cursor_valid;
   double cursor_x;
   double cursor_y;

   SlkMapart mapart;
   float reference_alpha;

   SlkCanvasCursorCallback cursor_callback;
   void *cursor_user;
   SlkCanvasViewCallback view_callback;
   void *view_user;
};

static int64_t slk_canvas_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static void slk_canvas_draw_compare_divider(SlkCanvas *canvas, SlkViewport vp, int middle);

static SlkViewport slk_canvas_viewport(const SlkCanvas *canvas)
{
   SlkViewport vp = {0,0,1,1};
   const HLH_gui_element *e = &canvas->e;
   int scale = HLH_gui_get_scale();
   int margin = 3*scale;
   int x = e->bounds.min[0]+e->window->translation[0];
   int y = e->bounds.min[1]+e->window->translation[1];
   int w = e->bounds.max[0]-e->bounds.min[0]-2*margin;
   int h = e->bounds.max[1]-e->bounds.min[1]-2*margin;

   if(w<1)
      w = 1;
   if(h<1)
      h = 1;

   vp.x = x+margin;
   vp.y = y+margin;
   vp.w = w;
   vp.h = h;

   return vp;
}

static void slk_canvas_world_size(const SlkCanvas *canvas, int *width, int *height)
{
   if(canvas->output_tex!=NULL)
   {
      *width = canvas->output_tex_w;
      *height = canvas->output_tex_h;
   }
   else
   {
      *width = canvas->source_tex_w;
      *height = canvas->source_tex_h;
   }
}

static bool slk_canvas_has_world(const SlkCanvas *canvas)
{
   return canvas->source_tex!=NULL||canvas->output_tex!=NULL;
}

static void slk_canvas_set_texture(SlkCanvas *canvas, SDL_Texture **texture,
                                   int *texture_w, int *texture_h,
                                   const uint32_t *pixels, int width, int height)
{
   SDL_Renderer *renderer = canvas->e.window->sdl_renderer;

   if(pixels==NULL||width<=0||height<=0)
   {
      if(*texture!=NULL)
         SDL_DestroyTexture(*texture);
      *texture = NULL;
      *texture_w = 0;
      *texture_h = 0;
      return;
   }

   if(*texture!=NULL&&(*texture_w!=width||*texture_h!=height))
   {
      SDL_DestroyTexture(*texture);
      *texture = NULL;
   }

   if(*texture==NULL)
   {
      *texture = SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,width,height);
      if(*texture==NULL)
      {
         *texture_w = 0;
         *texture_h = 0;
         return;
      }
      SDL_SetTextureScaleMode(*texture,SDL_SCALEMODE_NEAREST);
      SDL_SetTextureBlendMode(*texture,SDL_BLENDMODE_BLEND);
   }

   //SDL3 returns true on success. On failure the texture and its recorded
   //size must both be dropped; otherwise the canvas reports a world size
   //for a texture that can no longer be drawn (the old code left the new
   //texture alive with a zero size when the first update failed).
   if(!SDL_UpdateTexture(*texture,NULL,pixels,(int)((size_t)width*sizeof(uint32_t))))
   {
      SDL_DestroyTexture(*texture);
      *texture = NULL;
      *texture_w = 0;
      *texture_h = 0;
      return;
   }

   *texture_w = width;
   *texture_h = height;
}

static void slk_canvas_notify_view(SlkCanvas *canvas)
{
   if(canvas->view_callback==NULL)
      return;

   int world_w,world_h;
   slk_canvas_world_size(canvas,&world_w,&world_h);
   if(world_w<=0||world_h<=0)
      return;

   SlkViewport vp = slk_canvas_viewport(canvas);
   SlkViewportRecord record;
   slk_viewport_record_from_camera(&record,vp,&canvas->camera,world_w,world_h,
                                   canvas->source_w,canvas->source_h,canvas->image_key);
   if(record.valid)
      canvas->view_callback(canvas->view_user,&record);
}

static void slk_canvas_apply_pending_fit(SlkCanvas *canvas)
{
   int world_w,world_h;
   slk_canvas_world_size(canvas,&world_w,&world_h);
   if(world_w<=0||world_h<=0)
      return;

   SlkViewport vp = slk_canvas_viewport(canvas);
   bool applied = false;
   if(canvas->pending_restore)
   {
      applied = slk_camera_apply_record(&canvas->camera,vp,world_w,world_h,&canvas->saved_view);
   }
   if(!applied)
      slk_camera_fit(&canvas->camera,vp,world_w,world_h);

   canvas->needs_fit = false;
   canvas->pending_restore = false;
   slk_canvas_notify_view(canvas);
}

static void slk_canvas_source_world_rect(const SlkCanvas *canvas, double *x, double *y,
                                         double *w, double *h)
{
   int world_w,world_h;
   slk_canvas_world_size(canvas,&world_w,&world_h);
   *x = 0.0;
   *y = 0.0;
   *w = (double)world_w;
   *h = (double)world_h;

   if(canvas->output_tex==NULL||canvas->source_tex==NULL||canvas->source_tex_w<=0||canvas->source_tex_h<=0)
      return;

   double sx = (double)world_w/(double)canvas->source_tex_w;
   double sy = (double)world_h/(double)canvas->source_tex_h;
   double scale = sx<sy?sx:sy;
   *w = (double)canvas->source_tex_w*scale;
   *h = (double)canvas->source_tex_h*scale;
   *x = ((double)world_w-*w)*0.5;
   *y = ((double)world_h-*h)*0.5;
}

static void slk_canvas_draw_world_texture(SlkCanvas *canvas, SDL_Texture *texture,
                                          double wx, double wy, double ww, double wh,
                                          SlkViewport vp)
{
   if(texture==NULL||ww<=0.0||wh<=0.0)
      return;

   SDL_Renderer *renderer = canvas->e.window->sdl_renderer;
   SDL_FRect dst;
   dst.x = (float)((double)vp.x+slk_camera_world_to_view_x(vp,&canvas->camera,wx));
   dst.y = (float)((double)vp.y+slk_camera_world_to_view_y(vp,&canvas->camera,wy));
   dst.w = (float)(ww*canvas->camera.zoom);
   dst.h = (float)(wh*canvas->camera.zoom);
   SDL_RenderTexture(renderer,texture,NULL,&dst);
}

static void slk_canvas_request_redraw(SlkCanvas *canvas)
{
   HLH_gui_element_redraw(&canvas->e);
}

static void slk_canvas_update_cursor(SlkCanvas *canvas, const SlkViewport *vp,
                                     double absolute_x, double absolute_y)
{
   int world_w,world_h;
   slk_canvas_world_size(canvas,&world_w,&world_h);

   bool inside = vp!=NULL&&world_w>0&&world_h>0&&
                 absolute_x>=(double)vp->x&&absolute_y>=(double)vp->y&&
                 absolute_x<(double)(vp->x+vp->w)&&absolute_y<(double)(vp->y+vp->h);

   bool old_valid = canvas->cursor_valid;
   double old_x = canvas->cursor_x;
   double old_y = canvas->cursor_y;

   if(inside)
   {
      double view_x = absolute_x-(double)vp->x;
      double view_y = absolute_y-(double)vp->y;
      canvas->cursor_x = slk_camera_view_to_world_x(*vp,&canvas->camera,view_x);
      canvas->cursor_y = slk_camera_view_to_world_y(*vp,&canvas->camera,view_y);
      canvas->cursor_valid = canvas->cursor_x>=0.0&&canvas->cursor_y>=0.0&&
                             canvas->cursor_x<(double)world_w&&canvas->cursor_y<(double)world_h;
   }
   else
   {
      canvas->cursor_valid = false;
   }

   if((canvas->mapart.mask&SLK_MAPART_HIGHLIGHT)!=0&&
      (old_valid!=canvas->cursor_valid||
       (canvas->cursor_valid&&(floor(old_x)!=floor(canvas->cursor_x)||floor(old_y)!=floor(canvas->cursor_y)))))
      slk_canvas_request_redraw(canvas);

   if(canvas->cursor_callback!=NULL&&(canvas->mapart.mask&SLK_MAPART_COORDS)!=0)
   {
      SlkMapartSample sample;
      memset(&sample,0,sizeof(sample));
      if(canvas->cursor_valid)
      {
         int bx = (int)floor(canvas->cursor_x);
         int by = (int)floor(canvas->cursor_y);
         slk_mapart_coords(bx,by,&sample);
         sample.world_x = bx;
         sample.world_y = by;
         if(canvas->output_tex!=NULL)
         {
            slk_mapart_sample_color(&sample,canvas->output_indexed,canvas->output_w,canvas->output_h,
                                    canvas->palette,canvas->palette_colors,
                                    canvas->output_pixels,canvas->output_w,canvas->output_h);
         }
         else
         {
            slk_mapart_sample_color(&sample,NULL,0,0,NULL,0,
                                    canvas->source_pixels,canvas->source_w,canvas->source_h);
         }
      }
      canvas->cursor_callback(canvas->cursor_user,&sample,inside&&canvas->cursor_valid);
   }
}

static bool slk_canvas_pointer_to_pixels(const SlkCanvas *canvas, const HLH_gui_mouse *mouse,
                                         double *x, double *y)
{
   int window_w = 0;
   int window_h = 0;
   int pixel_w = 0;
   int pixel_h = 0;
   SDL_GetWindowSize(canvas->e.window->sdl_window,&window_w,&window_h);
   SDL_GetWindowSizeInPixels(canvas->e.window->sdl_window,&pixel_w,&pixel_h);

   double sx = window_w>0?(double)pixel_w/(double)window_w:1.0;
   double sy = window_h>0?(double)pixel_h/(double)window_h:1.0;
   *x = (double)mouse->pos[0]*sx;
   *y = (double)mouse->pos[1]*sy;

   return true;
}

static void slk_canvas_mouse_relative(const SlkCanvas *canvas, const HLH_gui_mouse *mouse,
                                      double *x, double *y)
{
   int window_w = 0;
   int window_h = 0;
   int pixel_w = 0;
   int pixel_h = 0;
   SDL_GetWindowSize(canvas->e.window->sdl_window,&window_w,&window_h);
   SDL_GetWindowSizeInPixels(canvas->e.window->sdl_window,&pixel_w,&pixel_h);

   double sx = window_w>0?(double)pixel_w/(double)window_w:1.0;
   double sy = window_h>0?(double)pixel_h/(double)window_h:1.0;
   *x = (double)mouse->rel[0]*sx;
   *y = (double)mouse->rel[1]*sy;
}

//Draw the before/after comparison divider as one clean straight line.
//A dark halo keeps the white core readable over both bright and dark images.
static void slk_canvas_draw_compare_divider(SlkCanvas *canvas, SlkViewport vp, int middle)
{
   if(canvas==NULL)
      return;

   int scale = HLH_gui_get_scale();
   if(scale<1)
      scale = 1;

   int top = vp.y;
   int bottom = vp.y+vp.h;
   int halo = 2*scale;
   int white = scale;
   HLH_gui_draw_rectangle_fill(&canvas->e,HLH_gui_rect_make(middle-halo,top,middle+halo,bottom),0xff000000);
   HLH_gui_draw_rectangle_fill(&canvas->e,HLH_gui_rect_make(middle-white,top,middle+white,bottom),0xffffffff);
}

static int64_t slk_canvas_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   SlkCanvas *canvas = (SlkCanvas *)e;

   if(msg==HLH_GUI_MSG_GET_WIDTH||msg==HLH_GUI_MSG_GET_HEIGHT)
      return 6*HLH_gui_get_scale();

   if(msg==HLH_GUI_MSG_MOUSE)
   {
      HLH_gui_mouse *m = (HLH_gui_mouse *)dp;
      SlkViewport vp = slk_canvas_viewport(canvas);
      double px,py;
      slk_canvas_pointer_to_pixels(canvas,m,&px,&py);

      bool in_view = px>=(double)vp.x&&py>=(double)vp.y&&
                     px<(double)(vp.x+vp.w)&&py<(double)(vp.y+vp.h);
      double view_x = px-(double)vp.x;
      double view_y = py-(double)vp.y;

      slk_canvas_update_cursor(canvas,in_view?&vp:NULL,px,py);

      bool captured = canvas->panning||canvas->split_drag;
      if(m->wheel!=0.0f&&in_view)
      {
         int world_w,world_h;
         slk_canvas_world_size(canvas,&world_w,&world_h);
         if(world_w>0&&world_h>0)
         {
            double anchor_x = view_x;
            double anchor_y = view_y;
            double factor = exp2((double)m->wheel*0.25);
            slk_camera_zoom_at(&canvas->camera,vp,world_w,world_h,anchor_x,anchor_y,factor);
            slk_canvas_notify_view(canvas);
            m->handled = true;
            slk_canvas_request_redraw(canvas);
         }

         return captured?1:0;
      }

      bool pan_button = (m->button&HLH_GUI_MOUSE_MIDDLE)!=0||
                        (canvas->space_down&&(m->button&HLH_GUI_MOUSE_LEFT)!=0);
      bool split_button = (m->button&(HLH_GUI_MOUSE_LEFT|HLH_GUI_MOUSE_RIGHT))!=0;

      if(pan_button)
      {
         double rx,ry;
         slk_canvas_mouse_relative(canvas,m,&rx,&ry);
         if(canvas->panning&&(rx!=0.0||ry!=0.0))
         {
            int world_w,world_h;
            slk_canvas_world_size(canvas,&world_w,&world_h);
            slk_camera_pan_screen(&canvas->camera,vp,world_w,world_h,rx,ry);
            slk_canvas_notify_view(canvas);
            slk_canvas_request_redraw(canvas);
         }
         canvas->panning = true;
         canvas->split_drag = false;
         m->handled = true;
         return 1;
      }

      if(split_button&&canvas->compare&&canvas->output_tex!=NULL&&in_view)
      {
         int world_w,world_h;
         slk_canvas_world_size(canvas,&world_w,&world_h);
         if(world_w>0)
         {
            double wx = slk_camera_view_to_world_x(vp,&canvas->camera,view_x);
            if(wx<0.0)
               wx = 0.0;
            if(wx>(double)world_w)
               wx = (double)world_w;
            if(!canvas->split_valid||canvas->split_x!=wx)
            {
               canvas->split_x = wx;
               canvas->split_valid = true;
               slk_canvas_request_redraw(canvas);
            }
         }
         canvas->split_drag = true;
         canvas->panning = false;
         m->handled = true;
         return 1;
      }

      if(!pan_button&&!split_button)
      {
         canvas->panning = false;
         canvas->split_drag = false;
      }

      return 0;
   }

   if(msg==HLH_GUI_MSG_BUTTON_DOWN)
   {
      if(di==SDL_SCANCODE_SPACE)
         canvas->space_down = true;
      else if(di==SDL_SCANCODE_HOME)
      {
         slk_canvas_reset_view(canvas);
      }
      return 0;
   }

   if(msg==HLH_GUI_MSG_BUTTON_UP)
   {
      if(di==SDL_SCANCODE_SPACE)
         canvas->space_down = false;
      return 0;
   }

   if(msg==HLH_GUI_MSG_DRAW)
   {
      int world_w,world_h;
      slk_canvas_world_size(canvas,&world_w,&world_h);
      if(canvas->needs_fit)
         slk_canvas_apply_pending_fit(canvas);

      HLH_gui_rect bounds = canvas->e.bounds;
      int scale = HLH_gui_get_scale();
      HLH_gui_draw_rectangle_fill(&canvas->e,bounds,HLH_gui_theme_current.bg);
      HLH_gui_draw_rectangle_fill(&canvas->e,HLH_gui_rect_make(bounds.min[0]+scale,bounds.min[1]+2*scale,bounds.min[0]+2*scale,bounds.max[1]-2*scale),HLH_gui_theme_current.bevel_dark);
      HLH_gui_draw_rectangle_fill(&canvas->e,HLH_gui_rect_make(bounds.min[0]+scale,bounds.max[1]-2*scale,bounds.max[0]-2*scale,bounds.max[1]-scale),HLH_gui_theme_current.bevel_dark);
      HLH_gui_draw_rectangle_fill(&canvas->e,HLH_gui_rect_make(bounds.max[0]-2*scale,bounds.min[1]+2*scale,bounds.max[0]-scale,bounds.max[1]-2*scale),HLH_gui_theme_current.bevel_light);
      HLH_gui_draw_rectangle_fill(&canvas->e,HLH_gui_rect_make(bounds.min[0]+2*scale,bounds.min[1]+scale,bounds.max[0]-scale,bounds.min[1]+2*scale),HLH_gui_theme_current.bevel_light);

      if(!slk_canvas_has_world(canvas))
         return 0;

      SDL_Renderer *renderer = canvas->e.window->sdl_renderer;
      SlkViewport vp = slk_canvas_viewport(canvas);
      SDL_Rect viewport_clip = {vp.x,vp.y,vp.w,vp.h};
      SDL_Rect old_clip;
      SDL_GetRenderClipRect(renderer,&old_clip);
      SDL_SetRenderClipRect(renderer,&viewport_clip);

      double source_x,source_y,source_w,source_h;
      slk_canvas_source_world_rect(canvas,&source_x,&source_y,&source_w,&source_h);

      //Project the world-anchored split into viewport pixels once; the same
      //value is used for clipping and for drawing the divider/handle.
      int split_middle = vp.x+vp.w/2;
      if(canvas->output_tex!=NULL&&canvas->compare)
      {
         if(!canvas->split_valid)
         {
            canvas->split_x = (double)world_w*0.5;
            canvas->split_valid = true;
         }
         double split_view_x = slk_camera_world_to_view_x(vp,&canvas->camera,canvas->split_x);
         split_middle = vp.x+(int)floor(split_view_x+0.5);
      }

      if(canvas->output_tex==NULL)
      {
         slk_canvas_draw_world_texture(canvas,canvas->source_tex,source_x,source_y,source_w,source_h,vp);
      }
      else if(canvas->compare)
      {
         int middle = split_middle;
         if(middle<vp.x)
            middle = vp.x;
         if(middle>vp.x+vp.w)
            middle = vp.x+vp.w;

         if(middle>vp.x)
         {
            SDL_Rect left = {vp.x,vp.y,middle-vp.x,vp.h};
            SDL_SetRenderClipRect(renderer,&left);
            slk_canvas_draw_world_texture(canvas,canvas->source_tex,source_x,source_y,source_w,source_h,vp);
            if((canvas->mapart.mask&SLK_MAPART_REFERENCE_ALPHA)!=0&&canvas->source_tex!=NULL&&canvas->reference_alpha>0.0f)
            {
               SDL_SetTextureAlphaModFloat(canvas->source_tex,canvas->reference_alpha);
               slk_canvas_draw_world_texture(canvas,canvas->source_tex,source_x,source_y,source_w,source_h,vp);
               SDL_SetTextureAlphaModFloat(canvas->source_tex,1.0f);
            }
         }
         if(middle<vp.x+vp.w)
         {
            SDL_Rect right = {middle,vp.y,vp.x+vp.w-middle,vp.h};
            SDL_SetRenderClipRect(renderer,&right);
            slk_canvas_draw_world_texture(canvas,canvas->output_tex,0.0,0.0,(double)world_w,(double)world_h,vp);
            if((canvas->mapart.mask&SLK_MAPART_REFERENCE_ALPHA)!=0&&canvas->source_tex!=NULL&&canvas->reference_alpha>0.0f)
            {
               SDL_SetTextureAlphaModFloat(canvas->source_tex,canvas->reference_alpha);
               slk_canvas_draw_world_texture(canvas,canvas->source_tex,source_x,source_y,source_w,source_h,vp);
               SDL_SetTextureAlphaModFloat(canvas->source_tex,1.0f);
            }
         }
         SDL_SetRenderClipRect(renderer,&viewport_clip);
      }
      else
      {
         slk_canvas_draw_world_texture(canvas,canvas->output_tex,0.0,0.0,(double)world_w,(double)world_h,vp);
         if((canvas->mapart.mask&SLK_MAPART_REFERENCE_ALPHA)!=0&&canvas->source_tex!=NULL&&canvas->reference_alpha>0.0f)
         {
            SDL_SetTextureAlphaModFloat(canvas->source_tex,canvas->reference_alpha);
            slk_canvas_draw_world_texture(canvas,canvas->source_tex,source_x,source_y,source_w,source_h,vp);
            SDL_SetTextureAlphaModFloat(canvas->source_tex,1.0f);
         }
      }

      if((canvas->mapart.mask&(SLK_MAPART_GRID_BLOCK|SLK_MAPART_GRID_SUBCHUNK|
                               SLK_MAPART_GRID_CHUNK|SLK_MAPART_GRID_MAP|
                               SLK_MAPART_HIGHLIGHT))!=0)
      {
         SlkMapartDrawContext mapctx;
         mapctx.renderer = renderer;
         mapctx.viewport = vp;
         mapctx.camera = canvas->camera;
         mapctx.world_w = world_w;
         mapctx.world_h = world_h;
         mapctx.cursor_valid = canvas->cursor_valid;
         mapctx.cursor_x = canvas->cursor_x;
         mapctx.cursor_y = canvas->cursor_y;
         slk_mapart_draw(&canvas->mapart,&mapctx);
      }

      //Draw the divider while the viewport clip is still active, then
      //restore the previous clip. Restoring an empty/zero clip with
      //SDL_SetRenderClipRect() keeps clipping enabled with an empty region,
      //which silently discarded the divider; a zero-area old clip means
      //clipping was disabled, so restore it with NULL instead.
      if(canvas->compare&&canvas->output_tex!=NULL)
      {
         int middle = split_middle;
         if(middle>=vp.x&&middle<=vp.x+vp.w)
            slk_canvas_draw_compare_divider(canvas,vp,middle);
      }

      if(old_clip.w>0&&old_clip.h>0)
         SDL_SetRenderClipRect(renderer,&old_clip);
      else
         SDL_SetRenderClipRect(renderer,NULL);

      return 0;
   }

   if(msg==HLH_GUI_MSG_DESTROY)
   {
      slk_mapart_free(&canvas->mapart);
      if(canvas->source_tex!=NULL)
         SDL_DestroyTexture(canvas->source_tex);
      if(canvas->output_tex!=NULL)
         SDL_DestroyTexture(canvas->output_tex);
      canvas->source_tex = NULL;
      canvas->output_tex = NULL;
   }

   return 0;
}

SlkCanvas *slk_canvas_create(HLH_gui_element *parent, HLH_gui_flags flags)
{
   SlkCanvas *canvas = (SlkCanvas *)HLH_gui_element_create(sizeof(*canvas),parent,flags,slk_canvas_msg);
   if(canvas==NULL)
      return NULL;

   canvas->e.type = HLH_GUI_USER+1;
   canvas->camera.zoom = 1.0;
   canvas->split_x = 0.0;
   canvas->split_valid = false;
   canvas->compare = true;
   canvas->reference_alpha = 0.5f;
   canvas->needs_fit = true;
   slk_mapart_init(&canvas->mapart);
   slk_mapart_set_mask(&canvas->mapart,SLK_MAPART_COMPARE);

   return canvas;
}

void slk_canvas_destroy(SlkCanvas *canvas)
{
   if(canvas!=NULL)
      HLH_gui_element_destroy(&canvas->e);
}

void slk_canvas_set_source(SlkCanvas *canvas, const uint32_t *pixels, int width, int height,
                           const char *image_key)
{
   if(canvas==NULL)
      return;

   bool same_image = canvas->source_tex!=NULL&&canvas->source_w==width&&canvas->source_h==height&&
                     image_key!=NULL&&strncmp(canvas->image_key,image_key,sizeof(canvas->image_key))==0;
   if(!same_image)
   {
      canvas->needs_fit = true;
      canvas->pending_restore = slk_viewport_record_equal_image(&canvas->saved_view,image_key,width,height);
      canvas->cursor_valid = false;
      canvas->split_valid = false;
      slk_canvas_clear_output(canvas);
   }

   slk_canvas_set_texture(canvas,&canvas->source_tex,&canvas->source_tex_w,&canvas->source_tex_h,
                          pixels,width,height);
   canvas->source_pixels = pixels;
   canvas->source_w = width;
   canvas->source_h = height;
   if(image_key!=NULL)
      snprintf(canvas->image_key,sizeof(canvas->image_key),"%s",image_key);
   else
      canvas->image_key[0] = '\0';

   if(!slk_canvas_has_world(canvas))
      canvas->needs_fit = true;

   slk_canvas_request_redraw(canvas);
}

void slk_canvas_set_output(SlkCanvas *canvas, const uint32_t *pixels,
                           const uint8_t *indexed, const uint32_t *palette, int palette_colors,
                           int width, int height)
{
   if(canvas==NULL)
      return;

   slk_canvas_set_texture(canvas,&canvas->output_tex,&canvas->output_tex_w,&canvas->output_tex_h,
                          pixels,width,height);
   canvas->output_pixels = pixels;
   canvas->output_indexed = indexed;
   canvas->palette = palette;
   canvas->palette_colors = palette_colors;
   canvas->output_w = width;
   canvas->output_h = height;

   slk_canvas_request_redraw(canvas);
}

void slk_canvas_clear_output(SlkCanvas *canvas)
{
   if(canvas==NULL)
      return;

   if(canvas->output_tex!=NULL)
      SDL_DestroyTexture(canvas->output_tex);
   canvas->output_tex = NULL;
   canvas->output_tex_w = 0;
   canvas->output_tex_h = 0;
   canvas->output_pixels = NULL;
   canvas->output_indexed = NULL;
   canvas->palette = NULL;
   canvas->palette_colors = 0;
   canvas->output_w = 0;
   canvas->output_h = 0;
   slk_canvas_request_redraw(canvas);
}

void slk_canvas_set_saved_view(SlkCanvas *canvas, const SlkViewportRecord *record)
{
   if(canvas==NULL)
      return;

   if(record!=NULL)
      canvas->saved_view = *record;
   else
      slk_viewport_record_clear(&canvas->saved_view);
}

bool slk_canvas_get_view(SlkCanvas *canvas, SlkViewportRecord *record)
{
   if(canvas==NULL||record==NULL)
      return false;

   int world_w,world_h;
   slk_canvas_world_size(canvas,&world_w,&world_h);
   if(world_w<=0||world_h<=0)
      return false;

   if(canvas->needs_fit)
      slk_canvas_apply_pending_fit(canvas);

   SlkViewport vp = slk_canvas_viewport(canvas);
   slk_viewport_record_from_camera(record,vp,&canvas->camera,world_w,world_h,
                                   canvas->source_w,canvas->source_h,canvas->image_key);

   return record->valid;
}

void slk_canvas_reset_view(SlkCanvas *canvas)
{
   if(canvas==NULL)
      return;

   int world_w,world_h;
   slk_canvas_world_size(canvas,&world_w,&world_h);
   if(world_w<=0||world_h<=0)
      return;

   SlkViewport vp = slk_canvas_viewport(canvas);
   slk_camera_fit(&canvas->camera,vp,world_w,world_h);
   canvas->needs_fit = false;
   canvas->pending_restore = false;
   slk_canvas_notify_view(canvas);
   slk_canvas_request_redraw(canvas);
}

void slk_canvas_set_mapart_mask(SlkCanvas *canvas, uint32_t mask)
{
   if(canvas==NULL)
      return;

   slk_mapart_set_mask(&canvas->mapart,mask);
   slk_canvas_request_redraw(canvas);
}

uint32_t slk_canvas_get_mapart_mask(const SlkCanvas *canvas)
{
   return canvas!=NULL?slk_mapart_get_mask(&canvas->mapart):0;
}

void slk_canvas_set_mapart_grid_origin(SlkCanvas *canvas, int x, int y)
{
   if(canvas==NULL)
      return;

   slk_mapart_set_grid_origin(&canvas->mapart,x,y);
   slk_canvas_request_redraw(canvas);
}

void slk_canvas_set_reference_alpha(SlkCanvas *canvas, float alpha)
{
   if(canvas==NULL)
      return;

   if(alpha<0.0f)
      alpha = 0.0f;
   if(alpha>1.0f)
      alpha = 1.0f;
   canvas->reference_alpha = alpha;
   slk_canvas_request_redraw(canvas);
}

float slk_canvas_get_reference_alpha(const SlkCanvas *canvas)
{
   return canvas!=NULL?canvas->reference_alpha:0.0f;
}

void slk_canvas_set_compare(SlkCanvas *canvas, bool compare)
{
   if(canvas==NULL)
      return;

   canvas->compare = compare;
   slk_canvas_request_redraw(canvas);
}

bool slk_canvas_get_compare(const SlkCanvas *canvas)
{
   return canvas!=NULL&&canvas->compare;
}

void slk_canvas_set_cursor_callback(SlkCanvas *canvas, SlkCanvasCursorCallback callback, void *user)
{
   if(canvas==NULL)
      return;

   canvas->cursor_callback = callback;
   canvas->cursor_user = user;
}

void slk_canvas_set_view_callback(SlkCanvas *canvas, SlkCanvasViewCallback callback, void *user)
{
   if(canvas==NULL)
      return;

   canvas->view_callback = callback;
   canvas->view_user = user;
}
