/*
 * CIE L*a*b* (D65) conversion shared by the CMC l:c and CIE LCh plugins.
 * Standard sRGB transfer function, sRGB->XYZ D65 matrix, and the CIE
 * piecewise Lab nonlinearity (CIE 15:2004).
 */

#include "shared_lab.h"
#include <math.h>

static float srgb_to_linear(float c)
{
   if(c<=0.04045f)
      return c/12.92f;
   return powf((c+0.055f)/1.055f,2.4f);
}

static float lab_f(float t)
{
   const float delta = 6.0f/29.0f;
   if(t>delta*delta*delta)
      return cbrtf(t);
   return t/(3.0f*delta*delta)+4.0f/29.0f;
}

SlkLabD65 slk_lab_from_srgb8(uint32_t color32)
{
   float r = srgb_to_linear((float)(color32&0xffu)/255.0f);
   float g = srgb_to_linear((float)((color32>>8)&0xffu)/255.0f);
   float b = srgb_to_linear((float)((color32>>16)&0xffu)/255.0f);

   //sRGB linear -> XYZ D65 (IEC 61966-2-1)
   float X = 0.4124564f*r+0.3575761f*g+0.1804375f*b;
   float Y = 0.2126729f*r+0.7151522f*g+0.0721750f*b;
   float Z = 0.0193339f*r+0.1191920f*g+0.9503041f*b;

   //D65 reference white
   const float Xn = 0.95047f;
   const float Yn = 1.00000f;
   const float Zn = 1.08883f;

   float fx = lab_f(X/Xn);
   float fy = lab_f(Y/Yn);
   float fz = lab_f(Z/Zn);

   SlkLabD65 lab;
   lab.L = 116.0f*fy-16.0f;
   lab.a = 500.0f*(fx-fy);
   lab.b = 200.0f*(fy-fz);
   return lab;
}
