#include "slk_camera.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define SLK_CAMERA_HARD_MIN_ZOOM 0.0005
#define SLK_CAMERA_HARD_MAX_ZOOM 64.0

static bool slk_camera_finite(double v)
{
   return isfinite(v)!=0;
}

static double slk_camera_min_zoom(SlkViewport vp, int world_w, int world_h)
{
   double fit = slk_camera_fit_zoom(vp,world_w,world_h);
   double minimum = fit>0.0?fit*0.5:SLK_CAMERA_HARD_MIN_ZOOM;

   if(minimum<SLK_CAMERA_HARD_MIN_ZOOM)
      minimum = SLK_CAMERA_HARD_MIN_ZOOM;

   return minimum;
}

static double slk_camera_max_zoom(SlkViewport vp, int world_w, int world_h)
{
   double fit = slk_camera_fit_zoom(vp,world_w,world_h);

   return fit>SLK_CAMERA_HARD_MAX_ZOOM?fit:SLK_CAMERA_HARD_MAX_ZOOM;
}

double slk_camera_fit_zoom(SlkViewport vp, int world_w, int world_h)
{
   if(vp.w<=0||vp.h<=0||world_w<=0||world_h<=0)
      return 1.0;

   double zx = (double)vp.w/(double)world_w;
   double zy = (double)vp.h/(double)world_h;

   return zx<zy?zx:zy;
}

void slk_camera_fit(SlkCamera *cam, SlkViewport vp, int world_w, int world_h)
{
   if(cam==NULL)
      return;

   cam->zoom = slk_camera_fit_zoom(vp,world_w,world_h);
   cam->cx = (double)world_w*0.5;
   cam->cy = (double)world_h*0.5;
   slk_camera_clamp(cam,vp,world_w,world_h);
}

void slk_camera_clamp(SlkCamera *cam, SlkViewport vp, int world_w, int world_h)
{
   if(cam==NULL)
      return;

   if(world_w<=0||world_h<=0||vp.w<=0||vp.h<=0)
   {
      cam->zoom = 1.0;
      cam->cx = 0.0;
      cam->cy = 0.0;
      return;
   }

   double zmin = slk_camera_min_zoom(vp,world_w,world_h);
   double zmax = slk_camera_max_zoom(vp,world_w,world_h);

   if(!slk_camera_finite(cam->zoom)||cam->zoom<=0.0)
      cam->zoom = slk_camera_fit_zoom(vp,world_w,world_h);
   if(cam->zoom<zmin)
      cam->zoom = zmin;
   if(cam->zoom>zmax)
      cam->zoom = zmax;

   double half_w = (double)vp.w/(2.0*cam->zoom);
   double half_h = (double)vp.h/(2.0*cam->zoom);

   if((double)world_w*cam->zoom<=(double)vp.w)
   {
      double slack = half_w-(double)world_w*0.5;
      if(cam->cx<(double)world_w*0.5-slack)
         cam->cx = (double)world_w*0.5-slack;
      if(cam->cx>(double)world_w*0.5+slack)
         cam->cx = (double)world_w*0.5+slack;
   }
   else
   {
      if(cam->cx<half_w)
         cam->cx = half_w;
      if(cam->cx>(double)world_w-half_w)
         cam->cx = (double)world_w-half_w;
   }

   if((double)world_h*cam->zoom<=(double)vp.h)
   {
      double slack = half_h-(double)world_h*0.5;
      if(cam->cy<(double)world_h*0.5-slack)
         cam->cy = (double)world_h*0.5-slack;
      if(cam->cy>(double)world_h*0.5+slack)
         cam->cy = (double)world_h*0.5+slack;
   }
   else
   {
      if(cam->cy<half_h)
         cam->cy = half_h;
      if(cam->cy>(double)world_h-half_h)
         cam->cy = (double)world_h-half_h;
   }
}

double slk_camera_view_to_world_x(SlkViewport vp, const SlkCamera *cam, double view_x)
{
   return cam->cx+(view_x-(double)vp.w*0.5)/cam->zoom;
}

double slk_camera_view_to_world_y(SlkViewport vp, const SlkCamera *cam, double view_y)
{
   return cam->cy+(view_y-(double)vp.h*0.5)/cam->zoom;
}

double slk_camera_world_to_view_x(SlkViewport vp, const SlkCamera *cam, double world_x)
{
   return (world_x-cam->cx)*cam->zoom+(double)vp.w*0.5;
}

double slk_camera_world_to_view_y(SlkViewport vp, const SlkCamera *cam, double world_y)
{
   return (world_y-cam->cy)*cam->zoom+(double)vp.h*0.5;
}

