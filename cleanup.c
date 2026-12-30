#include "cleanup.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "shared/color.h"

typedef struct
{
   float l;
   float a;
   float b;
}SlkCleanupLab;

static SlkCleanupLab slk_cleanup_lab(uint32_t c)
{
   colorf lab = oklab_from_lsrgb(lsrgb_from_color32(c|0xff000000u));
   SlkCleanupLab out = {lab.c[0],lab.c[1],lab.c[2]};
   return out;
}

static float slk_cleanup_dist(SlkCleanupLab a, SlkCleanupLab b)
{
   float dl = a.l-b.l;
   float da = a.a-b.a;
   float db = a.b-b.b;
   return sqrtf(dl*dl+da*da+db*db);
}

static unsigned char *slk_cleanup_detail_mask(const Image64 *source)
{
   if(source==NULL||source->width<=0||source->height<=0)
      return NULL;

   int w = source->width;
   int h = source->height;
   unsigned char *mask = (unsigned char *)calloc((size_t)w*(size_t)h,1);
   if(mask==NULL)
      return NULL;

   for(int y = 0;y<h;y++)
   {
      for(int x = 0;x<w;x++)
      {
         uint32_t c = color64_to_32(source->data[(size_t)y*(size_t)w+(size_t)x]);
         if(color32_a(c)<128)
         {
            mask[(size_t)y*(size_t)w+(size_t)x] = 1;
            continue;
         }

         int r = (int)color32_r(c);
         int g = (int)color32_g(c);
         int b = (int)color32_b(c);
         int detail = 0;
         static const int ox[2] = {1,0};
         static const int oy[2] = {0,1};
         for(int d = 0;d<2;d++)
         {
            int nx = x+ox[d];
            int ny = y+oy[d];
            if(nx>=w||ny>=h)
               continue;
            uint32_t n = color64_to_32(source->data[(size_t)ny*(size_t)w+(size_t)nx]);
            int dr = abs(r-(int)color32_r(n));
            int dg = abs(g-(int)color32_g(n));
            int db = abs(b-(int)color32_b(n));
            int dm = dr>dg?dr:dg;
            if(db>dm) dm = db;
            if(dm>=22)
               detail = 1;
         }
         mask[(size_t)y*(size_t)w+(size_t)x] = (unsigned char)detail;
      }
   }

   return mask;
}

void slk_cleanup_apply(Image8 *img, Image32 *preview, const uint32_t *palette,
                       int palette_colors, const Image64 *source,
                       const SLK_cleanup_config *config)
{
   if(img==NULL||preview==NULL||palette==NULL||config==NULL||!config->enabled)
      return;
   if(config->min_region<=1||config->strength<=0.0f)
      return;

   int w = img->width;
   int h = img->height;
   size_t count = (size_t)w*(size_t)h;
   if(count==0)
      return;

   int max_region = config->min_region;
   float max_dist = 0.012f+0.16f*config->strength;
   SlkCleanupLab pals[256];
   int color_count = palette_colors<256?palette_colors:256;
   for(int i = 0;i<color_count;i++)
      pals[i] = slk_cleanup_lab(palette[i]);

   unsigned char *visited = (unsigned char *)calloc(count,1);
   int *queue = (int *)malloc(count*sizeof(int));
   unsigned char *detail = config->protect_details?slk_cleanup_detail_mask(source):NULL;
   if(visited==NULL||queue==NULL)
   {
      free(visited);
      free(queue);
      free(detail);
      return;
   }

   int neighbor_count[256] = {0};
   int neighbor_stamp[256] = {0};
   int stamp = 0;

   for(size_t start = 0;start<count;start++)
   {
      if(visited[start])
         continue;

      int index = img->data[start];
      int head = 0;
      int tail = 0;
      queue[tail++] = (int)start;
      visited[start] = 1;

      int touches_border = 0;
      int protected_pixel = 0;
      while(head<tail)
      {
         int p = queue[head++];
         int x = p%w;
         int y = p/w;
         if(x==0||y==0||x==w-1||y==h-1)
            touches_border = 1;
         if(detail!=NULL&&detail[p])
            protected_pixel = 1;

         static const int ox[4] = {1,-1,0,0};
         static const int oy[4] = {0,0,1,-1};
         for(int d = 0;d<4;d++)
         {
            int nx = x+ox[d];
            int ny = y+oy[d];
            if(nx<0||ny<0||nx>=w||ny>=h)
               continue;
            int np = ny*w+nx;
            if(visited[np])
               continue;
            if(img->data[np]==(uint8_t)index)
            {
               visited[np] = 1;
               queue[tail++] = np;
            }
         }
      }

      if(tail>=max_region||touches_border||protected_pixel)
         continue;

      //Count adjacent palette regions only after a component qualifies.
      ++stamp;
      int touched[256];
      int touched_count = 0;
      for(int q = 0;q<tail;q++)
      {
         int p = queue[q];
         int x = p%w;
         int y = p/w;
         static const int ox[4] = {1,-1,0,0};
         static const int oy[4] = {0,0,1,-1};
         for(int d = 0;d<4;d++)
         {
            int nx = x+ox[d];
            int ny = y+oy[d];
            if(nx<0||ny<0||nx>=w||ny>=h)
               continue;
            int nb = img->data[ny*w+nx];
            if(nb==(uint8_t)index||nb>=color_count)
               continue;
            if(neighbor_stamp[nb]!=stamp)
            {
               neighbor_stamp[nb] = stamp;
               neighbor_count[nb] = 0;
               touched[touched_count++] = nb;
            }
            neighbor_count[nb]++;
         }
      }

      int best = -1;
      int best_count = 0;
      float best_dist = max_dist;
      for(int t = 0;t<touched_count;t++)
      {
         int nb = touched[t];
         float dist = slk_cleanup_dist(pals[index],pals[nb]);
         if(dist>max_dist)
            continue;
         if(neighbor_count[nb]>best_count||
            (neighbor_count[nb]==best_count&&dist<best_dist))
         {
            best = nb;
            best_count = neighbor_count[nb];
            best_dist = dist;
         }
      }

      if(best<0)
         continue;

      for(int q = 0;q<tail;q++)
      {
         int p = queue[q];
         img->data[p] = (uint8_t)best;
         preview->data[p] = palette[best];
      }
   }

   free(detail);
   free(visited);
   free(queue);
}
