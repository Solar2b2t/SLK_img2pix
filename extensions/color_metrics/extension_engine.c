/*
 * Metric-aware quantization engine for extension color-distance plugins.
 *
 * Supports nearest mapping, Bayer/cluster ordered dithering, and the common
 * error-diffusion kernels. The engine operates on a private copy of the
 * input image so a failed extension path can safely fall back to the stock
 * image64_dither implementation.
 */

#include "extension_engine.h"
#include "shared/color.h"
#include "shared/image.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
   int dx;
   int dy;
   float weight;
}SlkExtKernelEntry;

static const float slk_bayer8x8[64] = {
    0,32, 8,40, 2,34,10,42,
   48,16,56,24,50,18,58,26,
   12,44, 4,36,14,46, 6,38,
   60,28,52,20,62,30,54,22,
    3,35,11,43, 1,33, 9,41,
   51,19,59,27,49,17,57,25,
   15,47, 7,39,13,45, 5,37,
   63,31,55,23,61,29,53,21,
};

static const float slk_bayer4x4[16] = {
    0, 8, 2,10,
   12, 4,14, 6,
    3,11, 1, 9,
   15, 7,13, 5,
};

static const float slk_bayer2x2[4] = {
   0,2,
   3,1,
};

static const float slk_cluster8x8[64] = {
   24,10,12,26,35,47,49,37,
    8, 0, 2,14,45,59,61,51,
   22, 6, 4,16,43,57,63,53,
   30,20,18,28,33,41,55,39,
   34,46,48,36,25,11,13,27,
   44,58,60,50, 9, 1, 3,15,
   42,56,62,52,23, 7, 5,17,
   32,40,54,38,31,21,19,29,
};

static const float slk_cluster4x4[16] = {
   12, 5, 6,13,
    4, 0, 1, 7,
   11, 3, 2, 8,
   15,10, 9,14,
};

static const float slk_bayer3x3[9] = {
   1,3,7,
   8,0,4,
   6,5,2,
};

static const float slk_bayer5x5[25] = {
   18, 4,12,20, 1,
    7,19, 6,15,23,
   21, 0,13,24, 3,
   22,11,14, 8, 9,
    5,16, 2,10,17,
};

static int slk_alpha_below(uint64_t p, int threshold)
{
   return (int)(color64_a(p)>>7)<threshold;
}

static int slk_is_threshold_mode(SLK_dither mode)
{
   return mode==SLK_DITHER_BAYER8X8||mode==SLK_DITHER_BAYER4X4||
          mode==SLK_DITHER_BAYER2X2||mode==SLK_DITHER_BAYER5X5||
          mode==SLK_DITHER_BAYER3X3||mode==SLK_DITHER_CLUSTER8X8||
          mode==SLK_DITHER_CLUSTER4X4;
}

static const float *slk_threshold_matrix(SLK_dither mode, int *size)
{
   switch(mode)
   {
   case SLK_DITHER_BAYER2X2: *size = 2; return slk_bayer2x2;
   case SLK_DITHER_BAYER3X3: *size = 3; return slk_bayer3x3;
   case SLK_DITHER_BAYER4X4: *size = 4; return slk_bayer4x4;
   case SLK_DITHER_BAYER5X5: *size = 5; return slk_bayer5x5;
   case SLK_DITHER_CLUSTER4X4: *size = 4; return slk_cluster4x4;
   case SLK_DITHER_CLUSTER8X8: *size = 8; return slk_cluster8x8;
   case SLK_DITHER_BAYER8X8:
   default: *size = 8; return slk_bayer8x8;
   }
}

static int slk_nearest(const SlkColorMetricRun *run, uint32_t color,
                       const float palette[256][3], int palette_colors)
{
   float c[3];
   run->plugin->from_srgb8(run->state,color,c);
   int best = 0;
   double best_dist = DBL_MAX;
   for(int i = 0;i<palette_colors;i++)
   {
      //Palette entry is the reference color (first argument), which matters
      //for directional metrics such as CMC l:c.
      double d = run->plugin->distance(run->state,palette[i],c);
      if(d<best_dist)
      {
         best_dist = d;
         best = i;
      }
   }
   return best;
}

