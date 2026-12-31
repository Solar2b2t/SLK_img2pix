/*
SLK_img2pixel - a tool for converting images to pixelart

Written in 2023,2024 by Lukas Holzbeierlein (Captain4LK) email: captain4lk [at] tutanota [dot] com

To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.

You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>. 
*/

//External includes
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

#include "HLH.h"
//-------------------------------------

//Internal includes
#include "img2pixel.h"
//-------------------------------------

//#defines
//-------------------------------------

//Typedefs
//-------------------------------------

//Variables
//-------------------------------------

//Function prototypes
static void boxblur_line(const uint16_t * restrict src, uint16_t * restrict dst, int width, float rad, uint64_t *prefix);
//-------------------------------------

//Function implementations

void image64_blur(Image64 *img, float sz)
{
   if(img==NULL)
      return;

   if(!isfinite(sz)||sz<=0.01f)
      return;

   if(img->width<=0||img->height<=0)
      return;

   //Horizontal: three box passes approximate a Gaussian (central limit
   //theorem). Each pass is bounds-safe and edge-clamped.
#pragma omp parallel
   {
      uint64_t *buffer0 = malloc(sizeof(*buffer0)*(size_t)img->width);
      uint64_t *buffer1 = malloc(sizeof(*buffer1)*(size_t)img->width);
      //Reuse one prefix-sum scratch buffer per thread instead of allocating
      //it for every row and every box pass.
      uint64_t *scratch = malloc(sizeof(*scratch)*4u*(size_t)(img->width+1));
      //Every thread must enter the omp for region (it contains a barrier),
      //so on allocation failure we still iterate and simply skip the row.
#pragma omp for
      for(int y = 0;y<img->height;y++)
      {
         if(buffer0==NULL||buffer1==NULL||scratch==NULL)
            continue;
         boxblur_line((uint16_t *)(img->data+(size_t)y*(size_t)img->width),(uint16_t *)buffer0,img->width,sz,scratch);
         boxblur_line((uint16_t *)buffer0,(uint16_t *)buffer1,img->width,sz,scratch);
         boxblur_line((uint16_t *)buffer1,(uint16_t *)(img->data+(size_t)y*(size_t)img->width),img->width,sz,scratch);
      }
      free(buffer0);
      free(buffer1);
      free(scratch);
   }

   //Vertical
#pragma omp parallel
   {
      uint64_t *buffer0 = malloc(sizeof(*buffer0)*(size_t)img->height);
      uint64_t *buffer1 = malloc(sizeof(*buffer1)*(size_t)img->height);
      uint64_t *scratch = malloc(sizeof(*scratch)*4u*(size_t)(img->height+1));
#pragma omp for
      for(int x = 0;x<img->width;x++)
      {
         if(buffer0==NULL||buffer1==NULL||scratch==NULL)
            continue;
         for(int y = 0;y<img->height;y++)
            buffer0[y] = img->data[(size_t)y*(size_t)img->width+(size_t)x];

         boxblur_line((uint16_t *)buffer0,(uint16_t *)buffer1,img->height,sz,scratch);
         boxblur_line((uint16_t *)buffer1,(uint16_t *)buffer0,img->height,sz,scratch);
         boxblur_line((uint16_t *)buffer0,(uint16_t *)buffer1,img->height,sz,scratch);

         //The result of the third pass lives in buffer1 (the previous
         //code copied buffer0 back, discarding the last box pass).
         for(int y = 0;y<img->height;y++)
            img->data[(size_t)y*(size_t)img->width+(size_t)x] = buffer1[y];
      }
      free(buffer0);
      free(buffer1);
      free(scratch);
   }
}

//Bounds-safe fractional box blur for a single line of RGBA16 pixels.
//Uses edge clamping (the classic "replicate border" rule) and a prefix sum
//so work is O(width) regardless of radius. The kernel is a radius-r box
//with an anti-aliased fringe of weight alpha/64 at distance r+1, matching
//the fractional box-blur approximation used by the rest of the program.
static void boxblur_line(const uint16_t * restrict src, uint16_t * restrict dst, int width, float rad, uint64_t *prefix)
{
   if(src==NULL||dst==NULL||width<=0)
      return;

   if(!isfinite(rad)||rad<0.0f)
      rad = 0.0f;

   int r = (int)floorf(rad);
   float frac = rad-(float)r;
   int alpha = (int)(frac*64.0f+0.5f);
   if(alpha>=64)
   {
      r++;
      alpha = 0;
   }

   //A radius wider than the line is pointless; clamping keeps the sums
   //and the weights consistent.
   if(r>width-1)
      r = width-1;

   const int64_t total_weight = (int64_t)(2*r+1)*64+2*(int64_t)alpha;
   if(total_weight<=0)
   {
      for(int x = 0;x<width;x++)
         for(int c = 0;c<4;c++)
            dst[x*4+c] = src[x*4+c];
      return;
   }

   //prefix[c*(width+1)+i] = sum of channel c over [0,i)
   if(prefix==NULL)
   {
      for(int x = 0;x<width;x++)
         for(int c = 0;c<4;c++)
            dst[x*4+c] = src[x*4+c];
      return;
   }

   for(int c = 0;c<4;c++)
   {
      uint64_t *p = prefix+(size_t)c*(size_t)(width+1);
      p[0] = 0;
      for(int x = 0;x<width;x++)
         p[x+1] = p[x]+src[(size_t)x*4u+(size_t)c];
   }

   for(int x = 0;x<width;x++)
   {
      int lo = x-r;
      int hi = x+r;

      for(int c = 0;c<4;c++)
      {
         const uint64_t *p = prefix+(size_t)c*(size_t)(width+1);
         uint64_t window = 0;

         int clo = lo<0?0:lo;
         int chi = hi>width-1?width-1:hi;

         //Pixels of the window that fall outside the line replicate the
         //nearest border pixel.
         if(lo<0)
            window += (uint64_t)(-lo)*(uint64_t)src[c];
         if(hi>width-1)
            window += (uint64_t)(hi-(width-1))*(uint64_t)src[(size_t)(width-1)*4u+(size_t)c];
         window += p[chi+1]-p[clo];

         //Two fractional fringe taps immediately outside the full window.
         int left_idx = x-r-1;
         int right_idx = x+r+1;
         if(left_idx<0)
            left_idx = 0;
         if(left_idx>width-1)
            left_idx = width-1;
         if(right_idx<0)
            right_idx = 0;
         if(right_idx>width-1)
            right_idx = width-1;

         uint64_t weighted = window*64u+
            (uint64_t)alpha*((uint64_t)src[(size_t)left_idx*4u+(size_t)c]+
                             (uint64_t)src[(size_t)right_idx*4u+(size_t)c]);
         uint64_t value = (weighted+(uint64_t)(total_weight/2))/(uint64_t)total_weight;
         if(value>65535u)
            value = 65535u;
         dst[(size_t)x*4u+(size_t)c] = (uint16_t)value;
      }
   }
}
//-------------------------------------
