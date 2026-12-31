/*
 * Clean Oklab implementation based on Björn Ottosson's reference code:
 * https://bottosson.github.io/posts/oklab/
 *
 * Converts between sRGB (8-bit) and Oklab using the standard IEC 61966-2-1
 * sRGB transfer function and the published linear-sRGB <-> LMS <-> Oklab
 * matrices.
 */

#ifndef SLK_OKLAB_H
#define SLK_OKLAB_H

#include <stdint.h>

typedef struct
{
   float L;
   float a;
   float b;
}SlkOklab;

//Convert an 8-bit sRGB colour (color32 layout: r | g<<8 | b<<16 | a<<24)
//to Oklab. Alpha is ignored for the conversion.
SlkOklab slk_oklab_from_srgb8(uint32_t color32);

//Convert Oklab to an 8-bit sRGB colour with the supplied alpha.
//Out-of-gamut values are clamped to [0, 255] per sRGB channel.
uint32_t slk_srgb8_from_oklab(SlkOklab lab, uint32_t alpha);

#endif
