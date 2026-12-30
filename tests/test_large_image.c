#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "img2pixel.h"
#include "slk_limits.h"
#include "shared/color.h"

int main(void)
{
   assert(slk_image_dimensions_valid(5120,2880));
   Image64 *img = image64_new(5120,2880);
   assert(img!=NULL);
   for(int y = 0;y<img->height;y++)
      for(int x = 0;x<img->width;x++)
      {
         uint32_t c = color32((uint8_t)((x*7+y*3)&255),
                              (uint8_t)((x*2+y*11)&255),
                              (uint8_t)((x*13+y*5)&255),255);
         img->data[(size_t)y*(size_t)img->width+(size_t)x] = color32_to_64(c);
      }

   Image64 *small = image64_sample(img,1280,720,SLK_SAMPLE_AREA,0.0f,0.0f);
   assert(small!=NULL);
   assert(small->width==1280&&small->height==720);
   free(small);

   SLK_dither_config cfg;
   memset(&cfg,0,sizeof(cfg));
   cfg.dither_mode = SLK_DITHER_FLOYD;
   cfg.color_dist = SLK_OKLAB;
   cfg.alpha_threshold = 128;
   cfg.dither_amount = 0.2f;
   cfg.diffusion_strength = 1.0f;
   cfg.target_colors = 8;
   cfg.palette_colors = 16;
   for(int i = 0;i<16;i++)
      cfg.palette[i] = color32((uint8_t)(i*17),(uint8_t)(255-i*13),(uint8_t)(i*31),255);

   SLK_img8and32 out = image64_dither(img,&cfg);
   assert(out.img8!=NULL&&out.img32!=NULL);
   assert(out.img8->width==5120&&out.img8->height==2880);
   assert(out.img32->width==5120&&out.img32->height==2880);

   free(out.img8);
   free(out.img32);
   free(img);
   puts("large image test passed");
   return 0;
}
