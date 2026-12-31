#ifndef SLK_PALETTE_BUILTIN_H
#define SLK_PALETTE_BUILTIN_H

#include <stdint.h>

int slk_palette_builtin_count(void);
//Index of the palette that should be selected on a fresh start.
int slk_palette_builtin_default(void);
const char *slk_palette_builtin_name(int index);
const char *slk_palette_builtin_category(int index);
int slk_palette_builtin_fill(int index, uint32_t *colors, int capacity);

#endif
