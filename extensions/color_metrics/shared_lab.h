#ifndef SLK_SHARED_LAB_H
#define SLK_SHARED_LAB_H

#include <stdint.h>

typedef struct
{
   float L;
   float a;
   float b;
}SlkLabD65;

SlkLabD65 slk_lab_from_srgb8(uint32_t color32);

#endif
