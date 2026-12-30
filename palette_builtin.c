#include "palette_builtin.h"

#include <string.h>

#define SLK_RGB(r,g,b) (0xff000000u|(uint32_t)(r)|((uint32_t)(g)<<8)|((uint32_t)(b)<<16))

/*
 * Pixel-art palettes below are small, self-authored selections or documented
 * classic hardware colour sets. The map palette uses the 61 opaque Minecraft
 * map base colours and the game's 180/220/255 shade steps; only numeric colour
 * data is reproduced here, with no code or art assets from other converters.
 */

typedef struct
{
   const char *name;
   const char *category;
   int count;
   uint32_t colors[32];
}SlkSmallPalette;

static const SlkSmallPalette slk_small_palettes[] = {
   {
      "SLK 16", "pixel-art", 16,
      {
         SLK_RGB(16,16,24), SLK_RGB(42,47,74), SLK_RGB(76,91,140), SLK_RGB(123,164,217),
         SLK_RGB(184,217,242), SLK_RGB(255,255,255), SLK_RGB(59,43,47), SLK_RGB(122,75,58),
         SLK_RGB(181,107,69), SLK_RGB(217,154,91), SLK_RGB(240,201,135), SLK_RGB(30,59,47),
         SLK_RGB(63,107,74), SLK_RGB(124,163,90), SLK_RGB(200,217,122), SLK_RGB(194,59,75)
      }
   },
   {
      "SLK 32", "pixel-art", 32,
      {
         SLK_RGB(10,10,18), SLK_RGB(28,30,48), SLK_RGB(49,55,82), SLK_RGB(76,88,122),
         SLK_RGB(112,136,174), SLK_RGB(164,192,216), SLK_RGB(218,232,242), SLK_RGB(255,255,255),
         SLK_RGB(46,26,32), SLK_RGB(84,45,45), SLK_RGB(127,65,54), SLK_RGB(171,93,67),
         SLK_RGB(209,131,88), SLK_RGB(239,175,121), SLK_RGB(255,214,163), SLK_RGB(255,237,204),
         SLK_RGB(72,28,49), SLK_RGB(120,35,59), SLK_RGB(167,50,66), SLK_RGB(209,76,82),
         SLK_RGB(228,112,103), SLK_RGB(239,151,137), SLK_RGB(187,52,119), SLK_RGB(228,91,151),
         SLK_RGB(115,45,94), SLK_RGB(73,39,102), SLK_RGB(62,52,133), SLK_RGB(72,88,165),
         SLK_RGB(83,130,188), SLK_RGB(74,174,194), SLK_RGB(77,194,163), SLK_RGB(139,220,176)
      }
   },
   {
      "Game Boy 4", "pixel-art", 4,
      {
         SLK_RGB(15,56,15), SLK_RGB(48,98,48), SLK_RGB(139,172,15), SLK_RGB(155,188,15)
      }
   },
   {
      "CGA 16", "pixel-art", 16,
      {
         SLK_RGB(0,0,0), SLK_RGB(0,0,170), SLK_RGB(0,170,0), SLK_RGB(0,170,170),
         SLK_RGB(170,0,0), SLK_RGB(170,0,170), SLK_RGB(170,85,0), SLK_RGB(170,170,170),
         SLK_RGB(85,85,85), SLK_RGB(85,85,255), SLK_RGB(85,255,85), SLK_RGB(85,255,255),
         SLK_RGB(255,85,85), SLK_RGB(255,85,255), SLK_RGB(255,255,85), SLK_RGB(255,255,255)
      }
   }
};

static const unsigned char slk_mapart_base[][3] = {
   {109,153, 48},
   {213,201,140},
   {171,171,171},
   {220,  0,  0},
   {138,138,220},
   {144,144,144},
   {  0,106,  0},
   {141,144,158},
   {130, 94, 66},
   { 96, 96, 96},
   { 55, 55,220},
   {123,102, 62},
   {220,217,211},
   {220,220,220},
   {186,109, 44},
   {153, 65,186},
   { 88,132,186},
   {197,197, 44},
   {109,176, 21},
   {208,109,142},
   { 65, 65, 65},
   {132,132,132},
   { 65,109,132},
   {109, 54,153},
   { 44, 65,153},
   { 88, 65, 44},
   { 88,109, 44},
   {132, 44, 44},
   { 21, 21, 21},
   {215,205, 66},
   { 79,188,183},
   { 63,110,220},
   {  0,187, 50},
   {111, 74, 42},
   { 96,  1,  0},
   {180,152,138},
   {137, 70, 31},
   {128, 75, 93},
   { 96, 93,119},
   {160,114, 31},
   { 88,100, 45},
   {138, 66, 67},
   { 49, 35, 30},
   {116, 92, 84},
   { 75, 79, 79},
   {105, 62, 75},
   { 65, 53, 79},
   { 65, 43, 30},
   { 65, 70, 36},
   {122, 51, 39},
   { 31, 18, 13},
   {163, 41, 42},
   {127, 54, 83},
   { 79, 21, 25},
   { 18,108,115},
   { 50,122,120},
   { 74, 37, 53},
   { 17,155,114},
   { 86, 86, 86},
   {186,150,126},
   {109,144,129},
};

int slk_palette_builtin_count(void)
{
   return (int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0]))+1;
}

const char *slk_palette_builtin_name(int index)
{
   if(index==(int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0])))
      return "Minecraft Map 183";
   if(index<0||index>=(int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0])))
      return NULL;
   return slk_small_palettes[index].name;
}

const char *slk_palette_builtin_category(int index)
{
   if(index==(int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0])))
      return "map-art";
   if(index<0||index>=(int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0])))
      return NULL;
   return slk_small_palettes[index].category;
}

int slk_palette_builtin_fill(int index, uint32_t *colors, int capacity)
{
   int map_index = (int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0]));
   if(colors==NULL||capacity<=0)
      return 0;

   if(index==map_index)
   {
      int base_count = (int)(sizeof(slk_mapart_base)/sizeof(slk_mapart_base[0]));
      if(capacity<base_count*3)
         return 0;
      int out = 0;
      for(int i = 0;i<base_count;i++)
      {
         int r = slk_mapart_base[i][0];
         int g = slk_mapart_base[i][1];
         int b = slk_mapart_base[i][2];
         int dr = (r*180+110)/220;
         int dg = (g*180+110)/220;
         int db = (b*180+110)/220;
         int lr = (r*255+110)/220;
         int lg = (g*255+110)/220;
         int lb = (b*255+110)/220;
         if(dr>255) dr = 255;
         if(dg>255) dg = 255;
         if(db>255) db = 255;
         if(lr>255) lr = 255;
         if(lg>255) lg = 255;
         if(lb>255) lb = 255;
         colors[out++] = SLK_RGB(dr,dg,db);
         colors[out++] = SLK_RGB(r,g,b);
         colors[out++] = SLK_RGB(lr,lg,lb);
      }
      return out;
   }

   if(index<0||index>map_index)
      return 0;
   const SlkSmallPalette *p = &slk_small_palettes[index];
   int count = p->count;
   if(count>capacity)
      count = capacity;
   memcpy(colors,p->colors,(size_t)count*sizeof(uint32_t));
   return count;
}
