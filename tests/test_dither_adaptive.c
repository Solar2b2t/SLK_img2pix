#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "dither_adaptive.h"
#include "img2pixel.h"
#include "shared/color.h"

typedef struct
{
   int w;
   int h;
   uint32_t *pixels;
}Fixture;

static Fixture load_ppm(const char *path)
{
   FILE *f = fopen(path,"rb");
   assert(f!=NULL);
   char magic[3] = {0};
   int w = 0, h = 0, max = 0;
   assert(fscanf(f,"%2s %d %d %d",magic,&w,&h,&max)==4);
   assert(strcmp(magic,"P6")==0&&max==255);
   int delim = fgetc(f);
   assert(delim>=0);
   if(delim=='\r')
   {
      int next = fgetc(f);
      if(next!='\n')
         assert(next==EOF||ungetc(next,f)!=EOF);
   }
   Fixture out = {w,h,NULL};
   out.pixels = (uint32_t *)malloc((size_t)w*(size_t)h*sizeof(uint32_t));
   assert(out.pixels!=NULL);
   for(int i = 0;i<w*h;i++)
   {
      int r = fgetc(f);
      int g = fgetc(f);
      int b = fgetc(f);
      assert(r>=0&&g>=0&&b>=0);
      out.pixels[i] = color32((uint8_t)r,(uint8_t)g,(uint8_t)b,255);
   }
   fclose(f);
   return out;
}

static Image64 *make_image(const Fixture *f)
{
   Image64 *img = image64_new(f->w,f->h);
   for(int i = 0;i<f->w*f->h;i++)
      img->data[i] = color32_to_64(f->pixels[i]);
   return img;
}

static void build_palette(uint32_t *palette, int count)
{
   for(int i = 0;i<count;i++)
      palette[i] = color32((uint8_t)(((i*3+1)%6)*51),
                           (uint8_t)(((i*5+2)%6)*51),
                           (uint8_t)(((i*7+3)%6)*51),255);
}

static SLK_dither_config base_config(SLK_dither mode)
{
   SLK_dither_config cfg;
   memset(&cfg,0,sizeof(cfg));
   cfg.dither_mode = mode;
   cfg.color_dist = SLK_RGB_REDMEAN;
   cfg.alpha_threshold = 128;
   cfg.dither_amount = 0.2f;
   cfg.diffusion_strength = 1.0f;
   cfg.flat_protection = 0.0f;
   cfg.edge_protection = 0.0f;
   cfg.target_colors = 8;
   cfg.palette_colors = 16;
   build_palette(cfg.palette,cfg.palette_colors);
   return cfg;
}

static SLK_img8and32 run(const Image64 *src, const SLK_dither_config *cfg)
{
   Image64 *img = image64_dup(src);
   return image64_dither(img,cfg);
}

static float flatness(Fixture *f, int x, int y)
{
   Image64 *img = make_image(f);
   SlkDitherGuard *guard = slk_dither_guard_create(img,1.0f,0.0f,128);
   assert(guard!=NULL);
   float v = slk_dither_guard_flatness_at(guard,x,y);
   slk_dither_guard_free(guard);
   free(img);
   return v;
}

static void test_flatness_fixture(void)
{
   Fixture flat = load_ppm("tests/fixtures/flat.ppm");
   float min_flat = 1.0f;
   for(int py = 0;py<2;py++)
      for(int px = 0;px<4;px++)
      {
         float f = flatness(&flat,px*32+16,py*48+24);
         if(f<min_flat)
            min_flat = f;
      }
   assert(min_flat>=0.95f);

   Fixture grad = load_ppm("tests/fixtures/gradient.ppm");
   float max_grad = 0.0f;
   for(int y = 2;y<grad.h-2;y+=5)
      for(int x = 8;x<grad.w-8;x+=11)
      {
         float f = flatness(&grad,x,y);
         if(f>max_grad)
            max_grad = f;
      }
   assert(max_grad<=0.05f);

   Fixture low = load_ppm("tests/fixtures/lowgradient.ppm");
   float low_max = 0.0f;
   for(int y = 2;y<low.h-2;y+=5)
      for(int x = 8;x<low.w-8;x+=11)
      {
         float f = flatness(&low,x,y);
         if(f>low_max)
            low_max = f;
      }
   assert(low_max<0.25f);

   free(flat.pixels);
   free(grad.pixels);
   free(low.pixels);
}

