#ifndef SLK_MAPART_H
#define SLK_MAPART_H

#include <SDL3/SDL.h>
#include <stdbool.h>
#include <stdint.h>

#include "slk_camera.h"

enum
{
   SLK_MAPART_GRID_BLOCK = 1u<<0,
   SLK_MAPART_GRID_SUBCHUNK = 1u<<1,
   SLK_MAPART_GRID_CHUNK = 1u<<2,
   SLK_MAPART_GRID_MAP = 1u<<3,
   SLK_MAPART_HIGHLIGHT = 1u<<4,
   SLK_MAPART_COORDS = 1u<<5,
   SLK_MAPART_COLOR_PICKER = 1u<<6,
   SLK_MAPART_REFERENCE_ALPHA = 1u<<7,
   SLK_MAPART_COMPARE = 1u<<8
};

typedef struct
{
   int world_x;
   int world_y;
   int block_x;
   int block_y;
   int subchunk_x;
   int subchunk_y;
   int chunk_x;
   int chunk_y;
   int chunk_local_x;
   int chunk_local_y;
   int map_x;
   int map_y;
   bool has_color;
   uint32_t color;
   int palette_index;
}SlkMapartSample;

typedef struct
{
   SDL_Renderer *renderer;
   SlkViewport viewport;
   SlkCamera camera;
   int world_w;
   int world_h;
   bool cursor_valid;
   double cursor_x;
   double cursor_y;
}SlkMapartDrawContext;

typedef struct
{
   uint32_t mask;
   int grid_origin_x;
   int grid_origin_y;
   SDL_Vertex *vertices;
   int vertex_count;
   int vertex_capacity;
}SlkMapart;

void slk_mapart_init(SlkMapart *mapart);
void slk_mapart_free(SlkMapart *mapart);
void slk_mapart_set_mask(SlkMapart *mapart, uint32_t mask);
uint32_t slk_mapart_get_mask(const SlkMapart *mapart);
void slk_mapart_set_grid_origin(SlkMapart *mapart, int x, int y);

void slk_mapart_draw(SlkMapart *mapart, const SlkMapartDrawContext *context);

void slk_mapart_coords(int block_x, int block_y, SlkMapartSample *sample);
void slk_mapart_sample_color(SlkMapartSample *sample,
                            const uint8_t *indexed, int indexed_w, int indexed_h,
                            const uint32_t *palette, int palette_colors,
                            const uint32_t *rgba, int rgba_w, int rgba_h);

#endif