static void slk_apply_error(Image64 *img, int x, int y, float er, float eg, float eb)
{
   if(x<0||y<0||x>=img->width||y>=img->height)
      return;

   uint64_t p = img->data[(size_t)y*(size_t)img->width+(size_t)x];
   int64_t r = (int64_t)lroundf((float)color64_r(p)+er*128.0f);
   int64_t g = (int64_t)lroundf((float)color64_g(p)+eg*128.0f);
   int64_t b = (int64_t)lroundf((float)color64_b(p)+eb*128.0f);
   if(r<0) r = 0;
   if(r>0x7fff) r = 0x7fff;
   if(g<0) g = 0;
   if(g>0x7fff) g = 0x7fff;
   if(b<0) b = 0;
   if(b>0x7fff) b = 0x7fff;
   uint64_t a = color64_a(p);
   img->data[(size_t)y*(size_t)img->width+(size_t)x] =
      (uint64_t)r|((uint64_t)g<<16)|((uint64_t)b<<32)|(a<<48);
}

static int slk_closest_map(Image64 *work, const SLK_dither_config *config,
                           const SlkColorMetricRun *run, const float palette[256][3],
                           Image8 *out, Image32 *out32)
{
   for(int y = 0;y<work->height;y++)
   {
      for(int x = 0;x<work->width;x++)
      {
         size_t idx = (size_t)y*(size_t)work->width+(size_t)x;
         uint64_t p = work->data[idx];
         if(slk_alpha_below(p,config->alpha_threshold))
         {
            out->data[idx] = 0;
            out32->data[idx] = 0;
            continue;
         }

         int c = slk_nearest(run,color64_to_32(p),palette,config->palette_colors);
         out->data[idx] = (uint8_t)c;
         out32->data[idx] = config->palette[c];
      }
   }
   return 0;
}

static void slk_apply_threshold(Image64 *work, const SLK_dither_config *config)
{
   int size = 8;
   const float *matrix = slk_threshold_matrix(config->dither_mode,&size);
   float amount = config->dither_amount;
   if(!isfinite(amount)) amount = 0.0f;
   if(amount<0.0f) amount = 0.0f;
   if(amount>1.0f) amount = 1.0f;
   float denom = (float)(size*size);

   for(int y = 0;y<work->height;y++)
   {
      for(int x = 0;x<work->width;x++)
      {
         size_t idx = (size_t)y*(size_t)work->width+(size_t)x;
         uint64_t p = work->data[idx];
         if(slk_alpha_below(p,config->alpha_threshold))
            continue;
         float threshold = matrix[(y%size)*size+(x%size)]/denom;
         float offset = 32767.0f*amount*(threshold-0.5f);
         int64_t r = (int64_t)lroundf((float)color64_r(p)+offset);
         int64_t g = (int64_t)lroundf((float)color64_g(p)+offset);
         int64_t b = (int64_t)lroundf((float)color64_b(p)+offset);
         if(r<0) r = 0;
         if(r>0x7fff) r = 0x7fff;
         if(g<0) g = 0;
         if(g>0x7fff) g = 0x7fff;
         if(b<0) b = 0;
         if(b>0x7fff) b = 0x7fff;
         uint64_t a = color64_a(p);
         work->data[idx] = (uint64_t)r|((uint64_t)g<<16)|((uint64_t)b<<32)|(a<<48);
      }
   }
}

static int slk_diffusion_map(Image64 *work, const SLK_dither_config *config,
                             const SlkColorMetricRun *run, const float palette[256][3],
                             Image8 *out, Image32 *out32,
                             const SlkExtKernelEntry *kernel, int kernel_count,
                             int grayscale)
{
   float strength = config->diffusion_strength;
   if(!isfinite(strength)) strength = 1.0f;
   if(strength<0.0f) strength = 0.0f;
   if(strength>1.0f) strength = 1.0f;

   for(int y = 0;y<work->height;y++)
   {
      for(int x = 0;x<work->width;x++)
      {
         size_t idx = (size_t)y*(size_t)work->width+(size_t)x;
         uint64_t p = work->data[idx];
         if(slk_alpha_below(p,config->alpha_threshold))
         {
            out->data[idx] = 0;
            out32->data[idx] = 0;
            continue;
         }

         uint32_t color = color64_to_32(p);
         int c = slk_nearest(run,color,palette,config->palette_colors);
         out->data[idx] = (uint8_t)c;
         out32->data[idx] = config->palette[c];

         float er = (float)color32_r(color)-(float)color32_r(config->palette[c]);
         float eg = (float)color32_g(color)-(float)color32_g(config->palette[c]);
         float eb = (float)color32_b(color)-(float)color32_b(config->palette[c]);
         if(grayscale)
         {
            float e = (er+eg+eb)/3.0f;
            er = e;
            eg = e;
            eb = e;
         }
         for(int k = 0;k<kernel_count;k++)
         {
            float w = kernel[k].weight*strength;
            slk_apply_error(work,x+kernel[k].dx,y+kernel[k].dy,er*w,eg*w,eb*w);
         }
      }
   }
   return 0;
}

