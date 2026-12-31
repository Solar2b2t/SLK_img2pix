#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "img2pixel.h"
#include "cleanup.h"
#include "palette_builtin.h"
#include "slk_limits.h"
#include "shared/color.h"
#include "oklab.h"

static void test_limits(void)
{
   assert(slk_image_dimensions_valid(4096,4096));
   assert(slk_image_dimensions_valid(5120,2880));
   assert(!slk_image_dimensions_valid(16384,16384));
   assert(!slk_image_dimensions_valid(0,10));
   int w = 20000;
   int h = 10000;
   slk_image_dimensions_clamp(&w,&h);
   assert(w<=16384&&h<=16384);
   assert((long long)w*(long long)h<=32LL*1024LL*1024LL);
   int w2 = 5120;
   int h2 = 2880;
   slk_image_dimensions_clamp(&w2,&h2);
   assert(w2==5120&&h2==2880);
   int mw = 0, mh = 0;
   assert(slk_map_grid_dimensions(3,2,&mw,&mh));
   assert(mw==384&&mh==256);
   assert(slk_map_grid_dimensions(32,32,&mw,&mh));
   assert(mw==4096&&mh==4096);
}

static void test_builtin_palettes(void)
{
   int count = slk_palette_builtin_count();
   assert(count>=7);
   uint32_t colors[256];
   int has_flarpet = 0;
   int has_flat_fullblock = 0;
   for(int i = 0;i<count;i++)
   {
      const char *name = slk_palette_builtin_name(i);
      assert(name!=NULL);
      assert(slk_palette_builtin_category(i)!=NULL);
      if(strcmp(name,"Flarpet")==0)
         has_flarpet = 1;
      if(strcmp(name,"Flat Fullblock")==0)
         has_flat_fullblock = 1;
      int n = slk_palette_builtin_fill(i,colors,256);
      assert(n>0&&n<=256);
      assert((colors[0]&0xff000000u)==0xff000000u);
   }
   assert(has_flarpet);
   assert(has_flat_fullblock);
   int default_index = slk_palette_builtin_default();
   assert(default_index>=0&&default_index<count);
   assert(strcmp(slk_palette_builtin_name(default_index),"Flat Fullblock")==0);
}

static void test_area_sample(void)
{
   Image64 *src = image64_new(4,4);
   for(int y = 0;y<4;y++)
      for(int x = 0;x<4;x++)
      {
         uint32_t c = x<2?color32(200,40,20,255):color32(0,0,0,0);
         src->data[y*4+x] = color32_to_64(c);
      }
   Image64 *out = image64_sample(src,2,2,SLK_SAMPLE_AREA,0.0f,0.0f);
   assert(out!=NULL);
   uint32_t left = color64_to_32(out->data[0]);
   uint32_t right = color64_to_32(out->data[1]);
   assert(color32_a(left)==255);
   assert(abs((int)color32_r(left)-200)<=1);
   assert(color32_a(right)==0);
   free(out);
   free(src);
}

static void test_cleanup(void)
{
   Image8 *img = image8_new(7,7);
   Image32 *preview = image32_new(7,7);
   uint32_t palette[2] = {color32(20,20,20,255),color32(23,23,23,255)};
   for(int i = 0;i<7*7;i++)
   {
      img->data[i] = 1;
      preview->data[i] = palette[1];
   }
   img->data[3*7+3] = 0;
   preview->data[3*7+3] = palette[0];
   img->color_count = 2;
   memcpy(img->palette,palette,sizeof(palette));

   Image64 *source = image64_new(7,7);
   for(int i = 0;i<7*7;i++)
      source->data[i] = color32_to_64(color32(60,60,60,255));

   SLK_cleanup_config cfg = {1,2,0.5f,1};
   slk_cleanup_apply(img,preview,palette,2,source,&cfg);
   assert(img->data[3*7+3]==1);
   assert(preview->data[3*7+3]==palette[1]);

   free(source);
   free(img);
   free(preview);
}