void slk_camera_zoom_at(SlkCamera *cam, SlkViewport vp, int world_w, int world_h,
                        double view_x, double view_y, double factor)
{
   if(cam==NULL||!slk_camera_finite(factor)||factor<=0.0)
      return;

   double wx = slk_camera_view_to_world_x(vp,cam,view_x);
   double wy = slk_camera_view_to_world_y(vp,cam,view_y);
   cam->zoom *= factor;
   cam->cx = wx-(view_x-(double)vp.w*0.5)/cam->zoom;
   cam->cy = wy-(view_y-(double)vp.h*0.5)/cam->zoom;
   slk_camera_clamp(cam,vp,world_w,world_h);
}

void slk_camera_pan_screen(SlkCamera *cam, SlkViewport vp, int world_w, int world_h,
                           double screen_dx, double screen_dy)
{
   if(cam==NULL)
      return;

   cam->cx -= screen_dx/cam->zoom;
   cam->cy -= screen_dy/cam->zoom;
   slk_camera_clamp(cam,vp,world_w,world_h);
}

void slk_camera_pan_world(SlkCamera *cam, SlkViewport vp, int world_w, int world_h,
                          double world_dx, double world_dy)
{
   if(cam==NULL)
      return;

   cam->cx -= world_dx;
   cam->cy -= world_dy;
   slk_camera_clamp(cam,vp,world_w,world_h);
}

void slk_camera_visible_world(SlkViewport vp, const SlkCamera *cam,
                              double *x0, double *y0, double *x1, double *y1)
{
   double left = slk_camera_view_to_world_x(vp,cam,0.0);
   double top = slk_camera_view_to_world_y(vp,cam,0.0);
   double right = slk_camera_view_to_world_x(vp,cam,(double)vp.w);
   double bottom = slk_camera_view_to_world_y(vp,cam,(double)vp.h);

   if(x0!=NULL)
      *x0 = left;
   if(y0!=NULL)
      *y0 = top;
   if(x1!=NULL)
      *x1 = right;
   if(y1!=NULL)
      *y1 = bottom;
}

void slk_viewport_record_clear(SlkViewportRecord *record)
{
   if(record!=NULL)
      memset(record,0,sizeof(*record));
}

void slk_viewport_record_from_camera(SlkViewportRecord *record, SlkViewport vp,
                                     const SlkCamera *cam, int world_w, int world_h,
                                     int source_w, int source_h, const char *image_key)
{
   if(record==NULL)
      return;

   memset(record,0,sizeof(*record));
   if(cam==NULL||world_w<=0||world_h<=0||source_w<=0||source_h<=0)
      return;

   double fit = slk_camera_fit_zoom(vp,world_w,world_h);
   if(fit<=0.0||cam->zoom<=0.0||!slk_camera_finite(cam->cx)||
      !slk_camera_finite(cam->cy)||!slk_camera_finite(cam->zoom))
      return;

   record->source_w = source_w;
   record->source_h = source_h;
   record->image_w = world_w;
   record->image_h = world_h;
   record->cx_norm = cam->cx/(double)world_w;
   record->cy_norm = cam->cy/(double)world_h;
   record->zoom_log2 = log2(cam->zoom/fit);
   if(image_key!=NULL)
      snprintf(record->image_key,sizeof(record->image_key),"%s",image_key);
   record->valid = true;
   record->valid = slk_viewport_record_valid(record);
}

bool slk_viewport_record_valid(const SlkViewportRecord *record)
{
   if(record==NULL||!record->valid)
      return false;
   if(record->source_w<=0||record->source_h<=0||record->image_w<=0||record->image_h<=0)
      return false;
   if(!slk_camera_finite(record->cx_norm)||!slk_camera_finite(record->cy_norm)||
      !slk_camera_finite(record->zoom_log2))
      return false;
   if(record->cx_norm<-0.001||record->cx_norm>1.001)
      return false;
   if(record->cy_norm<-0.001||record->cy_norm>1.001)
      return false;
   if(record->zoom_log2<-24.0||record->zoom_log2>24.0)
      return false;

   return true;
}

bool slk_viewport_record_equal_image(const SlkViewportRecord *record,
                                     const char *image_key, int image_w, int image_h)
{
   if(!slk_viewport_record_valid(record))
      return false;
   if(record->source_w!=image_w||record->source_h!=image_h)
      return false;
   if(image_key==NULL||image_key[0]=='\0')
      return false;

   return strncmp(record->image_key,image_key,sizeof(record->image_key))==0;
}

bool slk_camera_apply_record(SlkCamera *cam, SlkViewport vp, int world_w, int world_h,
                             const SlkViewportRecord *record)
{
   if(cam==NULL||!slk_viewport_record_valid(record))
      return false;
   if(record->image_w!=world_w||record->image_h!=world_h)
      return false;

   double fit = slk_camera_fit_zoom(vp,world_w,world_h);
   cam->zoom = fit*exp2(record->zoom_log2);
   cam->cx = record->cx_norm*(double)world_w;
   cam->cy = record->cy_norm*(double)world_h;
   slk_camera_clamp(cam,vp,world_w,world_h);

   return true;
}
