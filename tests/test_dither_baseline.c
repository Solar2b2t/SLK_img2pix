#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "HLH/HLH_base.h"
#include "img2pixel.h"
#include "shared/color.h"

typedef struct
{
   int w;
   int h;
   uint32_t *pixels;
}Fixture;

static uint64_t hash_begin(void)
{
   return 1469598103934665603ull;
}

static uint64_t hash_bytes(uint64_t h, const void *data, size_t size)
{
   const uint8_t *p = (const uint8_t *)data;
   for(size_t i = 0;i<size;i++)
   {
      h ^= p[i];
      h *= 1099511628211ull;
   }
   return h;
}

static Fixture load_ppm(const char *path)
{
   FILE *f = fopen(path,"rb");
   assert(f!=NULL);

   char magic[3] = {0};
   int w = 0;
   int h = 0;
   int max = 0;
   assert(fscanf(f,"%2s %d %d %d",magic,&w,&h,&max)==4);
   assert(strcmp(magic,"P6")==0);
   assert(max==255);
   int delim = fgetc(f);
   assert(delim>=0);
   if(delim=='\r')
   {
      int next = fgetc(f);
      if(next!='\n')
         assert(next==EOF||ungetc(next,f)!=EOF);
   }

   Fixture out;
   out.w = w;
   out.h = h;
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

static void build_palette(uint32_t *palette, int count)
{
   for(int i = 0;i<count;i++)
   {
      int r = ((i*3+1)%6)*51;
      int g = ((i*5+2)%6)*51;
      int b = ((i*7+3)%6)*51;
      palette[i] = color32((uint8_t)r,(uint8_t)g,(uint8_t)b,255);
   }
}

static Image64 *make_image(const Fixture *fixture, int alpha_variant)
{
   Image64 *img = image64_new(fixture->w,fixture->h);
   assert(img!=NULL);

   for(int y = 0;y<fixture->h;y++)
   {
      for(int x = 0;x<fixture->w;x++)
      {
         uint32_t c = fixture->pixels[y*fixture->w+x];
         if(alpha_variant)
         {
            uint8_t a = (uint8_t)((x+y)%64<16?0:((x+y)%64<32?128:255));
            c = color32((uint8_t)color32_r(c),(uint8_t)color32_g(c),(uint8_t)color32_b(c),a);
         }
         img->data[y*fixture->w+x] = color32_to_64(c);
      }
   }

   return img;
}

static uint64_t run_case(const Fixture *fixture, int alpha_variant, SLK_dither mode,
                         SLK_color_distance dist, int palette_colors)
{
   SLK_dither_config cfg;
   memset(&cfg,0,sizeof(cfg));
   cfg.dither_mode = mode;
   cfg.color_dist = dist;
   cfg.alpha_threshold = 128;
   cfg.dither_amount = 0.2f;
   cfg.diffusion_strength = 1.0f;
   cfg.flat_protection = 0.0f;
   cfg.edge_protection = 0.0f;
   cfg.target_colors = 8;
   cfg.palette_colors = palette_colors;
   build_palette(cfg.palette,palette_colors);

   Image64 *img = make_image(fixture,alpha_variant);
   SLK_img8and32 out = image64_dither(img,&cfg);

   uint64_t hash = hash_begin();
   hash = hash_bytes(hash,&out.img8->color_count,sizeof(out.img8->color_count));
   hash = hash_bytes(hash,out.img8->palette,sizeof(uint32_t)*(size_t)out.img8->color_count);
   hash = hash_bytes(hash,out.img8->data,(size_t)fixture->w*(size_t)fixture->h);
   hash = hash_bytes(hash,out.img32->data,(size_t)fixture->w*(size_t)fixture->h*sizeof(uint32_t));

   free(out.img8);
   free(out.img32);
   free(img);

   return hash;
}

int main(int argc, char **argv)
{
   int generate = argc>1&&strcmp(argv[1],"--generate")==0;
   const char *fixture_names[] = {
      "flat","gradient","lowgradient","edges","illustration","photo","highfreq"
   };
   Fixture fixtures[7];
   char path[512];
   for(int i = 0;i<7;i++)
   {
      snprintf(path,sizeof(path),"tests/fixtures/%s.ppm",fixture_names[i]);
      fixtures[i] = load_ppm(path);
   }

   const char *golden_path = "tests/golden/dither_baseline.txt";
   FILE *golden = fopen(golden_path,generate?"wb":"rb");
   assert(golden!=NULL);

   int failures = 0;
   for(int fi = 0;fi<7;fi++)
   {
      for(int alpha_variant = 0;alpha_variant<2;alpha_variant++)
      {
         if(alpha_variant&&fi!=0&&fi!=3&&fi!=4&&fi!=5)
            continue;
         for(int mode = SLK_DITHER_NONE;mode<=SLK_DITHER_PICOCAD;mode++)
         {
            for(int d = 0;d<2;d++)
            {
               SLK_color_distance dist = d==0?SLK_RGB_REDMEAN:SLK_LAB_CIEDE2000;
               for(int p = 0;p<2;p++)
               {
                  int colors = p==0?8:32;
                  uint64_t hash = run_case(&fixtures[fi],alpha_variant,(SLK_dither)mode,dist,colors);

                  char expected_line[512];
                  snprintf(expected_line,sizeof(expected_line),"%s|a%d|m%02d|d%d|p%d|%016llx\n",
                           fixture_names[fi],alpha_variant,mode,(int)dist,colors,
                           (unsigned long long)hash);

                  if(generate)
                  {
                     fputs(expected_line,golden);
                  }
                  else
                  {
                     char actual_line[512];
                     assert(fgets(actual_line,sizeof(actual_line),golden)!=NULL);
                     size_t actual_len = strlen(actual_line);
                     if(actual_len>0&&actual_line[actual_len-1]=='\r')
                        actual_line[actual_len-1]='\0';
                     if(strcmp(actual_line,expected_line)!=0)
                     {
                        fprintf(stderr,"baseline mismatch: %s",expected_line);
                        failures++;
                     }
                  }
               }
            }
         }
      }
   }

   fclose(golden);
   for(int i = 0;i<7;i++)
      free(fixtures[i].pixels);

   if(failures!=0)
   {
      fprintf(stderr,"%d baseline mismatch(es)\n",failures);
      return 1;
   }
   puts(generate?"baseline generated":"baseline matches");
   return 0;
}
