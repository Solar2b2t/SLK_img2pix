#include "slk_limits.h"
#include <stddef.h>
#include <math.h>

int slk_image_dimensions_valid(int width, int height)
{
   if(width<=0||height<=0)
      return 0;
   if(width>SLK_MAX_IMAGE_DIM||height>SLK_MAX_IMAGE_DIM)
      return 0;
   if((long long)width*(long long)height>(long long)SLK_MAX_IMAGE_PIXELS)
      return 0;
   return 1;
}

void slk_image_dimensions_clamp(int *width, int *height)
{
   if(width==NULL||height==NULL)
      return;
   if(*width<1)
      *width = 1;
   if(*height<1)
      *height = 1;
   if(*width<=SLK_MAX_IMAGE_DIM&&*height<=SLK_MAX_IMAGE_DIM&&
      (long long)*width*(long long)*height<=(long long)SLK_MAX_IMAGE_PIXELS)
      return;

   double scale_x = (double)SLK_MAX_IMAGE_DIM/(double)*width;
   double scale_y = (double)SLK_MAX_IMAGE_DIM/(double)*height;
   double scale = scale_x<scale_y?scale_x:scale_y;
   if(scale>1.0)
      scale = 1.0;
   if(scale<1.0)
   {
      *width = (int)((double)*width*scale);
      *height = (int)((double)*height*scale);
   }
   if((long long)*width*(long long)*height>(long long)SLK_MAX_IMAGE_PIXELS)
   {
      scale = sqrt((double)SLK_MAX_IMAGE_PIXELS/((double)*width*(double)*height));
      *width = (int)((double)*width*scale);
      *height = (int)((double)*height*scale);
   }
   if(*width<1)
      *width = 1;
   if(*height<1)
      *height = 1;
   while((long long)*width*(long long)*height>(long long)SLK_MAX_IMAGE_PIXELS)
   {
      if(*width>=*height)
         *width -= 1;
      else
         *height -= 1;
   }
}

int slk_map_grid_dimensions(int columns, int rows, int *width, int *height)
{
   if(columns<1||rows<1||width==NULL||height==NULL)
      return 0;
   long long w = (long long)columns*128LL;
   long long h = (long long)rows*128LL;
   if(w>SLK_MAX_IMAGE_DIM||h>SLK_MAX_IMAGE_DIM||w*h>(long long)SLK_MAX_IMAGE_PIXELS)
      return 0;
   *width = (int)w;
   *height = (int)h;
   return 1;
}
