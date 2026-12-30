#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "slk_mapart.h"

static void test_coords(void)
{
   SlkMapartSample s;

   slk_mapart_coords(0,0,&s);
   assert(s.chunk_x==0&&s.chunk_local_x==0);
   assert(s.subchunk_x==0&&s.map_x==0);

   slk_mapart_coords(7,15,&s);
   assert(s.subchunk_x==0&&s.subchunk_y==1);
   assert(s.chunk_x==0&&s.chunk_local_x==7);
   assert(s.chunk_local_y==15);

   slk_mapart_coords(8,16,&s);
   assert(s.subchunk_x==1&&s.subchunk_y==2);
   assert(s.chunk_x==0&&s.chunk_local_x==8&&s.chunk_local_y==0);

   slk_mapart_coords(127,128,&s);
   assert(s.chunk_x==7&&s.chunk_y==8);
   assert(s.map_x==0&&s.map_y==1);
}

static void test_sampling(void)
{
   uint32_t palette[2] = {0xff000000u,0xff332211u};
   uint8_t indexed[4] = {0,1,1,0};
   uint32_t rgba[4] = {0xff010203u,0xff040506u,0xff070809u,0xff0a0b0cu};
   SlkMapartSample s;

   slk_mapart_coords(1,0,&s);
   slk_mapart_sample_color(&s,indexed,2,2,palette,2,rgba,2,2);
   assert(s.has_color);
   assert(s.palette_index==1);
   assert(s.color==palette[1]);

   slk_mapart_coords(-1,0,&s);
   slk_mapart_sample_color(&s,indexed,2,2,palette,2,rgba,2,2);
   assert(!s.has_color);
}

int main(void)
{
   test_coords();
   test_sampling();
   puts("mapart tests passed");
   return 0;
}
