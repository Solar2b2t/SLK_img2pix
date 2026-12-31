/*
 * CAM16-UCS stage-4 plugin scaffold.
 *
 * CAM16-UCS requires the CAM16 viewing model (viewing conditions, CAT16
 * adaptation, opponent-color correlates, and the UCS compression step).
 * It is intentionally disabled until the simpler metrics have passed their
 * reference-vector validation, matching the staged plan.
 */

#include "plugin_api.h"
#include <stddef.h>
#include <stdio.h>

static int cam16_init(void *state, const char *args, char *err, size_t errsz)
{
   (void)state;
   (void)args;
   if(err!=NULL&&errsz>0)
      snprintf(err,errsz,"cam16ucs is staged for phase 4 and is not enabled yet");
   return -1;
}

const SlkColorMetricPlugin slk_plugin_cam16ucs = {
   .abi_version = SLK_COLOR_PLUGIN_ABI,
   .id = "cam16ucs",
   .state_size = 1,
   .init = cam16_init,
   .destroy = NULL,
   .from_srgb8 = NULL,
   .distance = NULL,
};
