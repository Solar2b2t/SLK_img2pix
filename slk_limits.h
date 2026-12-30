#ifndef SLK_LIMITS_H
#define SLK_LIMITS_H

#define SLK_MAX_IMAGE_DIM 16384
#define SLK_MAX_IMAGE_PIXELS (32LL*1024LL*1024LL)
#define SLK_MAX_SLIDER_DIM SLK_MAX_IMAGE_DIM
#define SLK_MAX_MAP_GRID (SLK_MAX_IMAGE_DIM/128)

int slk_image_dimensions_valid(int width, int height);
void slk_image_dimensions_clamp(int *width, int *height);
int slk_map_grid_dimensions(int columns, int rows, int *width, int *height);

#endif
