/*
 * C-ABI plugin interface for color-distance extensions.
 * New metric implementation files provide one SlkColorMetricPlugin each.
 */

#ifndef SLK_COLOR_PLUGIN_API_H
#define SLK_COLOR_PLUGIN_API_H

#include <stddef.h>
#include <stdint.h>

#define SLK_COLOR_PLUGIN_ABI 1u

typedef struct
{
   uint32_t abi_version;
   const char *id;

   size_t state_size;
   int  (*init)(void *state, const char *args, char *err, size_t errsz);
   void (*destroy)(void *state);

   //Convert a color32 (r | g<<8 | b<<16 | a<<24) to metric coordinates.
   void (*from_srgb8)(const void *state, uint32_t color32, float out[3]);

   //Distance between two metric coordinates. Must be non-negative and zero
   //for equal colors. CMC l:c is intentionally directional (the first
   //argument is the reference color).
   double (*distance)(const void *state, const float a[3], const float b[3]);
}SlkColorMetricPlugin;

typedef struct
{
   const SlkColorMetricPlugin *plugin;
   void *state;
}SlkColorMetricRun;

const SlkColorMetricPlugin *slk_color_plugin_lookup(const char *id);
int slk_color_plugin_instantiate(const char *spec, SlkColorMetricRun *run, char *err, size_t errsz);
void slk_color_plugin_destroy(SlkColorMetricRun *run);

#endif
