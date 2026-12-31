#include "slk_mapart.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static int slk_mapart_floor_div(int value, int divisor)
{
   int q = value/divisor;
   int r = value%divisor;

   if(r<0)
      q--;

   return q;
}

static bool slk_mapart_reserve(SlkMapart *mapart, int add)
{
   if(add<=0)
      return true;
   if(mapart->vertex_count+add<=mapart->vertex_capacity)
      return true;

   int capacity = mapart->vertex_capacity>0?mapart->vertex_capacity:512;
   while(capacity<mapart->vertex_count+add)
      capacity *= 2;

   SDL_Vertex *vertices = (SDL_Vertex *)realloc(mapart->vertices,(size_t)capacity*sizeof(*vertices));
   if(vertices==NULL)
      return false;

   mapart->vertices = vertices;
   mapart->vertex_capacity = capacity;

   return true;
}

static void slk_mapart_vertex(SlkMapart *mapart, float x, float y, SDL_FColor color)
{
   SDL_Vertex *v = &mapart->vertices[mapart->vertex_count];
   v->position.x = x;
   v->position.y = y;
   v->color = color;
   v->tex_coord.x = 0.0f;
   v->tex_coord.y = 0.0f;
   mapart->vertex_count++;
}

static void slk_mapart_rect(SlkMapart *mapart, float x, float y, float w, float h, SDL_FColor color)
{
   if(w<=0.0f||h<=0.0f||!slk_mapart_reserve(mapart,6))
      return;

   slk_mapart_vertex(mapart,x,y,color);
   slk_mapart_vertex(mapart,x+w,y,color);
   slk_mapart_vertex(mapart,x+w,y+h,color);
   slk_mapart_vertex(mapart,x,y,color);
   slk_mapart_vertex(mapart,x+w,y+h,color);
   slk_mapart_vertex(mapart,x,y+h,color);
}

void slk_mapart_init(SlkMapart *mapart)
{
   if(mapart!=NULL)
      memset(mapart,0,sizeof(*mapart));
}

void slk_mapart_free(SlkMapart *mapart)
{
   if(mapart==NULL)
      return;

   free(mapart->vertices);
   memset(mapart,0,sizeof(*mapart));
}

void slk_mapart_set_mask(SlkMapart *mapart, uint32_t mask)
{
   if(mapart!=NULL)
      mapart->mask = mask;
}

uint32_t slk_mapart_get_mask(const SlkMapart *mapart)
{
   return mapart!=NULL?mapart->mask:0;
}

void slk_mapart_set_grid_origin(SlkMapart *mapart, int x, int y)
{
   if(mapart==NULL)
      return;

   mapart->grid_origin_x = x;
   mapart->grid_origin_y = y;
}

void slk_mapart_coords(int block_x, int block_y, SlkMapartSample *sample)
{
   if(sample==NULL)
      return;

   memset(sample,0,sizeof(*sample));
   sample->block_x = block_x;
   sample->block_y = block_y;
   sample->subchunk_x = slk_mapart_floor_div(block_x,8);
   sample->subchunk_y = slk_mapart_floor_div(block_y,8);
   sample->chunk_x = slk_mapart_floor_div(block_x,16);
   sample->chunk_y = slk_mapart_floor_div(block_y,16);
   sample->chunk_local_x = block_x-sample->chunk_x*16;
   sample->chunk_local_y = block_y-sample->chunk_y*16;
   sample->map_x = slk_mapart_floor_div(block_x,128);
   sample->map_y = slk_mapart_floor_div(block_y,128);
   sample->palette_index = -1;
}

void slk_mapart_sample_color(SlkMapartSample *sample,
                             const uint8_t *indexed, int indexed_w, int indexed_h,
                             const uint32_t *palette, int palette_colors,
                             const uint32_t *rgba, int rgba_w, int rgba_h)
{
   if(sample==NULL)
      return;

   sample->has_color = false;
   if(sample->block_x>=0&&sample->block_y>=0)
   {
      if(indexed!=NULL&&sample->block_x<indexed_w&&sample->block_y<indexed_h)
      {
         int index = indexed[(size_t)sample->block_y*(size_t)indexed_w+(size_t)sample->block_x];
         sample->palette_index = index;
         if(palette!=NULL&&index>=0&&index<palette_colors)
         {
            sample->color = palette[index];
            sample->has_color = true;
         }
         return;
      }

      if(rgba!=NULL&&sample->block_x<rgba_w&&sample->block_y<rgba_h)
      {
         sample->color = rgba[(size_t)sample->block_y*(size_t)rgba_w+(size_t)sample->block_x];
         sample->has_color = true;
      }
   }
}

