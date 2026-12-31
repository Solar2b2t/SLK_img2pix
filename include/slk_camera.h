#ifndef SLK_CAMERA_H
#define SLK_CAMERA_H

#include <stdbool.h>
#include <stddef.h>

typedef struct
{
   int x;
   int y;
   int w;
   int h;
}SlkViewport;

typedef struct
{
   double cx;
   double cy;
   double zoom;
}SlkCamera;

typedef struct
{
   bool valid;
   int source_w;
   int source_h;
   int image_w;
   int image_h;
   double cx_norm;
   double cy_norm;
   double zoom_log2;
   char image_key[1024];
}SlkViewportRecord;

double slk_camera_fit_zoom(SlkViewport vp, int world_w, int world_h);
void slk_camera_fit(SlkCamera *cam, SlkViewport vp, int world_w, int world_h);
void slk_camera_clamp(SlkCamera *cam, SlkViewport vp, int world_w, int world_h);
void slk_camera_zoom_at(SlkCamera *cam, SlkViewport vp, int world_w, int world_h,
                        double view_x, double view_y, double factor);
void slk_camera_pan_screen(SlkCamera *cam, SlkViewport vp, int world_w, int world_h,
                           double screen_dx, double screen_dy);
void slk_camera_pan_world(SlkCamera *cam, SlkViewport vp, int world_w, int world_h,
                          double world_dx, double world_dy);

double slk_camera_view_to_world_x(SlkViewport vp, const SlkCamera *cam, double view_x);
double slk_camera_view_to_world_y(SlkViewport vp, const SlkCamera *cam, double view_y);
double slk_camera_world_to_view_x(SlkViewport vp, const SlkCamera *cam, double world_x);
double slk_camera_world_to_view_y(SlkViewport vp, const SlkCamera *cam, double world_y);
void slk_camera_visible_world(SlkViewport vp, const SlkCamera *cam,
                              double *x0, double *y0, double *x1, double *y1);

void slk_viewport_record_clear(SlkViewportRecord *record);
void slk_viewport_record_from_camera(SlkViewportRecord *record, SlkViewport vp,
                                     const SlkCamera *cam, int world_w, int world_h,
                                     int source_w, int source_h, const char *image_key);
bool slk_viewport_record_valid(const SlkViewportRecord *record);
bool slk_viewport_record_equal_image(const SlkViewportRecord *record,
                                     const char *image_key, int image_w, int image_h);
bool slk_camera_apply_record(SlkCamera *cam, SlkViewport vp, int world_w, int world_h,
                             const SlkViewportRecord *record);

#endif
