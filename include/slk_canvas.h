#ifndef SLK_CANVAS_H
#define SLK_CANVAS_H

#include <stdbool.h>
#include <stdint.h>

#include "HLH/HLH_base.h"
#include "HLH_gui.h"
#include "slk_camera.h"
#include "slk_mapart.h"

typedef struct SlkCanvas SlkCanvas;

typedef void (*SlkCanvasCursorCallback)(void *user, const SlkMapartSample *sample, bool inside);
typedef void (*SlkCanvasViewCallback)(void *user, const SlkViewportRecord *record);

SlkCanvas *slk_canvas_create(HLH_gui_element *parent, HLH_gui_flags flags);
void slk_canvas_destroy(SlkCanvas *canvas);

void slk_canvas_set_source(SlkCanvas *canvas, const uint32_t *pixels, int width, int height,
                           const char *image_key);
void slk_canvas_set_output(SlkCanvas *canvas, const uint32_t *pixels,
                           const uint8_t *indexed, const uint32_t *palette, int palette_colors,
                           int width, int height);
void slk_canvas_clear_output(SlkCanvas *canvas);

void slk_canvas_set_saved_view(SlkCanvas *canvas, const SlkViewportRecord *record);
bool slk_canvas_get_view(SlkCanvas *canvas, SlkViewportRecord *record);
void slk_canvas_reset_view(SlkCanvas *canvas);

void slk_canvas_set_mapart_mask(SlkCanvas *canvas, uint32_t mask);
uint32_t slk_canvas_get_mapart_mask(const SlkCanvas *canvas);
void slk_canvas_set_mapart_grid_origin(SlkCanvas *canvas, int x, int y);
void slk_canvas_set_reference_alpha(SlkCanvas *canvas, float alpha);
float slk_canvas_get_reference_alpha(const SlkCanvas *canvas);
void slk_canvas_set_compare(SlkCanvas *canvas, bool compare);
bool slk_canvas_get_compare(const SlkCanvas *canvas);
void slk_canvas_set_cursor_callback(SlkCanvas *canvas, SlkCanvasCursorCallback callback, void *user);
void slk_canvas_set_view_callback(SlkCanvas *canvas, SlkCanvasViewCallback callback, void *user);

#endif
