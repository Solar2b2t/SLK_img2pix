/*
Written in 2024 by Lukas Holzbeierlein (Captain4LK) email: captain4lk [at] tutanota [dot] com

To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.

You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>. 
*/

//External includes
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "HLH/HLH_base.h"
#include "HLH_gui.h"

#define RPNG_IMPLEMENTATION
#define RPNG_DEFLATE_IMPLEMENTATION
#define RPNG_SHOW_LOG_INFO
#include "3rd/rpng.h"
//-------------------------------------

//Internal includes
#include "shared/color.h"
#include "shared/png.h"
//-------------------------------------

//#defines
//-------------------------------------

//Typedefs
//-------------------------------------

//Variables
//-------------------------------------

//Function prototypes
static Image8 *slk_png_image8_from_rgba(Image32 *img);
//-------------------------------------

//Function implementations

static Image8 *slk_png_image8_from_rgba(Image32 *img)
{
   if(img==NULL||img->width<=0||img->height<=0)
      return NULL;

   size_t pixel_count = (size_t)img->width*(size_t)img->height;
   uint32_t keys[512];
   uint16_t vals[512];
   memset(vals,0,sizeof(vals));
   uint32_t palette[256];
   int palette_count = 0;

   Image8 *exact = image8_new(img->width,img->height);
   if(exact==NULL)
      return NULL;

   int overflow = 0;
   for(size_t i = 0;i<pixel_count;i++)
   {
      uint32_t c = img->data[i];
      uint32_t slot = (c*2654435761u)&511u;
      int found = -1;
      while(vals[slot]!=0)
      {
         if(keys[slot]==c)
         {
            found = (int)vals[slot]-1;
            break;
         }
         slot = (slot+1u)&511u;
      }

      if(found<0)
      {
         if(palette_count>=256)
         {
            overflow = 1;
            break;
         }
         keys[slot] = c;
         vals[slot] = (uint16_t)(palette_count+1);
         palette[palette_count] = c;
         found = palette_count++;
      }
      exact->data[i] = (uint8_t)found;
   }

   if(!overflow)
   {
      exact->color_count = (uint32_t)palette_count;
      memcpy(exact->palette,palette,sizeof(uint32_t)*(size_t)palette_count);
      return exact;
   }

   free(exact);
   Image8 *img8 = image32to8(img);
   if(img8==NULL)
      return NULL;

   uint64_t sum_a[256] = {0};
   uint64_t counts[256] = {0};
   int color_count = img8->color_count>256?256:(int)img8->color_count;
   for(size_t i = 0;i<pixel_count;i++)
   {
      uint8_t index = img8->data[i];
      sum_a[index] += color32_a(img->data[i]);
      counts[index]++;
   }
   for(int i = 0;i<color_count;i++)
   {
      if(counts[i]>0)
      {
         uint32_t a = (uint32_t)(sum_a[i]/counts[i]);
         img8->palette[i] = (img8->palette[i]&0x00ffffffu)|(a<<24);
      }
   }

   return img8;
}

int png_save(const Image8 *img, const char *path)
{
   if(img==NULL||path==NULL)
      return 1;

   rpng_palette palette = {0};
   palette.color_count = img->color_count;
   rpng_color colors[256] = {0};
   for(int i = 0;i<img->color_count;i++)
   {
      colors[i].r = (uint8_t)color32_r(img->palette[i]);
      colors[i].g = (uint8_t)color32_g(img->palette[i]);
      colors[i].b = (uint8_t)color32_b(img->palette[i]);
      colors[i].a = (uint8_t)color32_a(img->palette[i]);
   }
   palette.colors = colors;
   return rpng_save_image_indexed(path,(const char *)img->data,img->width,img->height,palette);;
}

