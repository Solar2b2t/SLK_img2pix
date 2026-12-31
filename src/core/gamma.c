/*
SLK_img2pixel - a tool for converting images to pixelart

Written in 2024 by Lukas Holzbeierlein (Captain4LK) email: captain4lk [at] tutanota [dot] com

To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.

You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>. 
*/

//External includes
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

#include "HLH.h"
//-------------------------------------

//Internal includes
#include "shared/color.h"
#include "img2pixel.h"
//-------------------------------------

//#defines
//-------------------------------------

//Typedefs
//-------------------------------------

//Variables
//-------------------------------------

//Function prototypes
//-------------------------------------

//Function implementations

static uint64_t slk_gamma_clamp(uint64_t v, float gamma)
{
   float scaled = (float)0x7fff*powf((float)v/(float)0x7fff,gamma);
   if(!isfinite(scaled))
      return scaled>0.f?0x7fff:0;
   if(!(scaled>0.f))
      return 0;
   if(scaled>=(float)0x7fff)
      return 0x7fff;
   return (uint64_t)(int)scaled;
}

void image64_gamma(Image64 *img, float gamma)
{
   if(img==NULL||!isfinite(gamma)||gamma==0.f)
      return;

#pragma omp parallel for
   for(int y = 0;y<img->height;y++)
   {
      for(int x = 0;x<img->width;x++)
      {
         uint64_t p = img->data[y*img->width+x];
         uint64_t a = color64_a(p);
         
         float fr = (float)color64_r(p);
         float fg = (float)color64_g(p);
         float fb = (float)color64_b(p);

         uint64_t r = slk_gamma_clamp((uint64_t)fr,gamma);
         uint64_t g = slk_gamma_clamp((uint64_t)fg,gamma);
         uint64_t b = slk_gamma_clamp((uint64_t)fb,gamma);

         img->data[y*img->width+x] = (r)|(g<<16)|(b<<32)|(a<<48);
      }
   }
}
//-------------------------------------
