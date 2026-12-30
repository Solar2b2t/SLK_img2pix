#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "slk_camera.h"

static void test_fit_and_roundtrip(void)
{
   SlkViewport vp = {0,0,800,600};
   SlkCamera cam;
   slk_camera_fit(&cam,vp,1000,1000);

   assert(fabs(cam.zoom-0.6)<1e-9);
   assert(fabs(cam.cx-500.0)<1e-9);
   assert(fabs(cam.cy-500.0)<1e-9);
   assert(fabs(slk_camera_view_to_world_x(vp,&cam,slk_camera_world_to_view_x(vp,&cam,123.5))-123.5)<1e-9);
   assert(fabs(slk_camera_view_to_world_y(vp,&cam,slk_camera_world_to_view_y(vp,&cam,456.25))-456.25)<1e-9);
}

static void test_zoom_anchor(void)
{
   SlkViewport vp = {0,0,800,600};
   SlkCamera cam;
   slk_camera_fit(&cam,vp,1000,1000);

   double vx = 450.0;
   double vy = 145.0;
   double wx = slk_camera_view_to_world_x(vp,&cam,vx);
   double wy = slk_camera_view_to_world_y(vp,&cam,vy);

   slk_camera_zoom_at(&cam,vp,1000,1000,vx,vy,2.0);
   assert(fabs(slk_camera_view_to_world_x(vp,&cam,vx)-wx)<1e-9);
   assert(fabs(slk_camera_view_to_world_y(vp,&cam,vy)-wy)<1e-9);
}

static void test_pan_clamps(void)
{
   SlkViewport vp = {0,0,800,600};
   SlkCamera cam;
   slk_camera_fit(&cam,vp,1000,1000);
   slk_camera_zoom_at(&cam,vp,1000,1000,400.0,300.0,4.0);

   slk_camera_pan_screen(&cam,vp,1000,1000,100000.0,100000.0);
   assert(fabs(slk_camera_world_to_view_x(vp,&cam,0.0))<0.001);
   assert(fabs(slk_camera_world_to_view_y(vp,&cam,0.0))<0.001);

   slk_camera_pan_screen(&cam,vp,1000,1000,-100000.0,-100000.0);
   assert(fabs(slk_camera_world_to_view_x(vp,&cam,1000.0)-800.0)<0.001);
   assert(fabs(slk_camera_world_to_view_y(vp,&cam,1000.0)-600.0)<0.001);
}

static void test_smaller_image_pannable(void)
{
   SlkViewport vp = {0,0,800,600};
   SlkCamera cam;
   slk_camera_fit(&cam,vp,100,100);
   assert(fabs(cam.zoom-6.0)<1e-9);
   slk_camera_pan_screen(&cam,vp,100,100,1000.0,1000.0);
   assert(cam.cx<50.0);
   assert(fabs(cam.cy-50.0)<1e-9);
   assert(slk_camera_world_to_view_x(vp,&cam,0.0)>=-0.001);
}

static void test_record_roundtrip(void)
{
   SlkViewport vp = {0,0,800,600};
   SlkCamera cam;
   slk_camera_fit(&cam,vp,1000,1000);
   slk_camera_zoom_at(&cam,vp,1000,1000,500.0,250.0,1.75);
   slk_camera_pan_screen(&cam,vp,1000,1000,25.0,-40.0);

   SlkViewportRecord record;
   slk_viewport_record_from_camera(&record,vp,&cam,1000,1000,1000,1000,"image.png");
   assert(record.valid);
   assert(slk_viewport_record_equal_image(&record,"image.png",1000,1000));
   assert(!slk_viewport_record_equal_image(&record,"other.png",1000,1000));

   SlkCamera restored;
   assert(slk_camera_apply_record(&restored,vp,1000,1000,&record));
   assert(fabs(restored.cx-cam.cx)<1e-9);
   assert(fabs(restored.cy-cam.cy)<1e-9);
   assert(fabs(restored.zoom-cam.zoom)<1e-9);
}

int main(void)
{
   test_fit_and_roundtrip();
   test_zoom_anchor();
   test_pan_clamps();
   test_smaller_image_pannable();
   test_record_roundtrip();
   puts("camera tests passed");
   return 0;
}
