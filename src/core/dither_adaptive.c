#include "dither_adaptive.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifdef _OPENMP
#include <omp.h>
#endif

#include "shared/color.h"

#define SLK_FLAT_GRAD_LOW 0.00002f
#define SLK_FLAT_GRAD_HIGH 0.00010f
#define SLK_FLAT_RANGE_LOW 0.00004f
#define SLK_FLAT_RANGE_HIGH 0.00020f

#define SLK_EDGE_DELTA_LOW 0.03125f
#define SLK_EDGE_DELTA_HIGH 0.15686275f

struct SlkDitherGuard
{
   int width;
   int height;
   float flat_protection;
   float edge_protection;
   int alpha_threshold;
   unsigned char *flatness;
   uint64_t *original;
};

typedef struct
{
   float r;
   float g;
   float b;
}SlkRgb;

static float slk_clamp01(float v)
{
   if(v<0.0f)
      return 0.0f;
   if(v>1.0f)
      return 1.0f;
   return v;
}

static float slk_smoothstep(float edge0, float edge1, float v)
{
   float t = slk_clamp01((v-edge0)/(edge1-edge0));
   return t*t*(3.0f-2.0f*t);
}

static SlkRgb slk_rgb_at(const Image64 *img, int x, int y)
{
   uint64_t c = img->data[(size_t)y*(size_t)img->width+(size_t)x];
   SlkRgb out;
   out.r = (float)color64_r(c)/32767.0f;
   out.g = (float)color64_g(c)/32767.0f;
   out.b = (float)color64_b(c)/32767.0f;
   return out;
}

static SlkRgb slk_rgb64(uint64_t c)
{
   SlkRgb out;
   out.r = (float)color64_r(c)/32767.0f;
   out.g = (float)color64_g(c)/32767.0f;
   out.b = (float)color64_b(c)/32767.0f;
   return out;
}

static float slk_rgb_delta(SlkRgb a, SlkRgb b)
{
   float dr = fabsf(a.r-b.r);
   float dg = fabsf(a.g-b.g);
   float db = fabsf(a.b-b.b);
   float d = dr>dg?dr:dg;
   return d>db?d:db;
}

static void slk_classify_flatness(SlkDitherGuard *guard, const Image64 *img)
{
   int w = img->width;
   int h = img->height;

#pragma omp parallel for
   for(int y = 0;y<h;y++)
   {
      for(int x = 0;x<w;x++)
      {
         size_t index = (size_t)y*(size_t)w+(size_t)x;
         if(x<1||y<1||x>=w-1||y>=h-1)
         {
            guard->flatness[index] = 0;
            continue;
         }

         SlkRgb c = slk_rgb_at(img,x,y);
         float grad = 0.0f;
         float range = 0.0f;

         for(int oy = -1;oy<=1;oy++)
         {
            for(int ox = -1;ox<=1;ox++)
            {
               if(ox==0&&oy==0)
                  continue;
               SlkRgb n = slk_rgb_at(img,x+ox,y+oy);
               float d = slk_rgb_delta(c,n);
               if(d>range)
                  range = d;
               if(abs(ox)+abs(oy)==1&&d>grad)
                  grad = d;
            }
         }

         //A wider probe distinguishes a genuinely flat fill from a locally
         //constant plateau inside a gradual gradient.
         const int probe[4][2] = {{8,0},{-8,0},{0,8},{0,-8}};
         for(int pi = 0;pi<4;pi++)
         {
            int px = x+probe[pi][0];
            int py = y+probe[pi][1];
            if(px<0||py<0||px>=w||py>=h)
               continue;
            float d = slk_rgb_delta(c,slk_rgb_at(img,px,py));
            if(d>range)
               range = d;
         }

         float g = 1.0f-slk_smoothstep(SLK_FLAT_GRAD_LOW,SLK_FLAT_GRAD_HIGH,grad);
         float r = 1.0f-slk_smoothstep(SLK_FLAT_RANGE_LOW,SLK_FLAT_RANGE_HIGH,range);
         float flat = g*r;
         guard->flatness[index] = (unsigned char)(flat*255.0f+0.5f);
      }
   }
}

SlkDitherGuard *slk_dither_guard_create(const Image64 *img, float flat_protection,
                                        float edge_protection, int alpha_threshold)
{
   if(img==NULL||img->width<=0||img->height<=0)
      return NULL;

   if(flat_protection<=0.0f&&edge_protection<=0.0f)
      return NULL;

   SlkDitherGuard *guard = (SlkDitherGuard *)calloc(1,sizeof(*guard));
   if(guard==NULL)
      return NULL;

   guard->width = img->width;
   guard->height = img->height;
   guard->flat_protection = flat_protection>0.0f?flat_protection:0.0f;
   guard->edge_protection = edge_protection>0.0f?edge_protection:0.0f;
   guard->alpha_threshold = alpha_threshold;

   if(guard->flat_protection>0.0f)
   {
      guard->flatness = (unsigned char *)calloc((size_t)img->width*(size_t)img->height,sizeof(unsigned char));
      if(guard->flatness==NULL)
      {
         slk_dither_guard_free(guard);
         return NULL;
      }
      slk_classify_flatness(guard,img);
   }

   if(guard->edge_protection>0.0f)
   {
      size_t bytes = (size_t)img->width*(size_t)img->height*sizeof(uint64_t);
      guard->original = (uint64_t *)malloc(bytes);
      if(guard->original==NULL)
      {
         slk_dither_guard_free(guard);
         return NULL;
      }
      memcpy(guard->original,img->data,bytes);
   }

   return guard;
}

void slk_dither_guard_free(SlkDitherGuard *guard)
{
   if(guard==NULL)
      return;
   free(guard->flatness);
   free(guard->original);
   free(guard);
}

float slk_dither_guard_flatness_at(const SlkDitherGuard *guard, int x, int y)
{
   if(guard==NULL||guard->flatness==NULL||x<0||y<0||x>=guard->width||y>=guard->height)
      return 0.0f;
   return (float)guard->flatness[(size_t)y*(size_t)guard->width+(size_t)x]/255.0f;
}

float slk_dither_guard_flat_factor(const SlkDitherGuard *guard, int x, int y)
{
   if(guard==NULL||guard->flat_protection<=0.0f||x<0||y<0||x>=guard->width||y>=guard->height)
      return 1.0f;
   float flat = slk_dither_guard_flatness_at(guard,x,y);
   return 1.0f-guard->flat_protection*flat;
}

float slk_dither_guard_connection(const SlkDitherGuard *guard, int sx, int sy, int tx, int ty)
{
   if(guard==NULL||guard->edge_protection<=0.0f||guard->original==NULL)
      return 1.0f;
   if(tx<0||ty<0||tx>=guard->width||ty>=guard->height)
      return 0.0f;

   size_t si = (size_t)sy*(size_t)guard->width+(size_t)sx;
   size_t ti = (size_t)ty*(size_t)guard->width+(size_t)tx;
   uint64_t sc = guard->original[si];
   uint64_t tc = guard->original[ti];

   if((int)(color64_a(tc)/128)<guard->alpha_threshold)
      return 0.0f;

   SlkRgb s = slk_rgb64(sc);
   SlkRgb t = slk_rgb64(tc);
   float delta = slk_rgb_delta(s,t);
   float da = fabsf((float)color64_a(sc)-(float)color64_a(tc))/32767.0f;
   if(da>delta)
      delta = da;

   float edge = slk_smoothstep(SLK_EDGE_DELTA_LOW,SLK_EDGE_DELTA_HIGH,delta);
   return 1.0f-guard->edge_protection*edge;
}
