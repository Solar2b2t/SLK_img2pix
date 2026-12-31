/*
 * Oklch metric plugin.
 * Coordinates are (L, C, h_radians) derived from the project's clean Oklab
 * implementation.
 */

#include "plugin_api.h"
#include "oklab.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct
{
   int unused;
}OklchState;

static int oklch_init(void *state, const char *args, char *err, size_t errsz)
{
   (void)state;
   if(args!=NULL&&args[0]!='\0')
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"oklch takes no parameters");
      return -1;
   }
   return 0;
}

static void oklch_from_srgb8(const void *state, uint32_t color32, float out[3])
{
   (void)state;
   SlkOklab lab = slk_oklab_from_srgb8(color32);
   out[0] = lab.L;
   out[1] = sqrtf(lab.a*lab.a+lab.b*lab.b);
   out[2] = atan2f(lab.b,lab.a);
}

static double oklch_distance(const void *state, const float a[3], const float b[3])
{
   (void)state;
   double C1 = a[1]>0.0f?(double)a[1]:0.0;
   double C2 = b[1]>0.0f?(double)b[1]:0.0;
   double dL = (double)a[0]-(double)b[0];
   double dC = C1-C2;
   double dh = (double)a[2]-(double)b[2];
   if(!isfinite(dh)||!isfinite(C1)||!isfinite(C2)||!isfinite(dL))
      return INFINITY;
   dh = remainder(dh,6.28318530717958647692);
   double dH = 2.0*sqrt(C1*C2)*sin(dh*0.5);
   return sqrt(dL*dL+dC*dC+dH*dH);
}

const SlkColorMetricPlugin slk_plugin_oklch = {
   .abi_version = SLK_COLOR_PLUGIN_ABI,
   .id = "oklch",
   .state_size = sizeof(OklchState),
   .init = oklch_init,
   .destroy = NULL,
   .from_srgb8 = oklch_from_srgb8,
   .distance = oklch_distance,
};