static SLK_img8and32 run_dither(uint32_t *pixels, int w, int h, SLK_dither mode, float strength)
{
   Image64 *img = image64_new(w,h);
   for(int i = 0;i<w*h;i++)
      img->data[i] = color32_to_64(pixels[i]);
   SLK_dither_config cfg;
   memset(&cfg,0,sizeof(cfg));
   cfg.dither_mode = mode;
   cfg.color_dist = SLK_OKLAB;
   cfg.alpha_threshold = 128;
   cfg.dither_amount = 0.2f;
   cfg.diffusion_strength = strength;
   cfg.flat_protection = 0.0f;
   cfg.edge_protection = 0.0f;
   cfg.target_colors = 8;
   cfg.palette_colors = 4;
   cfg.palette[0] = color32(0,0,0,255);
   cfg.palette[1] = color32(255,255,255,255);
   cfg.palette[2] = color32(255,0,0,255);
   cfg.palette[3] = color32(0,80,220,255);
   SLK_img8and32 out = image64_dither(img,&cfg);
   free(img);
   return out;
}

static void test_oklab_and_atkinson(void)
{
   uint32_t pixels[32*16];
   for(int y = 0;y<16;y++)
      for(int x = 0;x<32;x++)
         pixels[y*32+x] = color32((uint8_t)(x*8),(uint8_t)(y*16),(uint8_t)(255-x*6),255);

   SLK_img8and32 none = run_dither(pixels,32,16,SLK_DITHER_NONE,1.0f);
   SLK_img8and32 zero = run_dither(pixels,32,16,SLK_DITHER_ATKINSON,0.0f);
   assert(memcmp(none.img8->data,zero.img8->data,32*16)==0);

   SLK_img8and32 a = run_dither(pixels,32,16,SLK_DITHER_ATKINSON,1.0f);
   SLK_img8and32 b = run_dither(pixels,32,16,SLK_DITHER_ATKINSON,1.0f);
   assert(memcmp(a.img8->data,b.img8->data,32*16)==0);
   assert(memcmp(none.img8->data,a.img8->data,32*16)!=0);

   free(none.img8); free(none.img32);
   free(zero.img8); free(zero.img32);
   free(a.img8); free(a.img32);
   free(b.img8); free(b.img32);
}

static void test_oklab_reference(void)
{
   //Reference values from Björn Ottosson's Oklab test data.
   SlkOklab white = slk_oklab_from_srgb8(color32(255,255,255,255));
   assert(fabsf(white.L-1.0f)<0.002f);
   assert(fabsf(white.a)<0.002f);
   assert(fabsf(white.b)<0.002f);

   SlkOklab black = slk_oklab_from_srgb8(color32(0,0,0,255));
   assert(fabsf(black.L)<0.0001f);
   assert(fabsf(black.a)<0.0001f);
   assert(fabsf(black.b)<0.0001f);

   //sRGB red (255,0,0) -> Oklab ~= (0.627955, 0.224863, 0.125846)
   SlkOklab red = slk_oklab_from_srgb8(color32(255,0,0,255));
   assert(fabsf(red.L-0.627955f)<0.002f);
   assert(fabsf(red.a-0.224863f)<0.002f);
   assert(fabsf(red.b-0.125846f)<0.002f);

   uint32_t colors[] = {color32(120,60,200,255),color32(12,200,45,255),color32(250,250,10,255)};
   for(size_t i = 0;i<sizeof(colors)/sizeof(colors[0]);i++)
   {
      SlkOklab lab = slk_oklab_from_srgb8(colors[i]);
      uint32_t back = slk_srgb8_from_oklab(lab,color32_a(colors[i]));
      assert(abs((int)color32_r(back)-(int)color32_r(colors[i]))<=1);
      assert(abs((int)color32_g(back)-(int)color32_g(colors[i]))<=1);
      assert(abs((int)color32_b(back)-(int)color32_b(colors[i]))<=1);
      assert(color32_a(back)==color32_a(colors[i]));
   }
}

static void test_oklab_black_and_roundtrip(void)
{
   colorf lin = lsrgb_from_color32(color32(120,60,200,255));
   uint32_t back = color32_from_lsrgb(lin);
   assert(abs((int)color32_r(back)-120)<=1);
   assert(abs((int)color32_g(back)-60)<=1);
   assert(abs((int)color32_b(back)-200)<=1);

   uint32_t pixels[64];
   for(int i = 0;i<64;i++)
      pixels[i] = color32(0,0,0,255);
   SLK_img8and32 out = run_dither(pixels,8,8,SLK_DITHER_NONE,1.0f);
   for(int i = 0;i<64;i++)
      assert(out.img8->data[i]==0);
   free(out.img8);
   free(out.img32);
}

int main(void)
{
   test_limits();
   test_builtin_palettes();
   test_area_sample();
   test_cleanup();
   test_oklab_and_atkinson();
   test_oklab_reference();
   test_oklab_black_and_roundtrip();
   puts("major feature tests passed");
   return 0;
}
