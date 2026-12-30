#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "HLH/HLH_base.h"
#include "HLH_gui.h"
#include "slk_canvas.h"

int main(void)
{
   SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
   SDL_SetHint(SDL_HINT_RENDER_DRIVER,"software");
   HLH_gui_init();

   HLH_gui_window *win = HLH_gui_window_create("canvas test",320,240,NULL);
   assert(win!=NULL);

   HLH_gui_group *root = HLH_gui_group_create(&win->e,
                          (HLH_gui_flags){.fill_x = true,.fill_y = true,
                                          .layout = HLH_GUI_LAYOUT_HORIZONTAL});
   SlkCanvas *canvas = slk_canvas_create(&root->e,
                          (HLH_gui_flags){.fill_x = true,.fill_y = true});
   assert(canvas!=NULL);
   HLH_gui_element_layout(&win->e,win->e.bounds);

   uint32_t image[64*64];
   uint8_t indexed[64*64];
   uint32_t palette[2] = {0xff202020u,0xff30a0e0u};
   for(int y = 0;y<64;y++)
   {
      for(int x = 0;x<64;x++)
      {
         int index = (x/8+y/8)&1;
         indexed[y*64+x] = (uint8_t)index;
         image[y*64+x] = palette[index];
      }
   }

   slk_canvas_set_saved_view(canvas,NULL);
   slk_canvas_set_source(canvas,image,64,64,"test.png");
   slk_canvas_set_output(canvas,image,indexed,palette,2,64,64);
   slk_canvas_set_mapart_mask(canvas,SLK_MAPART_GRID_BLOCK|SLK_MAPART_GRID_SUBCHUNK|
                                     SLK_MAPART_GRID_CHUNK|SLK_MAPART_GRID_MAP|
                                     SLK_MAPART_HIGHLIGHT|SLK_MAPART_COORDS|
                                     SLK_MAPART_COLOR_PICKER|SLK_MAPART_REFERENCE_ALPHA);
   slk_canvas_set_reference_alpha(canvas,0.5f);
   slk_canvas_set_compare(canvas,true);

   SDL_SetRenderTarget(win->sdl_renderer,win->sdl_target);
   SDL_SetRenderDrawColor(win->sdl_renderer,0,0,0,255);
   SDL_RenderClear(win->sdl_renderer);
   HLH_gui_element_msg((HLH_gui_element *)canvas,HLH_GUI_MSG_DRAW,0,NULL);

   HLH_gui_element *canvas_e = (HLH_gui_element *)canvas;
   HLH_gui_mouse m = {0};
   m.pos[0] = (float)((canvas_e->bounds.min[0]+canvas_e->bounds.max[0])/2+win->translation[0]);
   m.pos[1] = (float)((canvas_e->bounds.min[1]+canvas_e->bounds.max[1])/2+win->translation[1]);
   m.wheel = 1.0f;
   m.handled = false;
   int64_t ret = HLH_gui_element_msg((HLH_gui_element *)canvas,HLH_GUI_MSG_MOUSE,0,&m);
   assert(ret==0);
   assert(m.handled);

   m.wheel = 0.0f;
   m.button = HLH_GUI_MOUSE_MIDDLE;
   m.rel[0] = 5.0f;
   m.rel[1] = -3.0f;
   ret = HLH_gui_element_msg((HLH_gui_element *)canvas,HLH_GUI_MSG_MOUSE,0,&m);
   assert(ret==1);

   HLH_gui_element_msg((HLH_gui_element *)canvas,HLH_GUI_MSG_DRAW,0,NULL);
   SDL_SetRenderTarget(win->sdl_renderer,NULL);

   SlkViewportRecord record;
   assert(slk_canvas_get_view(canvas,&record));
   assert(record.valid);

   HLH_gui_element_destroy(&win->e);
   puts("canvas smoke test passed");
   return 0;
}
