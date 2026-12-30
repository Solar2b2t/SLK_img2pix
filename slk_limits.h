#ifndef SLK_LIMITS_H
#define SLK_LIMITS_H

#define SLK_MAX_IMAGE_DIM 4096
#define SLK_MAX_IMAGE_PIXELS (SLK_MAX_IMAGE_DIM*SLK_MAX_IMAGE_DIM)

int slk_image_dimensions_valid(int width, int height);
void slk_image_dimensions_clamp(int *width, int *height);
int slk_map_grid_dimensions(int columns, int rows, int *width, int *height);

#endif
