/*
 * Static plugin registry for color-distance extensions.
 * IDs are intentionally resolved without touching the core enum.
 */

#include "plugin_api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const SlkColorMetricPlugin slk_plugin_oklch;
extern const SlkColorMetricPlugin slk_plugin_cmc;
extern const SlkColorMetricPlugin slk_plugin_cielch;
extern const SlkColorMetricPlugin slk_plugin_cam16ucs;

static const SlkColorMetricPlugin *const slk_plugins[] = {
   &slk_plugin_oklch,
   &slk_plugin_cmc,
   &slk_plugin_cielch,
   &slk_plugin_cam16ucs,
};

const SlkColorMetricPlugin *slk_color_plugin_lookup(const char *id)
{
   if(id==NULL||id[0]=='\0')
      return NULL;

   for(size_t i = 0;i<sizeof(slk_plugins)/sizeof(slk_plugins[0]);i++)
   {
      if(strcmp(id,slk_plugins[i]->id)==0)
         return slk_plugins[i];
   }
   return NULL;
}

int slk_color_plugin_instantiate(const char *spec, SlkColorMetricRun *run, char *err, size_t errsz)
{
   if(run!=NULL)
   {
      run->plugin = NULL;
      run->state = NULL;
   }
   if(spec==NULL||run==NULL)
      return -1;

   if(err!=NULL&&errsz>0)
      err[0] = '\0';

   const char *colon = strchr(spec,':');
   size_t id_len = colon!=NULL?(size_t)(colon-spec):strlen(spec);
   char id[64];
   if(id_len==0||id_len>=sizeof(id))
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"invalid color metric specification");
      return -1;
   }
   memcpy(id,spec,id_len);
   id[id_len] = '\0';

   const SlkColorMetricPlugin *plugin = slk_color_plugin_lookup(id);
   if(plugin==NULL)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"unknown color metric '%s'",id);
      return -1;
   }
   if(plugin->abi_version!=SLK_COLOR_PLUGIN_ABI)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"color metric '%s' has incompatible ABI",id);
      return -1;
   }
   size_t state_size = plugin->state_size>0?plugin->state_size:1;
   void *state = calloc(1,state_size);
   if(state==NULL)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"out of memory loading color metric '%s'",id);
      return -1;
   }

   const char *args = colon!=NULL?colon+1:"";
   if(plugin->init!=NULL&&plugin->init(state,args,err,errsz)!=0)
   {
      free(state);
      return -1;
   }
   if(plugin->from_srgb8==NULL||plugin->distance==NULL)
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"color metric '%s' is missing required callbacks",id);
      if(plugin->destroy!=NULL)
         plugin->destroy(state);
      free(state);
      return -1;
   }

   run->plugin = plugin;
   run->state = state;
   return 0;
}

void slk_color_plugin_destroy(SlkColorMetricRun *run)
{
   if(run==NULL)
      return;

   if(run->plugin!=NULL&&run->plugin->destroy!=NULL&&run->state!=NULL)
      run->plugin->destroy(run->state);
   free(run->state);
   run->state = NULL;
   run->plugin = NULL;
}