static int slk_engine_mode(Image64 *work, const SLK_dither_config *config,
                           const SlkColorMetricRun *run, const float palette[256][3],
                           Image8 *out, Image32 *out32)
{
   static const SlkExtKernelEntry floyd[] = {
      {1,0,7.f/16.f},{-1,1,3.f/16.f},{0,1,5.f/16.f},{1,1,1.f/16.f},
   };
   static const SlkExtKernelEntry atkinson[] = {
      {1,0,1.f/8.f},{2,0,1.f/8.f},{-1,1,1.f/8.f},{0,1,1.f/8.f},{1,1,1.f/8.f},{0,2,1.f/8.f},
   };
   static const SlkExtKernelEntry stucki[] = {
      {1,0,8.f/42.f},{2,0,4.f/42.f},
      {-2,1,2.f/42.f},{-1,1,4.f/42.f},{0,1,8.f/42.f},{1,1,4.f/42.f},{2,1,2.f/42.f},
      {-2,2,1.f/42.f},{-1,2,2.f/42.f},{0,2,4.f/42.f},{1,2,2.f/42.f},{2,2,1.f/42.f},
   };
   static const SlkExtKernelEntry burkes[] = {
      {1,0,8.f/32.f},{2,0,4.f/32.f},
      {-2,1,2.f/32.f},{-1,1,4.f/32.f},{0,1,8.f/32.f},{1,1,4.f/32.f},{2,1,2.f/32.f},
   };
   static const SlkExtKernelEntry sierra[] = {
      {1,0,5.f/32.f},{2,0,3.f/32.f},
      {-2,1,2.f/32.f},{-1,1,4.f/32.f},{0,1,5.f/32.f},{1,1,4.f/32.f},{2,1,2.f/32.f},
      {-1,2,2.f/32.f},{0,2,3.f/32.f},{1,2,2.f/32.f},
   };
   static const SlkExtKernelEntry sierra_two_row[] = {
      {1,0,4.f/16.f},{2,0,3.f/16.f},
      {-2,1,1.f/16.f},{-1,1,2.f/16.f},{0,1,3.f/16.f},{1,1,2.f/16.f},{2,1,1.f/16.f},
   };
   static const SlkExtKernelEntry sierra_lite[] = {
      {1,0,2.f/4.f},{-1,1,1.f/4.f},{0,1,1.f/4.f},
   };

   if(slk_is_threshold_mode(config->dither_mode))
      slk_apply_threshold(work,config);

   switch(config->dither_mode)
   {
   case SLK_DITHER_FLOYD:
      return slk_diffusion_map(work,config,run,palette,out,out32,floyd,(int)(sizeof(floyd)/sizeof(floyd[0])),0);
   case SLK_DITHER_FLOYD2:
      return slk_diffusion_map(work,config,run,palette,out,out32,floyd,(int)(sizeof(floyd)/sizeof(floyd[0])),1);
   case SLK_DITHER_ATKINSON:
      return slk_diffusion_map(work,config,run,palette,out,out32,atkinson,(int)(sizeof(atkinson)/sizeof(atkinson[0])),0);
   case SLK_DITHER_STUCKI:
      return slk_diffusion_map(work,config,run,palette,out,out32,stucki,(int)(sizeof(stucki)/sizeof(stucki[0])),0);
   case SLK_DITHER_BURKES:
      return slk_diffusion_map(work,config,run,palette,out,out32,burkes,(int)(sizeof(burkes)/sizeof(burkes[0])),0);
   case SLK_DITHER_SIERRA:
      return slk_diffusion_map(work,config,run,palette,out,out32,sierra,(int)(sizeof(sierra)/sizeof(sierra[0])),0);
   case SLK_DITHER_SIERRA_TWOROW:
      return slk_diffusion_map(work,config,run,palette,out,out32,sierra_two_row,(int)(sizeof(sierra_two_row)/sizeof(sierra_two_row[0])),0);
   case SLK_DITHER_SIERRA_LITE:
      return slk_diffusion_map(work,config,run,palette,out,out32,sierra_lite,(int)(sizeof(sierra_lite)/sizeof(sierra_lite[0])),0);
   case SLK_DITHER_NONE:
   case SLK_DITHER_BAYER8X8:
   case SLK_DITHER_BAYER4X4:
   case SLK_DITHER_BAYER2X2:
   case SLK_DITHER_CLUSTER8X8:
   case SLK_DITHER_CLUSTER4X4:
   case SLK_DITHER_BAYER5X5:
   case SLK_DITHER_BAYER3X3:
      return slk_closest_map(work,config,run,palette,out,out32);
   case SLK_DITHER_MEDIAN_CUT:
   case SLK_DITHER_PICOCAD:
   default:
      return -1;
   }
}

