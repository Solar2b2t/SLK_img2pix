#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HLH_IMPLEMENTATION
#include "HLH_gui/HLH.h"

#include "shared/image.h"

Image8 *image8_new(int32_t width, int32_t height)
{
   if(width<=0||height<=0)
      return NULL;
   Image8 *img = (Image8 *)calloc(1,sizeof(Image8)+(size_t)width*(size_t)height);
   if(img==NULL)
      return NULL;
   img->width = width;
   img->height = height;
   return img;
}

Image32 *image32_new(int32_t width, int32_t height)
{
   if(width<=0||height<=0)
      return NULL;
   Image32 *img = (Image32 *)calloc(1,sizeof(Image32)+(size_t)width*(size_t)height*sizeof(uint32_t));
   if(img==NULL)
      return NULL;
   img->width = width;
   img->height = height;
   return img;
}

Image64 *image64_new(int32_t width, int32_t height)
{
   if(width<=0||height<=0)
      return NULL;
   Image64 *img = (Image64 *)calloc(1,sizeof(Image64)+(size_t)width*(size_t)height*sizeof(uint64_t));
   if(img==NULL)
      return NULL;
   img->width = width;
   img->height = height;
   return img;
}

Image64 *image64_dup(const Image64 *src)
{
   if(src==NULL)
      return NULL;
   Image64 *img = image64_new(src->width,src->height);
   if(img==NULL)
      return NULL;
   memcpy(img->data,src->data,(size_t)src->width*(size_t)src->height*sizeof(uint64_t));
   return img;
}
