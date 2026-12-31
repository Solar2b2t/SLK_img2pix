#ifndef SLK_CLEANUP_H
#define SLK_CLEANUP_H

#include "img2pixel.h"

void slk_cleanup_apply(Image8 *img, Image32 *preview, const uint32_t *palette,
                       int palette_colors, const Image64 *source,
                       const SLK_cleanup_config *config);

#endif