static void test_strength_zero_equals_nearest(void)
{
   Fixture flat = load_ppm("tests/fixtures/flat.ppm");
   Image64 *img = make_image(&flat);
   SLK_dither modes[] = {
      SLK_DITHER_FLOYD,SLK_DITHER_FLOYD2,SLK_DITHER_STUCKI,SLK_DITHER_BURKES,
      SLK_DITHER_SIERRA,SLK_DITHER_SIERRA_TWOROW,SLK_DITHER_SIERRA_LITE,SLK_DITHER_ATKINSON
   };
   for(size_t i = 0;i<sizeof(modes)/sizeof(modes[0]);i++)
   {
      SLK_dither_config zero = base_config(modes[i]);
      zero.diffusion_strength = 0.0f;
      SLK_img8and32 a = run(img,&zero);
      SLK_dither_config none = base_config(SLK_DITHER_NONE);
      SLK_img8and32 b = run(img,&none);
      assert(memcmp(a.img8->data,b.img8->data,(size_t)flat.w*(size_t)flat.h)==0);
      free(a.img8);
      free(a.img32);
      free(b.img8);
      free(b.img32);
   }
   free(img);
   free(flat.pixels);
}

static void test_flat_protection_blocks_incoming_error(void)
{
   Fixture f;
   f.w = 96;
   f.h = 64;
   f.pixels = (uint32_t *)malloc((size_t)f.w*(size_t)f.h*sizeof(uint32_t));
   for(int y = 0;y<f.h;y++)
   {
      for(int x = 0;x<f.w;x++)
      {
         uint8_t v = x<44?(uint8_t)99:((uint8_t)((x+y)&1?0:255));
         f.pixels[y*f.w+x] = color32(v,v,v,255);
      }
   }
   Image64 *img = make_image(&f);

   SLK_dither_config legacy = base_config(SLK_DITHER_FLOYD);
   SLK_img8and32 a = run(img,&legacy);
   SLK_dither_config clean = base_config(SLK_DITHER_FLOYD);
   clean.flat_protection = 1.0f;
   SLK_img8and32 b = run(img,&clean);
   SLK_dither_config none = base_config(SLK_DITHER_NONE);
   SLK_img8and32 n = run(img,&none);

   int legacy_changes = 0;
   int clean_changes = 0;
   for(int y = 4;y<f.h-4;y++)
      for(int x = 4;x<36;x++)
      {
         if(a.img8->data[y*f.w+x]!=n.img8->data[y*f.w+x])
            legacy_changes++;
         if(b.img8->data[y*f.w+x]!=n.img8->data[y*f.w+x])
            clean_changes++;
      }
   assert(legacy_changes>0);
   assert(clean_changes==0);

   free(a.img8);
   free(a.img32);
   free(b.img8);
   free(b.img32);
   free(n.img8);
   free(n.img32);
   free(img);
   free(f.pixels);
}

static void test_flat_protection_ordered(void)
{
   Fixture flat = load_ppm("tests/fixtures/flat.ppm");
   Image64 *img = make_image(&flat);
   SLK_dither_config clean = base_config(SLK_DITHER_BAYER4X4);
   clean.flat_protection = 1.0f;
   SLK_dither_config none = base_config(SLK_DITHER_NONE);
   SLK_img8and32 a = run(img,&clean);
   SLK_img8and32 b = run(img,&none);
   for(int py = 0;py<2;py++)
      for(int px = 0;px<4;px++)
         for(int y = py*48+8;y<py*48+40;y+=5)
            for(int x = px*32+8;x<px*32+24;x+=5)
               assert(a.img8->data[y*flat.w+x]==b.img8->data[y*flat.w+x]);
   free(a.img8);
   free(a.img32);
   free(b.img8);
   free(b.img32);
   free(img);
   free(flat.pixels);
}

