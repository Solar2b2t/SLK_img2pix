/*
SLK_img2pixel - a tool for converting images to pixelart

Written in 2021,2023,2024 by Lukas Holzbeierlein (Captain4LK) email: captain4lk [at] tutanota [dot] com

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

static uint64_t slk_sharpen_clamp(int64_t v)
{
   if(v<0)
      return 0;
   if(v>0x7fff)
      return 0x7fff;
   return (uint64_t)v;
}

void image64_sharpen(Image64 *img, float amount)
{
   if(img==NULL||!isfinite(amount)||amount<1e-2f)
      return;

   Image64 *blur = image64_dup(img);
   if(blur==NULL)
      return;
   image64_blur(blur, 1.f);

   double amount_scaled = (double)amount*256.0;
   if(amount_scaled>1e9)
      amount_scaled = 1e9;
   int64_t amount_fixed = (int64_t)amount_scaled;

#pragma omp parallel for
   for(int y = 0;y<img->height;y++)
   {
      for(int x = 0;x<img->width;x++)
      {
         int i = y*img->width+x;
         int64_t r = (int64_t)color64_r(img->data[i]);
         int64_t rb = (int64_t)color64_r(blur->data[i]);
         int64_t g = (int64_t)color64_g(img->data[i]);
         int64_t gb = (int64_t)color64_g(blur->data[i]);
         int64_t b = (int64_t)color64_b(img->data[i]);
         int64_t bb = (int64_t)color64_b(blur->data[i]);

         uint64_t cr = slk_sharpen_clamp(r+((r-rb)*amount_fixed)/256);
         uint64_t cg = slk_sharpen_clamp(g+((g-gb)*amount_fixed)/256);
         uint64_t cb = slk_sharpen_clamp(b+((b-bb)*amount_fixed)/256);
         uint64_t ca = color64_a(img->data[i]);

         img->data[i] = cr|(cg<<16)|(cb<<32)|(ca<<48);
      }
   }

   free(blur);
}
//-------------------------------------
