/*
 * Link-time shim. Build with -Wl,--wrap=image64_dither.
 * When SLK_COLOR_METRIC is unset, every call goes straight to the original
 * image64_dither implementation.
 */

#include "extension_engine.h"
#include "plugin_api.h"
#include "img2pixel.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern SLK_img8and32 __real_image64_dither(Image64 *img, const SLK_dither_config *config);

static pthread_mutex_t slk_shim_lock = PTHREAD_MUTEX_INITIALIZER;
static char slk_shim_spec[256] = {0};
static SlkColorMetricRun slk_shim_run = {0};
static int slk_shim_loaded = 0;

static void slk_shim_reset(void)
{
   if(slk_shim_run.plugin!=NULL)
      slk_color_plugin_destroy(&slk_shim_run);
   memset(&slk_shim_run,0,sizeof(slk_shim_run));
   slk_shim_spec[0] = '\0';
   slk_shim_loaded = 0;
}

static void slk_shim_configure(const char *spec)
{
   if(slk_shim_loaded&&strcmp(spec,slk_shim_spec)==0)
      return;

   if(slk_shim_run.plugin!=NULL)
      slk_color_plugin_destroy(&slk_shim_run);
   memset(&slk_shim_run,0,sizeof(slk_shim_run));
   snprintf(slk_shim_spec,sizeof(slk_shim_spec),"%s",spec);
   slk_shim_loaded = 1;

   char err[256];
   if(slk_color_plugin_instantiate(spec,&slk_shim_run,err,sizeof(err))!=0)
   {
      fprintf(stderr,"slk_color_metrics: %s (falling back to the stock metric)\n",err);
      slk_shim_run.plugin = NULL;
      slk_shim_run.state = NULL;
   }
   else
   {
      fprintf(stderr,"slk_color_metrics: active color metric '%s'\n",slk_shim_run.plugin->id);
   }
}

SLK_img8and32 __wrap_image64_dither(Image64 *img, const SLK_dither_config *config)
{
   pthread_mutex_lock(&slk_shim_lock);

   const char *spec = getenv("SLK_COLOR_METRIC");
   if(spec==NULL||spec[0]=='\0')
   {
      //Release any previously cached plugin when the extension is turned off.
      slk_shim_reset();
      SLK_img8and32 result = __real_image64_dither(img,config);
      pthread_mutex_unlock(&slk_shim_lock);
      return result;
   }

   if(strlen(spec)>=sizeof(slk_shim_spec))
   {
      fprintf(stderr,"slk_color_metrics: color metric specification too long (falling back to stock)\n");
      SLK_img8and32 result = __real_image64_dither(img,config);
      pthread_mutex_unlock(&slk_shim_lock);
      return result;
   }

   slk_shim_configure(spec);

   if(slk_shim_run.plugin!=NULL)
   {
      SLK_img8and32 result;
      char err[256];
      if(slk_extension_dither(img,config,&slk_shim_run,&result,err,sizeof(err))==0)
      {
         pthread_mutex_unlock(&slk_shim_lock);
         return result;
      }

      fprintf(stderr,"slk_color_metrics: %s (falling back to the stock metric)\n",err);
   }

   SLK_img8and32 result = __real_image64_dither(img,config);
   pthread_mutex_unlock(&slk_shim_lock);
   return result;
}