Image8 *png_load(const char *path)
{
   if(path==NULL)
      return NULL;

   int width;
   int height;
   int color_channels;
   int bit_depth;
   rpng_palette palette = {0};
   char *data = rpng_load_image_indexed(path,&width,&height,&palette);
   if(data!=NULL)
   {
      Image8 *img = image8_new(width,height);
      if(img==NULL)
      {
         free(data);
         free(palette.colors);
         return NULL;
      }
      int color_count = palette.color_count;
      if(color_count<0)
         color_count = 0;
      if(color_count>256)
         color_count = 256;
      img->color_count = (uint32_t)color_count;
      for(int i = 0;i<color_count;i++)
         img->palette[i] = color32(palette.colors[i].r,palette.colors[i].g,palette.colors[i].b,palette.colors[i].a);
      for(int i = 0;i<width*height;i++)
         img->data[i] = data[i];

      free(data);
      free(palette.colors);

      return img;
   }

   data = rpng_load_image(path,&width,&height,&color_channels,&bit_depth);
   if(data==NULL)
      return NULL;

   if(color_channels==1)
   {
      Image8 *img = image8_new(width,height);
      img->color_count = 256;
      for(int i = 0;i<256;i++)
         img->palette[i] = color32((uint8_t)i,(uint8_t)i,(uint8_t)i,255);

      if(bit_depth==16)
      {
         uint16_t *pix = (uint16_t *)data;
         for(int i = 0;i<width*height;i++)
            img->data[i] = (uint8_t)(pix[i]/256);
      }
      else
      {
         for(int i = 0;i<width*height;i++)
            img->data[i] = data[i];
      }

      free(data);

      return img;
   }
   else if(color_channels==2)
   {
      int has_alpha = 0;
      if(bit_depth==16)
      {
         uint16_t *pix = (uint16_t *)data;
         for(int i = 0;i<width*height;i++)
         {
            if((uint8_t)(pix[2*i+1]/256)!=255)
            {
               has_alpha = 1;
               break;
            }
         }
      }
      else
      {
         uint8_t *pix = (uint8_t *)data;
         for(int i = 0;i<width*height;i++)
         {
            if(pix[2*i+1]!=255)
            {
               has_alpha = 1;
               break;
            }
         }
      }

      if(has_alpha)
      {
         Image32 *rgba = image32_new(width,height);
         if(rgba==NULL)
         {
            free(data);
            return NULL;
         }
         if(bit_depth==16)
         {
            uint16_t *pix = (uint16_t *)data;
            for(int i = 0;i<width*height;i++)
            {
               uint8_t g = (uint8_t)(pix[2*i]/256);
               uint8_t a = (uint8_t)(pix[2*i+1]/256);
               rgba->data[i] = color32(g,g,g,a);
            }
         }
         else
         {
            uint8_t *pix = (uint8_t *)data;
            for(int i = 0;i<width*height;i++)
            {
               uint8_t g = pix[2*i];
               uint8_t a = pix[2*i+1];
               rgba->data[i] = color32(g,g,g,a);
            }
         }
         free(data);
         Image8 *img = slk_png_image8_from_rgba(rgba);
         free(rgba);
         return img;
      }

      Image8 *img = image8_new(width,height);
      img->color_count = 256;
      for(int i = 0;i<256;i++)
         img->palette[i] = color32((uint8_t)i,(uint8_t)i,(uint8_t)i,255);

      if(bit_depth==16)
      {
         uint16_t *pix = (uint16_t *)data;
         for(int i = 0;i<width*height;i++)
            img->data[i] = (uint8_t)(pix[2*i]/256);
      }
      else
      {
         for(int i = 0;i<width*height;i++)
            img->data[i] = data[2*i];
      }

      free(data);

      return img;
   }
   else if(color_channels==3)
   {
      Image32 *img = image32_new(width,height);

      if(bit_depth==16)
      {
         uint16_t *pix = (uint16_t *)data;
         for(int i = 0;i<width*height;i++)
            img->data[i] = color32((uint8_t)(pix[3*i]/256),(uint8_t)(pix[3*i+1]/256),(uint8_t)(pix[3*i+2]/256),255);
      }
      else
      {
         uint8_t *pix = (uint8_t *)data;
         for(int i = 0;i<width*height;i++)
            img->data[i] = color32(pix[3*i],pix[3*i+1],pix[3*i+2],255);
      }

      Image8 *img8 = image32to8(img);
      free(img);
      free(data);

      return img8;
   }
   else if(color_channels==4)
   {
      Image32 *img = image32_new(width,height);
      if(img==NULL)
      {
         free(data);
         return NULL;
      }

      int has_alpha = 0;
      if(bit_depth==16)
      {
         uint16_t *pix = (uint16_t *)data;
         for(int i = 0;i<width*height;i++)
         {
            uint8_t a = (uint8_t)(pix[4*i+3]/256);
            if(a!=255)
               has_alpha = 1;
            img->data[i] = color32((uint8_t)(pix[4*i]/256),(uint8_t)(pix[4*i+1]/256),(uint8_t)(pix[4*i+2]/256),a);
         }
      }
      else
      {
         uint8_t *pix = (uint8_t *)data;
         for(int i = 0;i<width*height;i++)
         {
            uint8_t a = pix[4*i+3];
            if(a!=255)
               has_alpha = 1;
            img->data[i] = color32(pix[4*i],pix[4*i+1],pix[4*i+2],a);
         }
      }

      Image8 *img8 = has_alpha?slk_png_image8_from_rgba(img):image32to8(img);
      free(img);
      free(data);

      return img8;
   }

   free(data);

   return NULL;
}
//-------------------------------------