void slk_mapart_draw(SlkMapart *mapart, const SlkMapartDrawContext *context)
{
   if(mapart==NULL||context==NULL||context->renderer==NULL||context->world_w<=0||context->world_h<=0)
      return;

   const uint32_t grid_bits = SLK_MAPART_GRID_BLOCK|SLK_MAPART_GRID_SUBCHUNK|
                              SLK_MAPART_GRID_CHUNK|SLK_MAPART_GRID_MAP;
   if((mapart->mask&(grid_bits|SLK_MAPART_HIGHLIGHT))==0)
      return;

   SDL_Renderer *renderer = context->renderer;
   SlkViewport vp = context->viewport;
   SlkCamera cam = context->camera;
   SDL_BlendMode old_blend = SDL_BLENDMODE_NONE;
   SDL_GetRenderDrawBlendMode(renderer,&old_blend);
   SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);

   if((mapart->mask&SLK_MAPART_HIGHLIGHT)!=0&&context->cursor_valid)
   {
      double cx = context->cursor_x;
      double cy = context->cursor_y;
      if(cx>=0.0&&cy>=0.0&&cx<(double)context->world_w&&cy<(double)context->world_h)
      {
         int bx = (int)floor(cx);
         int by = (int)floor(cy);
         int sx = slk_mapart_floor_div(bx,8)*8;
         int sy = slk_mapart_floor_div(by,8)*8;
         int chx = slk_mapart_floor_div(bx,16)*16;
         int chy = slk_mapart_floor_div(by,16)*16;

         float x0 = (float)(vp.x+slk_camera_world_to_view_x(vp,&cam,(double)sx));
         float y0 = (float)(vp.y+slk_camera_world_to_view_y(vp,&cam,(double)sy));
         float x1 = (float)(vp.x+slk_camera_world_to_view_x(vp,&cam,(double)(sx+8)));
         float y1 = (float)(vp.y+slk_camera_world_to_view_y(vp,&cam,(double)(sy+8)));
         SDL_FRect fill = {x0,y0,x1-x0,y1-y0};
         SDL_SetRenderDrawColor(renderer,255,220,90,55);
         SDL_RenderFillRect(renderer,&fill);

         float cx0 = (float)(vp.x+slk_camera_world_to_view_x(vp,&cam,(double)chx));
         float cy0 = (float)(vp.y+slk_camera_world_to_view_y(vp,&cam,(double)chy));
         float cx1 = (float)(vp.x+slk_camera_world_to_view_x(vp,&cam,(double)(chx+16)));
         float cy1 = (float)(vp.y+slk_camera_world_to_view_y(vp,&cam,(double)(chy+16)));
         SDL_FRect outline = {cx0,cy0,cx1-cx0,cy1-cy0};
         SDL_SetRenderDrawColor(renderer,255,235,150,190);
         SDL_RenderRect(renderer,&outline);
      }
   }

   mapart->vertex_count = 0;
   if((mapart->mask&grid_bits)!=0)
   {
      static const int steps[4] = {1,8,16,128};
      static const uint32_t bits[4] = {SLK_MAPART_GRID_BLOCK,SLK_MAPART_GRID_SUBCHUNK,
                                       SLK_MAPART_GRID_CHUNK,SLK_MAPART_GRID_MAP};
      static const SDL_FColor colors[4] = {
         {255.0f/255.0f,255.0f/255.0f,255.0f/255.0f,60.0f/255.0f},
         {255.0f/255.0f,220.0f/255.0f,100.0f/255.0f,90.0f/255.0f},
         {80.0f/255.0f,220.0f/255.0f,255.0f/255.0f,135.0f/255.0f},
         {255.0f/255.0f,90.0f/255.0f,210.0f/255.0f,170.0f/255.0f}
      };

      double vis_x0,vis_y0,vis_x1,vis_y1;
      slk_camera_visible_world(vp,&cam,&vis_x0,&vis_y0,&vis_x1,&vis_y1);

      int clip_x0 = vp.x+(int)floor(slk_camera_world_to_view_x(vp,&cam,0.0));
      int clip_x1 = vp.x+(int)ceil(slk_camera_world_to_view_x(vp,&cam,(double)context->world_w));
      int clip_y0 = vp.y+(int)floor(slk_camera_world_to_view_y(vp,&cam,0.0));
      int clip_y1 = vp.y+(int)ceil(slk_camera_world_to_view_y(vp,&cam,(double)context->world_h));
      if(clip_x0<vp.x)
         clip_x0 = vp.x;
      if(clip_y0<vp.y)
         clip_y0 = vp.y;
      if(clip_x1>vp.x+vp.w)
         clip_x1 = vp.x+vp.w;
      if(clip_y1>vp.y+vp.h)
         clip_y1 = vp.y+vp.h;

      for(int level = 0;level<4;level++)
      {
         if((mapart->mask&bits[level])==0)
            continue;
         int step = steps[level];
         if((double)step*cam.zoom<6.0)
            continue;

         double xstart = (vis_x0-(double)mapart->grid_origin_x)/(double)step;
         double xend = (vis_x1-(double)mapart->grid_origin_x)/(double)step;
         long ix0 = (long)ceil(xstart);
         long ix1 = (long)floor(xend);
         for(long i = ix0;i<=ix1;i++)
         {
            double wx = (double)mapart->grid_origin_x+(double)i*(double)step;
            if(wx<=0.0||wx>=(double)context->world_w)
               continue;
            float sx = (float)floor(vp.x+slk_camera_world_to_view_x(vp,&cam,wx)+0.5);
            slk_mapart_rect(mapart,sx-0.5f,(float)clip_y0,1.0f,(float)(clip_y1-clip_y0),colors[level]);
         }

         double ystart = (vis_y0-(double)mapart->grid_origin_y)/(double)step;
         double yend = (vis_y1-(double)mapart->grid_origin_y)/(double)step;
         long iy0 = (long)ceil(ystart);
         long iy1 = (long)floor(yend);
         for(long i = iy0;i<=iy1;i++)
         {
            double wy = (double)mapart->grid_origin_y+(double)i*(double)step;
            if(wy<=0.0||wy>=(double)context->world_h)
               continue;
            float sy = (float)floor(vp.y+slk_camera_world_to_view_y(vp,&cam,wy)+0.5);
            slk_mapart_rect(mapart,(float)clip_x0,sy-0.5f,(float)(clip_x1-clip_x0),1.0f,colors[level]);
         }
      }

      if(mapart->vertex_count>0)
         SDL_RenderGeometry(renderer,NULL,mapart->vertices,mapart->vertex_count,NULL,0);
   }

   SDL_SetRenderDrawBlendMode(renderer,old_blend);
}
