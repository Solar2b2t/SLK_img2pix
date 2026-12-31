#ifndef SLK_DITHER_ADAPTIVE_H
#define SLK_DITHER_ADAPTIVE_H

#include <stdint.h>

#include "img2pixel.h"

typedef struct SlkDitherGuard SlkDitherGuard;

SlkDitherGuard *slk_dither_guard_create(const Image64 *img, float flat_protection,
                                        float edge_protection, int alpha_threshold);
void slk_dither_guard_free(SlkDitherGuard *guard);

float slk_dither_guard_flat_factor(const SlkDitherGuard *guard, int x, int y);
float slk_dither_guard_connection(const SlkDitherGuard *guard, int sx, int sy, int tx, int ty);
float slk_dither_guard_flatness_at(const SlkDitherGuard *guard, int x, int y);

#endif
