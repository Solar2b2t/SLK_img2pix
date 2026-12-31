/*
 * Clean Oklab implementation based on Björn Ottosson's reference code:
 * https://bottosson.github.io/posts/oklab/
 */

#include "oklab.h"

#include <math.h>

static float slk_srgb_to_linear(float c)
{
   if(c<=0.04045f)
      return c/12.92f;
   return powf((c+0.055f)/1.055f,2.4f);
}

static float slk_linear_to_srgb(float c)
{
   if(c<=0.0031308f)
      return 12.92f*c;
   return 1.055f*powf(c,1.0f/2.4f)-0.055f;
}

static float slk_clamp01(float v)
{
   if(v<0.0f)
      return 0.0f;
   if(v>1.0f)
      return 1.0f;
   return v;
}

SlkOklab slk_oklab_from_srgb8(uint32_t color32)
{
   float r = slk_srgb_to_linear((float)(color32&0xffu)/255.0f);
   float g = slk_srgb_to_linear((float)((color32>>8)&0xffu)/255.0f);
   float b = slk_srgb_to_linear((float)((color32>>16)&0xffu)/255.0f);

   //Linear sRGB -> LMS (Ottosson's published matrix)
   float l = 0.4122214708f*r+0.5363325363f*g+0.0514459929f*b;
   float m = 0.2119034982f*r+0.6806995451f*g+0.1073969566f*b;
   float s = 0.0883024619f*r+0.2817188376f*g+0.6299787005f*b;

   //Nonlinear cone response
   l = cbrtf(l);
   m = cbrtf(m);
   s = cbrtf(s);

   //LMS' -> Oklab
   SlkOklab out;
   out.L = 0.2104542553f*l+0.7936177850f*m-0.0040720468f*s;
   out.a = 1.9779984951f*l-2.4285922050f*m+0.4505937099f*s;
   out.b = 0.0259040371f*l+0.7827717662f*m-0.8086757660f*s;
   return out;
}

uint32_t slk_srgb8_from_oklab(SlkOklab lab, uint32_t alpha)
{
   //Oklab -> LMS'
   float l = lab.L+0.3963377774f*lab.a+0.2158037573f*lab.b;
   float m = lab.L-0.1055613458f*lab.a-0.0638541728f*lab.b;
   float s = lab.L-0.0894841775f*lab.a-1.2914855480f*lab.b;

   //LMS' -> LMS
   l = l*l*l;
   m = m*m*m;
   s = s*s*s;

   //LMS -> linear sRGB
   float r = 4.0767416621f*l-3.3077115913f*m+0.2309699292f*s;
   float g = -1.2684380046f*l+2.6097574011f*m-0.3413193965f*s;
   float b = -0.0041960863f*l-0.7034186147f*m+1.7076147010f*s;

   //Linear sRGB -> sRGB, clamp after encoding to preserve in-gamut values.
   r = slk_clamp01(slk_linear_to_srgb(r));
   g = slk_clamp01(slk_linear_to_srgb(g));
   b = slk_clamp01(slk_linear_to_srgb(b));

   uint32_t r8 = (uint32_t)lroundf(r*255.0f);
   uint32_t g8 = (uint32_t)lroundf(g*255.0f);
   uint32_t b8 = (uint32_t)lroundf(b*255.0f);
   if(r8>255u) r8 = 255u;
   if(g8>255u) g8 = 255u;
   if(b8>255u) b8 = 255u;
   if(alpha>255u) alpha = 255u;

   return r8|(g8<<8)|(b8<<16)|(alpha<<24);
}
