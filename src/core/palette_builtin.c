#include "palette_builtin.h"

#include <string.h>

#define SLK_RGB(r,g,b) (0xff000000u|(uint32_t)(r)|((uint32_t)(g)<<8)|((uint32_t)(b)<<16))

/*
 * Pixel-art palettes below are small, self-authored selections or documented
 * classic hardware colour sets.
 */

typedef struct
{
   const char *name;
   const char *category;
   int count;
   uint32_t colors[256];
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
    },
    //Palettes ingested from the Flat block GPL files shipped with the project.
    {
       "Flarpet", "pixel-art", 16,
       {
          SLK_RGB(20,21,21), SLK_RGB(65,65,65), SLK_RGB(132,132,132), SLK_RGB(220,221,220), SLK_RGB(132,44,44), SLK_RGB(88,65,44),
          SLK_RGB(186,109,44), SLK_RGB(197,197,44), SLK_RGB(88,109,44), SLK_RGB(109,176,21), SLK_RGB(65,109,132), SLK_RGB(88,132,186),
          SLK_RGB(44,65,153), SLK_RGB(109,54,153), SLK_RGB(153,65,186), SLK_RGB(208,109,142)
       }
    },
    {
       "Flat Fullblock", "pixel-art", 61,
       {
          SLK_RGB(21,21,21), SLK_RGB(31,18,13), SLK_RGB(65,65,65), SLK_RGB(86,86,86), SLK_RGB(96,96,96), SLK_RGB(132,132,132),
          SLK_RGB(144,144,144), SLK_RGB(171,171,171), SLK_RGB(220,220,220), SLK_RGB(75,79,79), SLK_RGB(141,144,158), SLK_RGB(96,1,0),
          SLK_RGB(220,0,0), SLK_RGB(49,35,30), SLK_RGB(122,51,39), SLK_RGB(132,44,44), SLK_RGB(116,92,84), SLK_RGB(65,43,30),
          SLK_RGB(88,65,44), SLK_RGB(130,94,66), SLK_RGB(111,74,42), SLK_RGB(180,152,138), SLK_RGB(186,150,126), SLK_RGB(137,70,31),
          SLK_RGB(186,109,44), SLK_RGB(123,102,62), SLK_RGB(220,217,211), SLK_RGB(160,114,31), SLK_RGB(213,201,140), SLK_RGB(215,205,66),
          SLK_RGB(65,70,36), SLK_RGB(197,197,44), SLK_RGB(88,100,45), SLK_RGB(88,109,44), SLK_RGB(109,153,48), SLK_RGB(109,176,21),
          SLK_RGB(0,106,0), SLK_RGB(0,187,50), SLK_RGB(109,144,129), SLK_RGB(17,155,114), SLK_RGB(50,122,120), SLK_RGB(79,188,183),
          SLK_RGB(18,108,115), SLK_RGB(65,109,132), SLK_RGB(88,132,186), SLK_RGB(44,65,153), SLK_RGB(63,110,220), SLK_RGB(96,93,119),
          SLK_RGB(55,55,220), SLK_RGB(138,138,220), SLK_RGB(65,53,79), SLK_RGB(109,54,153), SLK_RGB(153,65,186), SLK_RGB(74,37,53),
          SLK_RGB(105,62,75), SLK_RGB(128,75,93), SLK_RGB(127,54,83), SLK_RGB(208,109,142), SLK_RGB(138,66,67), SLK_RGB(79,21,25),
          SLK_RGB(163,41,42)
       }
    },
    {
       "Staircased Fullblock", "pixel-art", 180,
       {
          SLK_RGB(17,17,17), SLK_RGB(26,15,11), SLK_RGB(21,21,21), SLK_RGB(31,18,13), SLK_RGB(25,25,25), SLK_RGB(255,252,245),
          SLK_RGB(255,255,255), SLK_RGB(53,53,53), SLK_RGB(65,65,65), SLK_RGB(70,70,70), SLK_RGB(76,76,76), SLK_RGB(79,79,79),
          SLK_RGB(86,86,86), SLK_RGB(96,96,96), SLK_RGB(100,100,100), SLK_RGB(108,108,108), SLK_RGB(112,112,112), SLK_RGB(117,117,117),
          SLK_RGB(132,132,132), SLK_RGB(140,140,140), SLK_RGB(144,144,144), SLK_RGB(153,153,153), SLK_RGB(167,167,167), SLK_RGB(171,171,171),
          SLK_RGB(180,180,180), SLK_RGB(199,199,199), SLK_RGB(220,220,220), SLK_RGB(180,177,172), SLK_RGB(61,64,64), SLK_RGB(75,79,79),
          SLK_RGB(87,92,92), SLK_RGB(115,118,129), SLK_RGB(141,144,158), SLK_RGB(108,36,36), SLK_RGB(79,1,0), SLK_RGB(96,1,0),
          SLK_RGB(112,2,0), SLK_RGB(180,0,0), SLK_RGB(220,0,0), SLK_RGB(255,0,0), SLK_RGB(40,28,24), SLK_RGB(49,35,30),
          SLK_RGB(57,41,35), SLK_RGB(95,75,69), SLK_RGB(37,22,16), SLK_RGB(100,42,32), SLK_RGB(122,51,39), SLK_RGB(132,44,44),
          SLK_RGB(142,60,46), SLK_RGB(153,51,51), SLK_RGB(53,35,24), SLK_RGB(116,92,84), SLK_RGB(72,53,36), SLK_RGB(65,43,30),
          SLK_RGB(76,50,35), SLK_RGB(135,107,98), SLK_RGB(88,65,44), SLK_RGB(102,76,51), SLK_RGB(106,76,54), SLK_RGB(147,124,113),
          SLK_RGB(152,123,103), SLK_RGB(91,60,34), SLK_RGB(130,94,66), SLK_RGB(111,74,42), SLK_RGB(151,109,77), SLK_RGB(129,86,49),
          SLK_RGB(180,152,138), SLK_RGB(112,57,25), SLK_RGB(186,150,126), SLK_RGB(137,70,31), SLK_RGB(152,89,36), SLK_RGB(159,82,36),
          SLK_RGB(209,177,161), SLK_RGB(186,109,44), SLK_RGB(216,175,147), SLK_RGB(216,127,51), SLK_RGB(100,84,50), SLK_RGB(123,102,62),
          SLK_RGB(143,119,72), SLK_RGB(220,217,211), SLK_RGB(131,93,25), SLK_RGB(160,114,31), SLK_RGB(186,133,36), SLK_RGB(174,164,115),
          SLK_RGB(176,168,54), SLK_RGB(213,201,140), SLK_RGB(215,205,66), SLK_RGB(247,233,163), SLK_RGB(53,57,29), SLK_RGB(65,70,36),
          SLK_RGB(76,82,42), SLK_RGB(161,161,36), SLK_RGB(197,197,44), SLK_RGB(229,229,51), SLK_RGB(250,238,77), SLK_RGB(72,82,37),
          SLK_RGB(88,100,45), SLK_RGB(72,89,36), SLK_RGB(103,117,53), SLK_RGB(88,109,44), SLK_RGB(102,127,51), SLK_RGB(89,125,39),
          SLK_RGB(109,153,48), SLK_RGB(127,178,56), SLK_RGB(89,144,17), SLK_RGB(109,176,21), SLK_RGB(127,204,25), SLK_RGB(0,87,0),
          SLK_RGB(0,106,0), SLK_RGB(0,124,0), SLK_RGB(0,153,40), SLK_RGB(0,187,50), SLK_RGB(0,217,58), SLK_RGB(89,117,105),
          SLK_RGB(109,144,129), SLK_RGB(127,167,150), SLK_RGB(14,127,93), SLK_RGB(17,155,114), SLK_RGB(21,180,133), SLK_RGB(40,100,98),
          SLK_RGB(50,122,120), SLK_RGB(58,142,140), SLK_RGB(64,154,150), SLK_RGB(79,188,183), SLK_RGB(92,219,213), SLK_RGB(15,88,94),
          SLK_RGB(18,108,115), SLK_RGB(22,126,134), SLK_RGB(53,89,108), SLK_RGB(65,109,132), SLK_RGB(76,127,153), SLK_RGB(72,108,152),
          SLK_RGB(88,132,186), SLK_RGB(102,153,216), SLK_RGB(164,168,184), SLK_RGB(36,53,125), SLK_RGB(44,65,153), SLK_RGB(51,76,178),
          SLK_RGB(52,90,180), SLK_RGB(63,110,220), SLK_RGB(74,128,255), SLK_RGB(79,76,97), SLK_RGB(96,93,119), SLK_RGB(112,108,138),
          SLK_RGB(112,112,180), SLK_RGB(138,138,220), SLK_RGB(160,160,255), SLK_RGB(53,43,64), SLK_RGB(65,53,79), SLK_RGB(76,62,92),
          SLK_RGB(89,44,125), SLK_RGB(109,54,153), SLK_RGB(127,63,178), SLK_RGB(125,53,152), SLK_RGB(153,65,186), SLK_RGB(178,76,216),
          SLK_RGB(60,31,43), SLK_RGB(86,51,62), SLK_RGB(74,37,53), SLK_RGB(86,44,62), SLK_RGB(105,62,75), SLK_RGB(105,61,76),
          SLK_RGB(122,73,88), SLK_RGB(128,75,93), SLK_RGB(104,44,68), SLK_RGB(149,87,108), SLK_RGB(127,54,83), SLK_RGB(148,63,96),
          SLK_RGB(170,89,116), SLK_RGB(208,109,142), SLK_RGB(242,127,165), SLK_RGB(112,54,55), SLK_RGB(64,17,20), SLK_RGB(138,66,67),
          SLK_RGB(79,21,25), SLK_RGB(92,25,29), SLK_RGB(160,77,78), SLK_RGB(133,33,34), SLK_RGB(163,41,42), SLK_RGB(188,48,49)
       }
    }
};
int slk_palette_builtin_count(void)
{
   return (int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0]));
}

int slk_palette_builtin_default(void)
{
   for(int i = 0;i<(int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0]));i++)
      if(strcmp(slk_small_palettes[i].name,"Flat Fullblock")==0)
         return i;
   return 0;
}

const char *slk_palette_builtin_name(int index)
{
   if(index<0||index>=(int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0])))
      return NULL;
   return slk_small_palettes[index].name;
}

const char *slk_palette_builtin_category(int index)
{
   if(index<0||index>=(int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0])))
      return NULL;
   return slk_small_palettes[index].category;
}

int slk_palette_builtin_fill(int index, uint32_t *colors, int capacity)
{
   if(colors==NULL||capacity<=0)
      return 0;
   if(index<0||index>=(int)(sizeof(slk_small_palettes)/sizeof(slk_small_palettes[0])))
      return 0;

   const SlkSmallPalette *p = &slk_small_palettes[index];
   int count = p->count;
   if(count>capacity)
      count = capacity;
   memcpy(colors,p->colors,(size_t)count*sizeof(uint32_t));
   return count;
}