int slk_extension_dither(const Image64 *img, const SLK_dither_config *config,
                         const SlkColorMetricRun *run, SLK_img8and32 *out,
                         char *err, size_t errsz)
{
   if(err!=NULL&&errsz>0)
      err[0] = '\0';
   if(out==NULL)
      return -1;
   out->img8 = NULL;
   out->img32 = NULL;
   if(img==NULL||config==NULL||run==NULL||run->plugin==NULL||run->state==NULL)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"invalid extension dither arguments");
      return -1;
   }
   if(img->width<=0||img->height<=0)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"invalid image dimensions");
      return -1;
   }
   if(run->plugin->abi_version!=SLK_COLOR_PLUGIN_ABI||
      run->plugin->from_srgb8==NULL||run->plugin->distance==NULL)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"color metric plugin is invalid or incompatible");
      return -1;
   }
   size_t sw = (size_t)img->width;
   size_t sh = (size_t)img->height;
   if(sw>SIZE_MAX/sh||sw*sh>SIZE_MAX/sizeof(uint64_t))
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"image dimensions are too large");
      return -1;
   }

   SLK_dither_config cfg = *config;
   slk_dither_config_normalize(&cfg);
   if(cfg.flat_protection>0.0f||cfg.edge_protection>0.0f)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"flat/edge adaptive protection is not supported by the extension engine");
      return -1;
   }
   if(cfg.dither_mode==SLK_DITHER_MEDIAN_CUT||cfg.dither_mode==SLK_DITHER_PICOCAD)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"dither mode %d is not supported by the extension engine",(int)cfg.dither_mode);
      return -1;
   }

   int palette_colors = cfg.palette_colors;
   if(palette_colors<1) palette_colors = 1;
   if(palette_colors>256) palette_colors = 256;
   cfg.palette_colors = palette_colors;

   Image64 *work = image64_dup(img);
   if(work==NULL)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"out of memory copying image");
      return -1;
   }

   Image8 *out8 = image8_new(img->width,img->height);
   Image32 *out32 = image32_new(img->width,img->height);
   if(out8==NULL||out32==NULL)
   {
      free(out8);
      free(out32);
      free(work);
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"out of memory allocating output image");
      return -1;
   }

   out8->color_count = (uint32_t)palette_colors;
   for(int i = 0;i<palette_colors;i++)
      out8->palette[i] = cfg.palette[i];

   float palette[256][3];
   memset(palette,0,sizeof(palette));
   for(int i = 0;i<palette_colors;i++)
      run->plugin->from_srgb8(run->state,cfg.palette[i],palette[i]);

   int rc = slk_engine_mode(work,&cfg,run,palette,out8,out32);
   free(work);
   if(rc!=0)
   {
      free(out8);
      free(out32);
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"extension dither engine failed");
      return -1;
   }

   out->img8 = out8;
   out->img32 = out32;
   return 0;
}
