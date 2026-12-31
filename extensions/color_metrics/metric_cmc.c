/*
 * CMC l:c color-difference metric.
 * Parameters: "cmc:l:c" (defaults to 2:1).
 * Uses CIE L*a*b* D65 internally and the standard CMC(l:c) formula
 * (Clarke, McDonald & Rigg, JSDC 1984).
 */

#include "plugin_api.h"
#include "shared_lab.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
   double l;
   double c;
}CmcState;

static int cmc_init(void *state, const char *args, char *err, size_t errsz)
{
   CmcState *cmc = (CmcState *)state;
   cmc->l = 2.0;
   cmc->c = 1.0;

   if(args==NULL||args[0]=='\0')
      return 0;

   double l = 0.0;
   double c = 0.0;
   int consumed = 0;
   if(sscanf(args,"%lf:%lf%n",&l,&c,&consumed)!=2||
      l<1e-6||c<1e-6||l>1e6||c>1e6||!isfinite(l)||!isfinite(c))
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"cmc expects positive l:c, e.g. cmc:2:1");
      return -1;
   }

   //Reject trailing garbage after the two numbers.
   const char *tail = args+consumed;
   while(*tail==' '||*tail=='\t')
      tail++;
   if(*tail!='\0')
   {
      if(err!=NULL&&errsz>0)
         snprintf(err,errsz,"cmc expects positive l:c, e.g. cmc:2:1");
      return -1;
   }

   cmc->l = l;
   cmc->c = c;
   return 0;
}

static void cmc_from_srgb8(const void *state, uint32_t color32, float out[3])
{
   (void)state;
   SlkLabD65 lab = slk_lab_from_srgb8(color32);
   out[0] = lab.L;
   out[1] = lab.a;
   out[2] = lab.b;
}

static double cmc_distance(const void *state, const float a[3], const float b[3])
{
   const CmcState *cmc = (const CmcState *)state;
   const double pi = 3.14159265358979323846;
   const double deg2rad = pi/180.0;
   double L1 = a[0], a1 = a[1], b1 = a[2];
   double L2 = b[0], a2 = b[1], b2 = b[2];
   if(!isfinite(L1)||!isfinite(a1)||!isfinite(b1)||
      !isfinite(L2)||!isfinite(a2)||!isfinite(b2))
      return INFINITY;

   double C1 = sqrt(a1*a1+b1*b1);
   double C2 = sqrt(a2*a2+b2*b2);
   double C1p4 = C1*C1*C1*C1;
   double dL = L1-L2;
   double dC = C1-C2;

   //Use the hue-angle form of dH; it avoids catastrophic cancellation in
   //da^2 + db^2 - dC^2 for close colors at high chroma.
   double h1_rad = atan2(b1,a1);
   double h2_rad = atan2(b2,a2);
   double dh_rad = remainder(h1_rad-h2_rad,2.0*pi);
   double dH = 2.0*sqrt(C1*C2)*fabs(sin(dh_rad*0.5));

   double SL = L1<16.0?0.511:(0.040975*L1)/(1.0+0.01765*L1);
   double SC = (0.0638*C1)/(1.0+0.0131*C1)+0.638;
   double F = sqrt(C1p4/(C1p4+1900.0));
   double h1 = h1_rad/deg2rad;
   if(h1<0.0)
      h1 += 360.0;
   double T = (h1>=164.0&&h1<=345.0)?
      0.56+fabs(0.2*cos((h1+168.0)*deg2rad)):
      0.36+fabs(0.4*cos((h1+35.0)*deg2rad));
   double SH = SC*(F*T+1.0-F);

   if(SL<=1e-12||SC<=1e-12||SH<=1e-12||!isfinite(SL)||!isfinite(SC)||!isfinite(SH))
      return (dL==0.0&&dC==0.0&&dH==0.0)?0.0:INFINITY;

   double termL = dL/(cmc->l*SL);
   double termC = dC/(cmc->c*SC);
   double termH = dH/SH;
   return sqrt(termL*termL+termC*termC+termH*termH);
}

const SlkColorMetricPlugin slk_plugin_cmc = {
   .abi_version = SLK_COLOR_PLUGIN_ABI,
   .id = "cmc",
   .state_size = sizeof(CmcState),
   .init = cmc_init,
   .destroy = NULL,
   .from_srgb8 = cmc_from_srgb8,
   .distance = cmc_distance,
};
