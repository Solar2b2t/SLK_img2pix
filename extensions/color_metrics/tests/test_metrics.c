#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plugin_api.h"
#include "extension_engine.h"
#include "img2pixel.h"
#include "shared/color.h"

static void test_oklch(void)
{
   SlkColorMetricRun run;
   char err[256];
   assert(slk_color_plugin_instantiate("oklch",&run,err,sizeof(err))==0);
   assert(strcmp(run.plugin->id,"oklch")==0);

   float red[3];
   run.plugin->from_srgb8(run.state,color32(255,0,0,255),red);
   //Oklab red ~= (0.627955, 0.224863, 0.125846)
   assert(fabsf(red[0]-0.627955f)<0.01f);
   assert(fabsf(red[1]-0.2577f)<0.01f);
   assert(fabsf(red[2]-0.5103f)<0.01f);

   float white[3];
   float black[3];
   float blue[3];
   run.plugin->from_srgb8(run.state,color32(255,255,255,255),white);
   run.plugin->from_srgb8(run.state,color32(0,0,0,255),black);
   run.plugin->from_srgb8(run.state,color32(0,0,255,255),blue);
   assert(fabs(run.plugin->distance(run.state,white,black)-1.0)<0.01);
   assert(run.plugin->distance(run.state,white,black)==run.plugin->distance(run.state,black,white));
   assert(run.plugin->distance(run.state,red,blue)>0.0);
   //Achromatic distance and hue seam must remain finite and stable.
   float zero_c1[3] = {0.5f,0.0f,0.0f};
   float zero_c2[3] = {0.5f,0.0f,3.0f};
   assert(run.plugin->distance(run.state,zero_c1,zero_c2)<1e-6);
   float large_h[3] = {0.5f,0.1f,100.0f};
   float small_h[3] = {0.5f,0.1f,100.0f+2.0f*3.14159265358979323846f};
   assert(run.plugin->distance(run.state,large_h,small_h)<1e-4);
   assert(run.plugin->distance(run.state,red,red)<1e-9);

   slk_color_plugin_destroy(&run);
}

static void test_cielch(void)
{
   SlkColorMetricRun run;
   char err[256];
   assert(slk_color_plugin_instantiate("cielch",&run,err,sizeof(err))==0);
   float red[3];
   run.plugin->from_srgb8(run.state,color32(255,0,0,255),red);
   //CIE L*a*b* red D65 ~= (53.24, 80.09, 67.20) => C* ~= 104.55, h ~= 0.699 rad
   assert(fabsf(red[0]-53.24f)<0.3f);
   assert(fabsf(red[1]-104.55f)<0.5f);
   assert(fabsf(red[2]-0.699f)<0.01f);

   float white[3];
   run.plugin->from_srgb8(run.state,color32(255,255,255,255),white);
   assert(fabsf(white[0]-100.0f)<0.05f);
   assert(white[1]<0.05f&&white[2]<0.05f);

   float a[3] = {50.0f,30.0f,1.0f};
   float b[3] = {50.0f,30.0f,1.0f};
   assert(run.plugin->distance(run.state,a,b)<1e-6);
   slk_color_plugin_destroy(&run);
}

static void test_cmc(void)
{
   SlkColorMetricRun run;
   char err[256];
   assert(slk_color_plugin_instantiate("cmc:2:1",&run,err,sizeof(err))==0);

   float red[3];
   float blue[3];
   run.plugin->from_srgb8(run.state,color32(255,0,0,255),red);
   run.plugin->from_srgb8(run.state,color32(0,0,255,255),blue);
   double d1 = run.plugin->distance(run.state,red,blue);
   double d2 = run.plugin->distance(run.state,blue,red);
   assert(d1>0.0);
   assert(d2>0.0);
   assert(fabs(d1-d2)>1e-6);
   assert(run.plugin->distance(run.state,red,red)<1e-9);
   slk_color_plugin_destroy(&run);

   //Default cmc must be identical to explicit cmc:2:1.
   SlkColorMetricRun def_run;
   assert(slk_color_plugin_instantiate("cmc",&def_run,err,sizeof(err))==0);
   float red2[3],blue2[3];
   def_run.plugin->from_srgb8(def_run.state,color32(255,0,0,255),red2);
   def_run.plugin->from_srgb8(def_run.state,color32(0,0,255,255),blue2);
   assert(fabs(def_run.plugin->distance(def_run.state,red2,blue2)-d1)<1e-9);
   slk_color_plugin_destroy(&def_run);

   //Invalid parameter strings must fail closed.
   assert(slk_color_plugin_instantiate("cmc:0:1",&run,err,sizeof(err))!=0);
   assert(slk_color_plugin_instantiate("cmc:2",&run,err,sizeof(err))!=0);
   assert(slk_color_plugin_instantiate("cmc:2:1:extra",&run,err,sizeof(err))!=0);
}