static void test_gradient_preserved(void)
{
   Fixture grad = load_ppm("tests/fixtures/gradient.ppm");
   Image64 *img = make_image(&grad);
   SLK_dither_config legacy = base_config(SLK_DITHER_FLOYD);
   SLK_dither_config clean = base_config(SLK_DITHER_FLOYD);
   clean.flat_protection = 1.0f;
   SLK_img8and32 a = run(img,&legacy);
   SLK_img8and32 b = run(img,&clean);

   int changed = 0;
   int total = 0;
   for(int y = 2;y<grad.h-2;y++)
      for(int x = 8;x<grad.w-8;x++)
      {
         total++;
         if(a.img8->data[y*grad.w+x]!=b.img8->data[y*grad.w+x])
            changed++;
      }
   assert((double)changed/(double)total<=0.02);

   free(a.img8);
   free(a.img32);
   free(b.img8);
   free(b.img32);
   free(img);
   free(grad.pixels);
}

static void test_edge_and_alpha_guard(void)
{
   Fixture f;
   f.w = 16;
   f.h = 4;
   f.pixels = (uint32_t *)malloc((size_t)f.w*(size_t)f.h*sizeof(uint32_t));
   for(int i = 0;i<f.w*f.h;i++)
      f.pixels[i] = color32(i%f.w<8?10:240,i%f.w<8?20:230,i%f.w<8?30:220,255);
   f.pixels[19] = color32(10,20,30,0);
   Image64 *img = make_image(&f);
   SlkDitherGuard *flat_guard = slk_dither_guard_create(img,1.0f,0.0f,128);
   assert(flat_guard!=NULL);
   assert(slk_dither_guard_connection(flat_guard,7,1,8,1)==1.0f);
   slk_dither_guard_free(flat_guard);

   SlkDitherGuard *edge_guard = slk_dither_guard_create(img,0.0f,1.0f,128);
   assert(edge_guard!=NULL);
   assert(slk_dither_guard_connection(edge_guard,7,1,8,1)<0.01f);
   assert(slk_dither_guard_connection(edge_guard,4,1,5,1)>0.99f);
   assert(slk_dither_guard_connection(edge_guard,2,1,3,1)==0.0f);
   slk_dither_guard_free(edge_guard);

   free(img);
   free(f.pixels);
}

static void test_unaffected_modes(void)
{
   Fixture flat = load_ppm("tests/fixtures/flat.ppm");
   Image64 *img = make_image(&flat);
   SLK_dither modes[] = {SLK_DITHER_NONE,SLK_DITHER_PICOCAD,SLK_DITHER_MEDIAN_CUT};
   for(size_t i = 0;i<sizeof(modes)/sizeof(modes[0]);i++)
   {
      SLK_dither_config a = base_config(modes[i]);
      SLK_dither_config b = base_config(modes[i]);
      b.diffusion_strength = 0.0f;
      b.flat_protection = 1.0f;
      b.edge_protection = 1.0f;
      SLK_img8and32 ra = run(img,&a);
      SLK_img8and32 rb = run(img,&b);
      assert(memcmp(ra.img8->data,rb.img8->data,(size_t)flat.w*(size_t)flat.h)==0);
      free(ra.img8);
      free(ra.img32);
      free(rb.img8);
      free(rb.img32);
   }
   free(img);
   free(flat.pixels);
}

static void test_config_normalize(void)
{
   SLK_dither_config c;
   memset(&c,0,sizeof(c));
   c.dither_amount = 0.2f;
   c.diffusion_strength = NAN;
   c.flat_protection = 2.0f;
   c.edge_protection = -1.0f;
   slk_dither_config_normalize(&c);
   assert(c.dither_amount==0.2f);
   assert(c.diffusion_strength==1.0f);
   assert(c.flat_protection==1.0f);
   assert(c.edge_protection==0.0f);
}

int main(void)
{
   test_flatness_fixture();
   test_strength_zero_equals_nearest();
   test_flat_protection_blocks_incoming_error();
   test_flat_protection_ordered();
   test_gradient_preserved();
   test_edge_and_alpha_guard();
   test_unaffected_modes();
   test_config_normalize();
   puts("adaptive dither tests passed");
   return 0;
}
