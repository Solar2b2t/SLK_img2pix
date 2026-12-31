#ifndef SLK_EXTENSION_ENGINE_H
#define SLK_EXTENSION_ENGINE_H

#include <stddef.h>
#include "img2pixel.h"
#include "plugin_api.h"

int slk_extension_dither(const Image64 *img, const SLK_dither_config *config,
                         const SlkColorMetricRun *run, SLK_img8and32 *out,
                         char *err, size_t errsz);

#endif