static void test_cam16_staged(void)
{
   SlkColorMetricRun run;
   char err[256] = {0};
   assert(slk_color_plugin_instantiate("cam16ucs",&run,err,sizeof(err))!=0);
   assert(strstr(err,"phase 4")!=NULL);
}

static void test_engine(void)
{
   SlkColorMetricRun run;
   char err[256];
   assert(slk_color_plugin_instantiate("oklch",&run,err,sizeof(err))==0);

   Image64 *img = image64_new(8,8);
   for(int y = 0;y<8;y++)
      for(int x = 0;x<8;x++)
         img->data[y*8+x] = color32_to_64(((x+y)&1)?color32(255,0,0,255):color32(0,0,255,255));

   SLK_dither_config cfg;
   memset(&cfg,0,sizeof(cfg));
   cfg.color_dist = SLK_OKLAB;
   cfg.dither_mode = SLK_DITHER_NONE;
   cfg.alpha_threshold = 128;
   cfg.dither_amount = 0.2f;
   cfg.diffusion_strength = 1.0f;
   cfg.palette_colors = 2;
   cfg.palette[0] = color32(0,0,0,255);
   cfg.palette[1] = color32(255,255,255,255);

   //One fully transparent pixel must map to index 0 and colour 0.
   img->data[0] = color32_to_64(color32(255,0,0,0));

   SLK_img8and32 out;
   assert(slk_extension_dither(img,&cfg,&run,&out,err,sizeof(err))==0);
   assert(out.img8!=NULL&&out.img32!=NULL);
   assert(out.img8->color_count==2);
   assert(out.img8->palette[0]==cfg.palette[0]&&out.img8->palette[1]==cfg.palette[1]);
   assert(out.img8->data[0]==0&&out.img32->data[0]==0);
   for(int i = 0;i<64;i++)
   {
      assert(out.img8->data[i]<2);
      if(i==0)
         assert(out.img32->data[i]==0);
      else
         assert(out.img32->data[i]==cfg.palette[out.img8->data[i]]);
   }
   free(out.img8);
   free(out.img32);

   cfg.dither_mode = SLK_DITHER_FLOYD;
   assert(slk_extension_dither(img,&cfg,&run,&out,err,sizeof(err))==0);
   assert(out.img8!=NULL&&out.img32!=NULL);
   for(int i = 0;i<64;i++)
   {
      if(i==0)
         assert(out.img32->data[i]==0);
      else
         assert(out.img32->data[i]==cfg.palette[out.img8->data[i]]);
   }
   free(out.img8);
   free(out.img32);

   //Unsupported modes must fail explicitly so the shim can fall back safely.
   cfg.dither_mode = SLK_DITHER_MEDIAN_CUT;
   assert(slk_extension_dither(img,&cfg,&run,&out,err,sizeof(err))!=0);
   cfg.dither_mode = SLK_DITHER_FLOYD;
   cfg.flat_protection = 0.2f;
   assert(slk_extension_dither(img,&cfg,&run,&out,err,sizeof(err))!=0);

   free(img);
   slk_color_plugin_destroy(&run);
}

int main(void)
{
   test_oklch();
   test_cielch();
   test_cmc();
   test_cam16_staged();
   test_engine();
   puts("color metric extension tests passed");
   return 0;
}
