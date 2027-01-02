/*
SLK_img2pixel - a tool for converting images to pixelart

Written in 2023,2024,2026 by Lukas Holzbeierlein (Captain4LK) email: captain4lk [at] tutanota [dot] com

To the extent possible under law, the author(s) have dedicated all copyright and related and neighboring rights to this software to the public domain worldwide. This software is distributed without any warranty.

You should have received a copy of the CC0 Public Domain Dedication along with this software. If not, see <http://creativecommons.org/publicdomain/zero/1.0/>. 
*/

//External includes
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <limits.h>

#include "external/cute_files.h"
#include "external/stb_image.h"

#include "HLH/HLH_base.h"
#include "HLH/HLH_path.h"
#include "HLH/HLH_json.h"
#include "HLH_gui.h"
#include "HLH.h"
//#include "HLH_path.h"
//-------------------------------------

//Lua
#include "external/lua/lua.h"
#include "external/lua/lauxlib.h"
#include "external/lua/lualib.h"
//-------------------------------------

//Internal includes
#include "shared/color.h"
#include "shared/image.h"
#include "shared/gif.h"
#include "shared/gif_read.h"
#include "img2pixel.h"
#include "util.h"
#include "gui.h"
#include "slk_canvas.h"
#include "cleanup.h"
#include "palette_builtin.h"
#include "slk_limits.h"
#include "app_paths.h"
//-------------------------------------

//#defines
#define SLIDER(root_group,type,type_enum) \
   group = HLH_gui_group_create(root_group,(HLH_gui_flags){.fill_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL}); \
   slider = HLH_gui_slider_create(&group->e,(HLH_gui_flags){.fill_x = true},0); \
   HLH_gui_slider_set(slider,-1,1,0,0); \
   slider->e.msg_usr = slider_msg; \
   slider->e.usr = SLIDER_##type_enum; \
   gui.slider_##type = slider; \
   b = HLH_gui_button_create(&group->e,(HLH_gui_flags){},"\x11",NULL); \
   b->e.msg_usr = button_sub_msg; \
   b->e.usr = BUTTON_##type_enum; \
   b = HLH_gui_button_create(&group->e,(HLH_gui_flags){},"\x10",NULL); \
   b->e.msg_usr = button_add_msg; \
   b->e.usr = BUTTON_##type_enum; \
   gui.entry_##type = HLH_gui_entry_create(&group->e,(HLH_gui_flags){},5); \
   gui.entry_##type->e.msg_usr = entry_msg; \
   gui.entry_##type->e.usr = ENTRY_##type_enum;
//-------------------------------------

//Typedefs
typedef enum
{
   SLIDER_BLUR,
   SLIDER_X_OFF,
   SLIDER_Y_OFF,
   SLIDER_WIDTH,
   SLIDER_HEIGHT,
   SLIDER_SCALE_X,
   SLIDER_SCALE_Y,
   SLIDER_ALPHA_THRESHOLD,
   SLIDER_DITHER_AMOUNT,
   SLIDER_DIFFUSION_STRENGTH,
   SLIDER_FLAT_PROTECTION,
   SLIDER_EDGE_PROTECTION,
   SLIDER_TARGET_COLORS,
   SLIDER_SHARP,
   SLIDER_BRIGHTNESS,
   SLIDER_CONTRAST,
   SLIDER_SATURATION,
   SLIDER_HUE,
   SLIDER_GAMMA,
   SLIDER_COLOR_COUNT,
   SLIDER_COLOR_RED,
   SLIDER_COLOR_GREEN,
   SLIDER_COLOR_BLUE,
   SLIDER_TINT_RED,
   SLIDER_TINT_GREEN,
   SLIDER_TINT_BLUE,
   SLIDER_MAPART_ALPHA,
   SLIDER_CLEANUP_MIN,
   SLIDER_CLEANUP_STRENGTH,
   SLIDER_MAP_COLS,
   SLIDER_MAP_ROWS,
}Slider_id;

typedef enum
{
   BUTTON_BLUR,
   BUTTON_X_OFF,
   BUTTON_Y_OFF,
   BUTTON_WIDTH,
   BUTTON_HEIGHT,
   BUTTON_SCALE_X,
   BUTTON_SCALE_Y,
   BUTTON_SHARP,
   BUTTON_ALPHA_THRESHOLD,
   BUTTON_DITHER_AMOUNT,
   BUTTON_DIFFUSION_STRENGTH,
   BUTTON_FLAT_PROTECTION,
   BUTTON_EDGE_PROTECTION,
   BUTTON_TARGET_COLORS,
   BUTTON_COLOR_COUNT,
   BUTTON_COLOR_RED,
   BUTTON_COLOR_GREEN,
   BUTTON_COLOR_BLUE,
   BUTTON_TINT_RED,
   BUTTON_TINT_GREEN,
   BUTTON_TINT_BLUE,
   BUTTON_BRIGHTNESS,
   BUTTON_CONTRAST,
   BUTTON_SATURATION,
   BUTTON_HUE,
   BUTTON_GAMMA,
   BUTTON_CLEANUP_MIN,
   BUTTON_CLEANUP_STRENGTH,
   BUTTON_MAP_COLS,
   BUTTON_MAP_ROWS,
}Button_id;

typedef enum
{
   ENTRY_BLUR,
   ENTRY_X_OFF,
   ENTRY_Y_OFF,
   ENTRY_WIDTH,
   ENTRY_HEIGHT,
   ENTRY_SCALE_X,
   ENTRY_SCALE_Y,
   ENTRY_SHARP,
   ENTRY_ALPHA_THRESHOLD,
   ENTRY_DITHER_AMOUNT,
   ENTRY_DIFFUSION_STRENGTH,
   ENTRY_FLAT_PROTECTION,
   ENTRY_EDGE_PROTECTION,
   ENTRY_TARGET_COLORS,
   ENTRY_COLOR_COUNT,
   ENTRY_COLOR_RED,
   ENTRY_COLOR_GREEN,
   ENTRY_COLOR_BLUE,
   ENTRY_COLOR_HEX,
   ENTRY_TINT_RED,
   ENTRY_TINT_GREEN,
   ENTRY_TINT_BLUE,
   ENTRY_BRIGHTNESS,
   ENTRY_CONTRAST,
   ENTRY_SATURATION,
   ENTRY_HUE,
   ENTRY_GAMMA,
   ENTRY_THEME_BG,
   ENTRY_THEME_BORDER,
   ENTRY_THEME_BEVEL_DARK,
   ENTRY_THEME_BEVEL_LIGHT,
   ENTRY_THEME_TEXT,
   ENTRY_CLEANUP_MIN,
   ENTRY_CLEANUP_STRENGTH,
   ENTRY_MAP_COLS,
   ENTRY_MAP_ROWS,
   ENTRY_MAPART_ALPHA,
}Entry_id;

typedef enum
{
   CHECKBUTTON_KMEANS,
   CHECKBUTTON_KMEANSPP,
   CHECKBUTTON_MAPART_BLOCK,
   CHECKBUTTON_MAPART_SUBCHUNK,
   CHECKBUTTON_MAPART_CHUNK,
   CHECKBUTTON_MAPART_MAP,
   CHECKBUTTON_MAPART_HIGHLIGHT,
   CHECKBUTTON_MAPART_COORDS,
   CHECKBUTTON_MAPART_COLOR,
   CHECKBUTTON_MAPART_REFERENCE,
   CHECKBUTTON_MAPART_COMPARE,
   CHECKBUTTON_CLEANUP,
   CHECKBUTTON_CLEANUP_PROTECT,
}Checkbutton_id;
//-------------------------------------

//Variables
static GuiSettings gui_settings;

static SlkCanvas *gui_canvas;

static HLH_gui_group *gui_groups_left[6];

#define GUI_MAPART_CHECK_COUNT 6
static HLH_gui_checkbutton *gui_mapart_checks[GUI_MAPART_CHECK_COUNT];
static const uint32_t gui_mapart_check_bits[GUI_MAPART_CHECK_COUNT] = {
   SLK_MAPART_GRID_SUBCHUNK,
   SLK_MAPART_GRID_CHUNK,
   SLK_MAPART_GRID_MAP,
   SLK_MAPART_HIGHLIGHT,
   SLK_MAPART_REFERENCE_ALPHA,
   SLK_MAPART_COMPARE,
};
static HLH_gui_label *gui_label_mapart_coords;
static HLH_gui_label *gui_label_mapart_color;
static HLH_gui_label *gui_label_reference_opacity;
static HLH_gui_group *gui_group_reference_opacity;

static Image32 *gui_input = NULL;
//static Image32 *gui_output = NULL;
static Image8 *gui_output = NULL;
static Image32 *gui_output32 = NULL;

//If the current gui_input came from a (possibly animated) GIF, these hold
//every decoded frame (frame 0 is a duplicate of gui_input) and their
//delays, so "Save > Image" can write an animated GIF back out. NULL/1 if
//the current input isn't a GIF, or is a single-frame one.
static Image32 **gui_input_gif_frames = NULL;
static int gui_input_gif_frame_count = 1;
static int *gui_input_gif_delays_cs = NULL;

static HLH_gui_group *gui_bar_sample;
static HLH_gui_group *gui_bar_type;
static HLH_gui_group *gui_groups_sample[2];
static HLH_gui_group *gui_bar_dither;
static HLH_gui_group *gui_bar_distance;
static HLH_gui_group *gui_group_median;
static HLH_gui_group *gui_groups_dither[3];

static struct
{
   HLH_gui_slider *slider_blur;
   HLH_gui_slider *slider_x_off;
   HLH_gui_slider *slider_y_off;
   HLH_gui_slider *slider_width;
   HLH_gui_slider *slider_height;
   HLH_gui_slider *slider_scale_x;
   HLH_gui_slider *slider_scale_y;
   HLH_gui_slider *slider_sharp;
   HLH_gui_slider *slider_brightness;
   HLH_gui_slider *slider_contrast;
   HLH_gui_slider *slider_saturation;
   HLH_gui_slider *slider_hue;
   HLH_gui_slider *slider_gamma;
   HLH_gui_slider *slider_alpha_threshold;
   HLH_gui_slider *slider_dither_amount;
   HLH_gui_slider *slider_diffusion_strength;
   HLH_gui_slider *slider_flat_protection;
   HLH_gui_slider *slider_edge_protection;
   HLH_gui_slider *slider_target_colors;
   HLH_gui_slider *slider_color_count;
   HLH_gui_slider *slider_color_red;
   HLH_gui_slider *slider_color_green;
   HLH_gui_slider *slider_color_blue;
   HLH_gui_slider *slider_tint_red;
   HLH_gui_slider *slider_tint_green;
   HLH_gui_slider *slider_tint_blue;
   HLH_gui_slider *slider_mapart_alpha;
   HLH_gui_slider *slider_cleanup_min;
   HLH_gui_slider *slider_cleanup_strength;
   HLH_gui_slider *slider_map_cols;
   HLH_gui_slider *slider_map_rows;

   HLH_gui_entry *entry_blur;
   HLH_gui_entry *entry_x_off;
   HLH_gui_entry *entry_y_off;
   HLH_gui_entry *entry_width;
   HLH_gui_entry *entry_height;
   HLH_gui_entry *entry_scale_x;
   HLH_gui_entry *entry_scale_y;
   HLH_gui_entry *entry_sharp;
   HLH_gui_entry *entry_alpha_threshold;
   HLH_gui_entry *entry_dither_amount;
   HLH_gui_entry *entry_diffusion_strength;
   HLH_gui_entry *entry_flat_protection;
   HLH_gui_entry *entry_edge_protection;
   HLH_gui_entry *entry_target_colors;
   HLH_gui_entry *entry_color_count;
   HLH_gui_entry *entry_color_red;
   HLH_gui_entry *entry_color_green;
   HLH_gui_entry *entry_color_blue;
   HLH_gui_entry *entry_color_hex;
   HLH_gui_entry *entry_tint_red;
   HLH_gui_entry *entry_tint_green;
   HLH_gui_entry *entry_tint_blue;
   HLH_gui_entry *entry_brightness;
   HLH_gui_entry *entry_contrast;
   HLH_gui_entry *entry_saturation;
   HLH_gui_entry *entry_hue;
   HLH_gui_entry *entry_gamma;
   HLH_gui_entry *entry_cleanup_min;
   HLH_gui_entry *entry_cleanup_strength;
   HLH_gui_entry *entry_map_cols;
   HLH_gui_entry *entry_map_rows;
   HLH_gui_entry *entry_mapart_alpha;

   HLH_gui_entry *entry_theme_bg;
   HLH_gui_entry *entry_theme_border;
   HLH_gui_entry *entry_theme_bevel_dark;
   HLH_gui_entry *entry_theme_bevel_light;
   HLH_gui_entry *entry_theme_text;

   HLH_gui_group *group_palette;

   HLH_gui_radiobutton *sample_sample_mode[6];
   HLH_gui_radiobutton *sample_scale_mode[2];
   HLH_gui_radiobutton *dither_dither_mode[18];
   HLH_gui_radiobutton *dither_color_dist[11];
   HLH_gui_radiobutton *palette_builtin[8];
   HLH_gui_radiobutton *palette_colors[256];

   HLH_gui_checkbutton *dither_median;
   HLH_gui_checkbutton *cleanup_check;
   HLH_gui_checkbutton *cleanup_protect_check;
   HLH_gui_checkbutton *palette_kmeanspp;

   bool dialog_open;
   HLH_string watch_path;
   bool watch;
   SDL_Time watch_modtime;

   // batch window
   HLH_gui_label *label_batch_input;
   HLH_gui_label *label_batch_output;
}gui;

static HLH_gui_window *window_root;

//batch
static int batch_type;
static HLH_gui_label *batch_progress;

//script window
#define SCRIPT_OUTPUT_LINES 12
static char script_selected_path[1024] = {0};
static char settings_file_path[4096] = "settings.json";
static HLH_gui_label *script_path_label = NULL;
static HLH_gui_label *script_output_lines[SCRIPT_OUTPUT_LINES];

//img2pixel
static int block_process = 0;
static int color_selected = 0;
static float blur_amount = 0;
static int sample_mode = 0;

static int map_grid_cols = 1;
static int map_grid_rows = 1;
static int cleanup_enabled = 0;
static int cleanup_min_region = 4;
static float cleanup_strength = 0.35f;
static int cleanup_protect_details = 1;
static float x_offset = 0.f;
static float y_offset = 0.f;
static int scale_relative = 0;
static int size_relative_x = 1;
static int size_relative_y = 1;
static int size_absolute_x = 64;
static int size_absolute_y = 64;
static float sharp_amount = 0.f;
static float brightness = 0.f;
static float contrast = 1.f;
static float saturation = 1.f;
static float hue = 0.f;
static float gamma = 1.f;
static int kmeanspp = 0;
static SLK_dither_config dither_config = {.alpha_threshold = 128, .color_dist = SLK_OKLAB, .diffusion_strength = 1.0f, .flat_protection = 0.0f, .edge_protection = 0.0f};
static uint8_t tint_red = 255;
static uint8_t tint_green = 255;
static uint8_t tint_blue = 255;

//cached
static Image64 *cache_sample;
static Image64 *cache_sharp;
static Image64 *cache_tint;

//Theme presets. The first four are the custom themes from the previous
//stable build; Eclipse is the default dark theme (same palette as Dark)
//and the remaining entries are new cohesive custom themes.
#define SLK_THEME_RGB(r,g,b) (0xff000000u|(uint32_t)(r)|((uint32_t)(g)<<8)|((uint32_t)(b)<<16))
typedef struct
{
   const char *name;
   uint32_t bg;
   uint32_t border;
   uint32_t bevel_dark;
   uint32_t bevel_light;
   uint32_t text;
   uint32_t accent;
}SlkThemePreset;

static const SlkThemePreset slk_theme_presets[] = {
   {"Default",       SLK_THEME_RGB(90,90,90),    SLK_THEME_RGB(0,0,0),       SLK_THEME_RGB(50,50,50),    SLK_THEME_RGB(200,200,200), SLK_THEME_RGB(0,0,0),       SLK_THEME_RGB(200,200,200)},
   {"Solar",         SLK_THEME_RGB(216,216,216), SLK_THEME_RGB(0,0,0),       SLK_THEME_RGB(160,160,160), SLK_THEME_RGB(245,245,245), SLK_THEME_RGB(0,0,0),       SLK_THEME_RGB(160,160,160)},
   {"Eclipse",       SLK_THEME_RGB(43,43,43),    SLK_THEME_RGB(0,0,0),       SLK_THEME_RGB(26,26,26),    SLK_THEME_RGB(71,71,71),    SLK_THEME_RGB(224,224,224), SLK_THEME_RGB(71,71,71)},
   {"Blood Moon",    SLK_THEME_RGB(24,12,18),    SLK_THEME_RGB(0,0,0),       SLK_THEME_RGB(14,6,10),     SLK_THEME_RGB(70,24,34),    SLK_THEME_RGB(236,224,228), SLK_THEME_RGB(200,24,48)},
   {"Cherry Blossom",SLK_THEME_RGB(255,235,243), SLK_THEME_RGB(120,62,82),   SLK_THEME_RGB(238,190,207), SLK_THEME_RGB(255,250,252), SLK_THEME_RGB(72,36,50),    SLK_THEME_RGB(233,120,160)},
   {"Midnight",      SLK_THEME_RGB(18,24,40),    SLK_THEME_RGB(0,0,0),       SLK_THEME_RGB(10,14,26),    SLK_THEME_RGB(54,80,130),   SLK_THEME_RGB(220,232,255), SLK_THEME_RGB(90,150,240)},
   {"Forest",        SLK_THEME_RGB(24,36,28),    SLK_THEME_RGB(0,0,0),       SLK_THEME_RGB(14,22,16),    SLK_THEME_RGB(54,92,64),    SLK_THEME_RGB(220,236,224), SLK_THEME_RGB(96,190,120)},
   {"Amber",         SLK_THEME_RGB(38,28,18),    SLK_THEME_RGB(0,0,0),       SLK_THEME_RGB(24,16,8),     SLK_THEME_RGB(86,62,32),    SLK_THEME_RGB(244,228,200), SLK_THEME_RGB(224,150,40)},
};
#define SLK_THEME_PRESET_COUNT ((int)(sizeof(slk_theme_presets)/sizeof(slk_theme_presets[0])))

static int slk_theme_preset_index(const char *name)
{
   for(int i = 0;i<SLK_THEME_PRESET_COUNT;i++)
      if(strcmp(slk_theme_presets[i].name,name)==0)
         return i;
   return 0;
}

static void slk_theme_apply_preset(int index)
{
   if(index<0||index>=SLK_THEME_PRESET_COUNT)
      return;
   const SlkThemePreset *preset = &slk_theme_presets[index];
   HLH_gui_theme_current.bg = preset->bg;
   HLH_gui_theme_current.border = preset->border;
   HLH_gui_theme_current.bevel_dark = preset->bevel_dark;
   HLH_gui_theme_current.bevel_light = preset->bevel_light;
   HLH_gui_theme_current.text = preset->text;
}
//-------------------------------------

//Function prototypes
static int64_t main_window_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t batch_window_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t script_window_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t rb_radiobutton_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t radiobutton_sample_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t radiobutton_scale_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t radiobutton_palette_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t radiobutton_palette_builtin_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t radiobutton_batch_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t slider_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t entry_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t button_add_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t button_sub_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t button_batch_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t mapart_checkbutton_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t mapart_slider_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t mapart_button_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t mapart_origin_entry_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static void mapart_cursor_callback(void *user, const SlkMapartSample *sample, bool inside);
static void mapart_view_callback(void *user, const SlkViewportRecord *record);
static void mapart_refresh_widgets(void);
static void gui_update_reference_alpha_visibility(void);
static void gui_set_source_dir(HLH_string *dir, const char *full_path);
static void gui_refresh_settings_widgets(void);
static void gui_refresh_entries(void);
static void gui_sync_grid_from_size(void);
//Formats an HLH_gui_theme color as a 6-digit hex string (alpha dropped -
//theme colors are always fully opaque). 'out' must have room for 7 bytes.
static void gui_theme_to_hex(uint32_t color, char *out)
{
   snprintf(out,7,"%02x%02x%02x",(unsigned)(color&0xff),(unsigned)((color>>8)&0xff),(unsigned)((color>>16)&0xff));
}

//Parses a "RRGGBB" (optionally "#RRGGBB") hex string into an opaque
//HLH_gui theme color. Returns 1 and writes *out on success, 0 (leaving
//*out untouched) if 's' isn't a valid 6-digit hex string.
static int gui_theme_from_hex(const char *s, uint32_t *out)
{
   if(s==NULL)
      return 0;
   if(s[0]=='#')
      s++;

   int len = 0;
   while(s[len]!='\0')
      len++;
   if(len!=6)
      return 0;

   unsigned r,g,b;
   if(sscanf(s,"%02x%02x%02x",&r,&g,&b)!=3)
      return 0;

   *out = 0xff000000u|r|(g<<8)|(b<<16);
   return 1;
}

//Refreshes every theme entry field's displayed text from
//HLH_gui_theme_current - used after a preset button changes all 5 at once.
static void gui_theme_refresh_entries(void)
{
   char hex[7];

   gui_theme_to_hex(HLH_gui_theme_current.bg,hex);
   HLH_gui_entry_set(gui.entry_theme_bg,hex);
   gui_theme_to_hex(HLH_gui_theme_current.border,hex);
   HLH_gui_entry_set(gui.entry_theme_border,hex);
   gui_theme_to_hex(HLH_gui_theme_current.bevel_dark,hex);
   HLH_gui_entry_set(gui.entry_theme_bevel_dark,hex);
   gui_theme_to_hex(HLH_gui_theme_current.bevel_light,hex);
   HLH_gui_entry_set(gui.entry_theme_bevel_light,hex);
   gui_theme_to_hex(HLH_gui_theme_current.text,hex);
   HLH_gui_entry_set(gui.entry_theme_text,hex);
}

static int64_t button_theme_preset_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(e->usr>=(uint64_t)SLK_THEME_PRESET_COUNT)
      return 0;
   const SlkThemePreset *preset = &slk_theme_presets[e->usr];

   //Draw each preset button with its own primary background and accent,
   //instead of the currently active theme, so the list previews the palette.
   if(msg==HLH_GUI_MSG_DRAW)
   {
      HLH_gui_button *b = (HLH_gui_button *)e;
      int scale = HLH_gui_get_scale();
      HLH_gui_rect bounds = e->bounds;
      uint32_t outline = b->state?preset->accent:preset->border;

      HLH_gui_draw_rectangle_fill(e,bounds,preset->bg);
      HLH_gui_draw_rectangle(e,bounds,outline);
      //Accent stripe along the bottom edge.
      HLH_gui_draw_rectangle_fill(e,HLH_gui_rect_make(bounds.min[0]+scale,bounds.max[1]-3*scale,bounds.max[0]-scale,bounds.max[1]-scale),preset->accent);
      HLH_gui_draw_string(e,bounds,b->text,b->text_len,preset->text,1);
      return 1;
   }

   if(msg==HLH_GUI_MSG_CLICK)
   {
      slk_theme_apply_preset((int)e->usr);
      gui_settings.theme_preset = (int)e->usr;
      gui_theme_refresh_entries();
      HLH_gui_element_layout(&e->window->e,e->window->e.bounds);
      HLH_gui_element_redraw(&e->window->e);
   }

   return 0;
}

static int64_t menu_load_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t menu_save_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t menu_help_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t menu_tools_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t button_script_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t checkbutton_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t radiobutton_dither_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t radiobutton_distance_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t button_palette_gen_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static int64_t filewatch_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp);
static void radiobutton_palette_draw(HLH_gui_radiobutton *r);

static void ui_construct_batch();

static void gui_process(int from);
static void gui_cleanup_output(SLK_img8and32 *out, const Image64 *source);
static void gui_refresh_settings_widgets(void);
static void ui_construct_script(void);
//-------------------------------------

//Function implementations

void gui_construct(void)
{
   HLH_gui_window *win = HLH_gui_window_create("SLK_img2pixel",1000,600,NULL);
   win->e.msg_usr = main_window_msg;
   window_root = win;

   //Menubar
   //-------------------------------------
   const char *menu0[] = 
   {
      "Image",
      "Preset",
      "Palette",
   };
   const char *menu1[] = 
   {
      "Image",
      "Preset",
      "Palette",
   };
   const char *menu2[] = 
   {
      "Batch",
      "Run script...",
   };

   HLH_gui_element *menus[3];
   menus[0] = (HLH_gui_element *)HLH_gui_menu_create(&win->e,(HLH_gui_flags){.style = 1, .overlay = true, .no_parent = true},
                                                     (HLH_gui_flags){.fill_x = true, .style = 1},menu0,3,menu_load_msg);
   menus[1] = (HLH_gui_element *)HLH_gui_menu_create(&win->e,(HLH_gui_flags){.style = 1, .overlay = true, .no_parent = true},
                                                     (HLH_gui_flags){.fill_x = true, .style = 1},menu1,3,menu_save_msg);
   menus[2] = (HLH_gui_element *)HLH_gui_menu_create(&win->e,(HLH_gui_flags){.style = 1, .overlay = true, .no_parent = true},
                                                     (HLH_gui_flags){.fill_x = true, .style = 1},menu2,2,menu_tools_msg);
   HLH_gui_checkbutton *ck = HLH_gui_checkbutton_create(menus[2], (HLH_gui_flags){.fill_x = true, .style = 1}, "File watch", NULL);
   ck->e.msg_usr = filewatch_msg;
   HLH_gui_element_timer(&ck->e, 1e9 / 5);

   const char *menubar[] = 
   {
      "Load",
      "Save",
      "Tools",
   };

   HLH_gui_group *root_group = HLH_gui_group_create(&win->e,(HLH_gui_flags){.fill_x = true,
                                                    .fill_y = true, .layout = HLH_GUI_LAYOUT_VERTICAL});
   HLH_gui_menubar_create(&root_group->e,(HLH_gui_flags){.fill_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL},
                          (HLH_gui_flags){.style = 1}, menubar,menus,3,NULL);
   HLH_gui_separator_create(&root_group->e,(HLH_gui_flags){.fill_x =  true},0);
   //-------------------------------------
   HLH_gui_group *group_content = HLH_gui_group_create(&root_group->e, (HLH_gui_flags){
      .fill_x = true, .fill_y = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL});
   HLH_gui_group *group_left = HLH_gui_group_create(&group_content->e,(HLH_gui_flags){.fill_y = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL});
   HLH_gui_group *group_middle = HLH_gui_group_create(&group_content->e,
                                    (HLH_gui_flags){.fill_x = true, .fill_y = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL});
   HLH_gui_group *group_right = HLH_gui_group_create(&group_content->e,(HLH_gui_flags){.fill_y = true, .layout = HLH_GUI_LAYOUT_VERTICAL});

   //Left bar: settings
   //n subgroups --> marked as ignored by tabs on right
   #if 1

   //Sample
   //-------------------------------------
   {
      HLH_gui_button *b = NULL;
      HLH_gui_slider *slider = NULL;
      HLH_gui_group *group = NULL;

      gui_groups_left[0] = HLH_gui_group_create(&group_left->e,(HLH_gui_flags)
      {.fill_x = true, .fill_y = true, .layout = HLH_GUI_LAYOUT_VERTICAL});

      HLH_gui_group *group_relative = HLH_gui_group_create(&gui_groups_left[0]->e,(HLH_gui_flags)
         {.center_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL});
      gui_groups_sample[0] = HLH_gui_group_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true});
      HLH_gui_label_create(&gui_groups_sample[0]->e,(HLH_gui_flags){.fill_x = true},"Width");
      SLIDER(&gui_groups_sample[0]->e,width,WIDTH)
      HLH_gui_label_create(&gui_groups_sample[0]->e,(HLH_gui_flags){.fill_x = true},"Height");
      SLIDER(&gui_groups_sample[0]->e,height,HEIGHT)

      HLH_gui_label_create(&gui_groups_sample[0]->e,(HLH_gui_flags){.fill_x = true},"Map grid columns");
      SLIDER(&gui_groups_sample[0]->e,map_cols,MAP_COLS)
      HLH_gui_label_create(&gui_groups_sample[0]->e,(HLH_gui_flags){.fill_x = true},"Map grid rows");
      SLIDER(&gui_groups_sample[0]->e,map_rows,MAP_ROWS)

      gui_groups_sample[1] = HLH_gui_group_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true});
      HLH_gui_label_create(&gui_groups_sample[1]->e,(HLH_gui_flags){.fill_x = true},"Scale X");
      SLIDER(&gui_groups_sample[1]->e,scale_x,SCALE_X);
      HLH_gui_label_create(&gui_groups_sample[1]->e,(HLH_gui_flags){.fill_x = true},"Scale Y");
      SLIDER(&gui_groups_sample[1]->e,scale_y,SCALE_Y);

      HLH_gui_radiobutton *r = HLH_gui_radiobutton_create(&group_relative->e,(HLH_gui_flags){},"Absolute",NULL);
      r->e.usr = 0;
      r->e.msg_usr = radiobutton_scale_msg;
      gui.sample_scale_mode[0] = r;
      HLH_gui_radiobutton *r_first = r;
      r = HLH_gui_radiobutton_create(&group_relative->e,(HLH_gui_flags){},"Relative",NULL);
      r->e.usr = 1;
      r->e.msg_usr = radiobutton_scale_msg;
      gui.sample_scale_mode[1] = r;
      HLH_gui_radiobutton_set(r_first,1,1);

      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){},"                                ");
      HLH_gui_separator_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true},0);
      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){},"                                ");

      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true},"Sample mode");

      HLH_gui_group *group_sample = HLH_gui_group_create(&gui_groups_left[0]->e.window->e,
                                    (HLH_gui_flags){.no_parent = true, .overlay = true, .style = 1});
      r = HLH_gui_radiobutton_create(&group_sample->e,(HLH_gui_flags){.fill_x = true, .style = 1},"Nearest ",NULL);
      r->e.usr = 0;
      r->e.msg_usr = radiobutton_sample_msg;
      gui.sample_sample_mode[0] = r;
      HLH_gui_radiobutton *first = r;
      r = HLH_gui_radiobutton_create(&group_sample->e,(HLH_gui_flags){.fill_x = true, .style = 1},"Bilinear",NULL);
      r->e.usr = 1;
      r->e.msg_usr = radiobutton_sample_msg;
      gui.sample_sample_mode[1] = r;
      r = HLH_gui_radiobutton_create(&group_sample->e,(HLH_gui_flags){.fill_x = true, .style = 1},"Bicubic ",NULL);
      r->e.usr = 2;
      r->e.msg_usr = radiobutton_sample_msg;
      gui.sample_sample_mode[2] = r;
      r = HLH_gui_radiobutton_create(&group_sample->e,(HLH_gui_flags){.fill_x = true, .style = 1},"Lanczos ",NULL);
      r->e.usr = 3;
      r->e.msg_usr = radiobutton_sample_msg;
      gui.sample_sample_mode[3] = r;
      r = HLH_gui_radiobutton_create(&group_sample->e,(HLH_gui_flags){.fill_x = true, .style = 1},"Cluster",NULL);
      r->e.usr = 4;
      r->e.msg_usr = radiobutton_sample_msg;
      gui.sample_sample_mode[4] = r;
      r = HLH_gui_radiobutton_create(&group_sample->e,(HLH_gui_flags){.fill_x = true, .style = 1},"Area   ",NULL);
      r->e.usr = 5;
      r->e.msg_usr = radiobutton_sample_msg;
      gui.sample_sample_mode[5] = r;
      HLH_gui_radiobutton_set(first,1,1);
      const char *bar_sample[1] = {"Nearest  \x1f"};
      gui_bar_sample = HLH_gui_menubar_create(&gui_groups_left[0]->e,(HLH_gui_flags){.center_x= true, .layout = HLH_GUI_LAYOUT_HORIZONTAL},
                                              (HLH_gui_flags){},bar_sample,(HLH_gui_element **)&group_sample,1,NULL);

      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true},"Sample x offset");
      SLIDER(&gui_groups_left[0]->e,x_off,X_OFF)
      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true},"Sample y offset");
      SLIDER(&gui_groups_left[0]->e,y_off,Y_OFF)

      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){},"                                ");
      HLH_gui_separator_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true},0);
      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){},"                                ");

      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true},"Blur amount");
      SLIDER(&gui_groups_left[0]->e,blur,BLUR)

      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){},"                                ");
      HLH_gui_separator_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true},0);
      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){},"                                ");

      HLH_gui_label_create(&gui_groups_left[0]->e,(HLH_gui_flags){.fill_x = true},"Sharpen amount");
      SLIDER(&gui_groups_left[0]->e,sharp,SHARP)
   }
   //-------------------------------------

   //Dither
   //-------------------------------------
   {
      HLH_gui_button *b = NULL;
      HLH_gui_slider *slider = NULL;
      HLH_gui_group *group = NULL;
      gui_groups_left[1] = HLH_gui_group_create(&group_left->e,(HLH_gui_flags)
      {.fill_x = true, .fill_y = true, .layout = HLH_GUI_LAYOUT_VERTICAL});

      HLH_gui_label_create(&gui_groups_left[1]->e,(HLH_gui_flags){.fill_x = true},"Alpha threshold");
      SLIDER(&gui_groups_left[1]->e,alpha_threshold,ALPHA_THRESHOLD)

      HLH_gui_label_create(&gui_groups_left[1]->e,(HLH_gui_flags){},"                                ");
      HLH_gui_separator_create(&gui_groups_left[1]->e,(HLH_gui_flags){.fill_x = true},0);
      HLH_gui_label_create(&gui_groups_left[1]->e,(HLH_gui_flags){},"                                ");

      HLH_gui_label_create(&gui_groups_left[1]->e,(HLH_gui_flags){.fill_x = true},"Distance metric");

      HLH_gui_group *group_distance = HLH_gui_group_create(&gui_groups_left[1]->e.window->e,
                                      (HLH_gui_flags){.no_parent = true, .overlay = true, .style = 1});
      HLH_gui_radiobutton *r = HLH_gui_radiobutton_create(&group_distance->e,
                               (HLH_gui_flags){.style = 1, .fill_x = true},"RGB euclidian",NULL);
      r->e.usr = 0;
      r->e.msg_usr = radiobutton_distance_msg;
      HLH_gui_radiobutton *first = r;
      gui.dither_color_dist[0] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"RGB weighted ",NULL);
      r->e.usr = 1;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[1] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"RGB redmean  ",NULL);
      r->e.usr = 2;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[2] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"CIE76        ",NULL);
      r->e.usr = 3;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[3] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"CIE94        ",NULL);
      r->e.usr = 4;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[4] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"CIEDE2000    ",NULL);
      r->e.usr = 5;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[5] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Oklab        ",NULL);
      r->e.usr = 6;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[6] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Oklch        ",NULL);
      r->e.usr = 7;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[7] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"CMC l:c      ",NULL);
      r->e.usr = 8;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[8] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"CIE LCh      ",NULL);
      r->e.usr = 9;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[9] = r;
      r = HLH_gui_radiobutton_create(&group_distance->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"CAM16-UCS    ",NULL);
      r->e.usr = 10;
      r->e.msg_usr = radiobutton_distance_msg;
      gui.dither_color_dist[10] = r;
      HLH_gui_radiobutton_set(first,1,1);
      const char *bar_distance[1] = {"RGB Euclidian \x1f"};
      gui_bar_distance = HLH_gui_menubar_create(&gui_groups_left[1]->e,
                            (HLH_gui_flags){.center_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL},
                            (HLH_gui_flags){},bar_distance,(HLH_gui_element **)&group_distance,1,NULL);

      HLH_gui_label_create(&gui_groups_left[1]->e,(HLH_gui_flags){.fill_x = true},"Dither/Assignment mode");

      HLH_gui_group *group_dither = HLH_gui_group_create(&gui_groups_left[1]->e.window->e,
                                       (HLH_gui_flags){.no_parent = true, .overlay = true, .style = 1});
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"None             ",NULL);
      r->e.usr = 0;
      r->e.msg_usr = radiobutton_dither_msg;
      first = r;
      gui.dither_dither_mode[0] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Bayer 8x8        ",NULL);
      r->e.usr = 1;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[1] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Bayer 4x4        ",NULL);
      r->e.usr = 2;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[2] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Bayer 2x2        ",NULL);
      r->e.usr = 3;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[3] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Cluster 8x8      ",NULL);
      r->e.usr = 4;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[4] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Cluster 4x4      ",NULL);
      r->e.usr = 5;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[5] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Floyd-Steinberg  ",NULL);
      r->e.usr = 6;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[6] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Floyd-Steinberg 2",NULL);
      r->e.usr = 7;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[7] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Median-Cut       ",NULL);
      r->e.usr = 8;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[8] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Bayer 5x5        ",NULL);
      r->e.usr = 9;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[9] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Bayer 3x3        ",NULL);
      r->e.usr = 10;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[10] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Stucki           ",NULL);
      r->e.usr = 11;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[11] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Burkes           ",NULL);
      r->e.usr = 12;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[12] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Sierra           ",NULL);
      r->e.usr = 13;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[13] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Sierra Two-Row   ",NULL);
      r->e.usr = 14;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[14] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Sierra Lite      ",NULL);
      r->e.usr = 15;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[15] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"PicoCAD          ",NULL);
      r->e.usr = 16;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[16] = r;
      r = HLH_gui_radiobutton_create(&group_dither->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},"Atkinson         ",NULL);
      r->e.usr = 17;
      r->e.msg_usr = radiobutton_dither_msg;
      gui.dither_dither_mode[17] = r;
      const char *bar_dither[1] = {"Bayer 4x4         \x1f"};
      gui_bar_dither = HLH_gui_menubar_create(&gui_groups_left[1]->e,
                       (HLH_gui_flags){.center_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL},
                       (HLH_gui_flags){},bar_dither,(HLH_gui_element **)&group_dither,1,NULL);
      
      gui_groups_dither[0] = HLH_gui_group_create(&gui_groups_left[1]->e,(HLH_gui_flags){.fill_x = true});
      gui_groups_dither[1] = HLH_gui_group_create(&gui_groups_left[1]->e,(HLH_gui_flags){.fill_x = true});
      gui_groups_dither[2] = HLH_gui_group_create(&gui_groups_left[1]->e,(HLH_gui_flags){.fill_x = true});

      HLH_gui_label_create(&gui_groups_dither[1]->e,(HLH_gui_flags){.fill_x = true},"Ordered dither strength");
      SLIDER(&gui_groups_dither[1]->e,dither_amount,DITHER_AMOUNT)

      HLH_gui_label_create(&gui_groups_dither[1]->e,(HLH_gui_flags){.fill_x = true},"Diffusion strength");
      SLIDER(&gui_groups_dither[1]->e,diffusion_strength,DIFFUSION_STRENGTH)

      HLH_gui_label_create(&gui_groups_dither[1]->e,(HLH_gui_flags){.fill_x = true},"Flat protection");
      SLIDER(&gui_groups_dither[1]->e,flat_protection,FLAT_PROTECTION)

      HLH_gui_label_create(&gui_groups_dither[1]->e,(HLH_gui_flags){.fill_x = true},"Edge protection");
      SLIDER(&gui_groups_dither[1]->e,edge_protection,EDGE_PROTECTION)

      HLH_gui_checkbutton *cleanup = HLH_gui_checkbutton_create(&gui_groups_dither[1]->e,
                                      (HLH_gui_flags){.fill_x = true},"Pixel cleanup",NULL);
      cleanup->e.usr = CHECKBUTTON_CLEANUP;
      cleanup->e.msg_usr = checkbutton_msg;
      HLH_gui_checkbutton *cleanup_protect = HLH_gui_checkbutton_create(&gui_groups_dither[1]->e,
                                      (HLH_gui_flags){.fill_x = true},"Protect details",NULL);
      cleanup_protect->e.usr = CHECKBUTTON_CLEANUP_PROTECT;
      cleanup_protect->e.msg_usr = checkbutton_msg;
      gui.cleanup_check = cleanup;
      gui.cleanup_protect_check = cleanup_protect;

      HLH_gui_label_create(&gui_groups_dither[1]->e,(HLH_gui_flags){.fill_x = true},"Cleanup min region");
      SLIDER(&gui_groups_dither[1]->e,cleanup_min,CLEANUP_MIN)

      HLH_gui_label_create(&gui_groups_dither[1]->e,(HLH_gui_flags){.fill_x = true},"Cleanup strength");
      SLIDER(&gui_groups_dither[1]->e,cleanup_strength,CLEANUP_STRENGTH)

      HLH_gui_label_create(&gui_groups_dither[2]->e,(HLH_gui_flags){.fill_x = true},"Target colors");
      SLIDER(&gui_groups_dither[2]->e,target_colors,TARGET_COLORS)

      /*
      HLH_gui_element_ignore(&gui_groups_dither[0]->e,1);
      HLH_gui_element_ignore(&gui_groups_dither[1]->e,1);
      HLH_gui_element_ignore(&gui_groups_dither[2]->e,1);
      */

      HLH_gui_radiobutton_set(first,1,1);
   }
   //-------------------------------------

   //Palette
   //-------------------------------------
   {
      HLH_gui_button *b = NULL;
      HLH_gui_slider *slider = NULL;
      HLH_gui_group *group = NULL;
      gui_groups_left[2] = HLH_gui_group_create(&group_left->e,(HLH_gui_flags)
      {.fill_x = true, .fill_y = true, .layout = HLH_GUI_LAYOUT_VERTICAL});

      HLH_gui_label_create(&gui_groups_left[2]->e,(HLH_gui_flags){.fill_x = true},"Built-in palette");
      HLH_gui_group *group_palette_builtin = HLH_gui_group_create(&gui_groups_left[2]->e.window->e,
                                       (HLH_gui_flags){.no_parent = true, .overlay = true, .style = 1});
      int builtin_count = slk_palette_builtin_count();
      if(builtin_count>8)
         builtin_count = 8;
      for(int i = 0;i<builtin_count;i++)
      {
         HLH_gui_radiobutton *r = HLH_gui_radiobutton_create(&group_palette_builtin->e,
                                     (HLH_gui_flags){.style = 1, .fill_x = true},
                                     slk_palette_builtin_name(i),NULL);
         r->e.usr = (uint64_t)i;
         r->e.msg_usr = radiobutton_palette_builtin_msg;
         gui.palette_builtin[i] = r;
      }
      const char *bar_palette_builtin[1] = {"Built-in palette \x1f"};
      HLH_gui_menubar_create(&gui_groups_left[2]->e,(HLH_gui_flags){.layout = HLH_GUI_LAYOUT_HORIZONTAL},
                             (HLH_gui_flags){},bar_palette_builtin,
                             (HLH_gui_element **)&group_palette_builtin,1,NULL);
      int default_palette = slk_palette_builtin_default();
      if(default_palette>=0&&default_palette<builtin_count&&gui.palette_builtin[default_palette]!=NULL)
         HLH_gui_radiobutton_set(gui.palette_builtin[default_palette],0,0);

      //Palette buttons
      HLH_gui_group *group_pal = HLH_gui_group_create(&gui_groups_left[2]->e,
                                 (HLH_gui_flags){.layout = HLH_GUI_LAYOUT_WRAP, .center_x = true
                                 });
      group_pal->e.size_min[0] = 256 * HLH_gui_get_scale();
      gui.group_palette = group_pal;
      for(int i = 0; i < 256; i += 1)
      {
         HLH_gui_radiobutton *r = NULL;
         r = HLH_gui_radiobutton_create(&group_pal->e,(HLH_gui_flags){},"",NULL);
         gui.palette_colors[i] = r;
         r->e.usr_ptr = &dither_config.palette[i];
         r->e.usr = i;
         r->e.msg_usr = radiobutton_palette_msg;
      }
      /*
      int color = 0;
      for(int i = 0;i<16;i++)
      {
         for(int j = 0;j<15;j++)
         {
            r = HLH_gui_radiobutton_create(&group_pal->e,HLH_GUI_LAYOUT_HORIZONTAL|HLH_GUI_NO_CENTER_X|HLH_GUI_NO_CENTER_Y,"",NULL);
            gui.palette_colors[color] = r;
            r->e.usr_ptr = &dither_config.palette[color];
            r->e.usr = color++;
            r->e.msg_usr = radiobutton_palette_msg;
         }
         r = HLH_gui_radiobutton_create(&group_pal->e,HLH_GUI_NO_CENTER_X|HLH_GUI_NO_CENTER_Y,"",NULL);
         gui.palette_colors[color] = r;
         r->e.usr_ptr = &dither_config.palette[color];
         r->e.usr = color++;
         r->e.msg_usr = radiobutton_palette_msg;
      }
      */

      HLH_gui_label_create(&gui_groups_left[2]->e,(HLH_gui_flags){.fill_x = true},"Red");
      SLIDER(&gui_groups_left[2]->e,color_red,COLOR_RED);
      HLH_gui_label_create(&gui_groups_left[2]->e,(HLH_gui_flags){.fill_x = true},"Green");
      SLIDER(&gui_groups_left[2]->e,color_green,COLOR_GREEN);
      HLH_gui_label_create(&gui_groups_left[2]->e,(HLH_gui_flags){.fill_x = true},"Blue");
      SLIDER(&gui_groups_left[2]->e,color_blue,COLOR_BLUE);

      HLH_gui_label_create(&gui_groups_left[2]->e,(HLH_gui_flags){.fill_x = true},"Hex color (RRGGBB)");
      gui.entry_color_hex = HLH_gui_entry_create(&gui_groups_left[2]->e,(HLH_gui_flags){.fill_x = true},8);
      gui.entry_color_hex->e.usr = ENTRY_COLOR_HEX;
      gui.entry_color_hex->e.msg_usr = entry_msg;

      HLH_gui_label_create(&gui_groups_left[2]->e,(HLH_gui_flags){.fill_x = true},"Color count");
      SLIDER(&gui_groups_left[2]->e,color_count,COLOR_COUNT);

      HLH_gui_label_create(&gui_groups_left[2]->e,(HLH_gui_flags){},"                                ");
      HLH_gui_separator_create(&gui_groups_left[2]->e,(HLH_gui_flags){.fill_x = true},0);
      HLH_gui_label_create(&gui_groups_left[2]->e,(HLH_gui_flags){},"                                ");

      b = HLH_gui_button_create(&gui_groups_left[2]->e,(HLH_gui_flags){.center_x = true},"Generate palette",NULL);
      b->e.msg_usr = button_palette_gen_msg;
      HLH_gui_checkbutton *c = HLH_gui_checkbutton_create(&gui_groups_left[2]->e,(HLH_gui_flags){.center_x = true},"k-means++",NULL);
      c->e.usr = CHECKBUTTON_KMEANSPP;
      c->e.msg_usr = checkbutton_msg;
      gui.palette_kmeanspp = c;
   }
   //-------------------------------------

   //Colors
   //-------------------------------------
   {
      HLH_gui_button *b = NULL;
      HLH_gui_slider *slider = NULL;
      HLH_gui_group *group = NULL;
      gui_groups_left[3] = HLH_gui_group_create(&group_left->e,(HLH_gui_flags)
                              {.fill_x = true, .fill_y = true, .layout = HLH_GUI_LAYOUT_VERTICAL});

      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){.fill_x = true},"Brightness");
      SLIDER(&gui_groups_left[3]->e,brightness,BRIGHTNESS)

      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){.fill_x = true},"Contrast");
      SLIDER(&gui_groups_left[3]->e,contrast,CONTRAST)

      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){.fill_x = true},"Saturation");
      SLIDER(&gui_groups_left[3]->e,saturation,SATURATION)

      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){.fill_x = true},"Hue");
      SLIDER(&gui_groups_left[3]->e,hue,HUE)

      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){.fill_x = true},"Gamma");
      SLIDER(&gui_groups_left[3]->e,gamma,GAMMA)

      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){},"                                ");
      HLH_gui_separator_create(&gui_groups_left[3]->e,(HLH_gui_flags){.fill_x = true},0);
      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){},"                                ");

      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){.fill_x = true},"Tint red");
      SLIDER(&gui_groups_left[3]->e,tint_red,TINT_RED)

      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){.fill_x = true},"Tint green");
      SLIDER(&gui_groups_left[3]->e,tint_green,TINT_GREEN)

      HLH_gui_label_create(&gui_groups_left[3]->e,(HLH_gui_flags){.fill_x = true},"Tint blue");
      SLIDER(&gui_groups_left[3]->e,tint_blue,TINT_BLUE)
   }
   //-------------------------------------

   //Theme
   //-------------------------------------
   {
      gui_groups_left[4] = HLH_gui_group_create(&group_left->e,(HLH_gui_flags)
                              {.fill_x = true, .fill_y = true, .layout = HLH_GUI_LAYOUT_VERTICAL});

      HLH_gui_label_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},"Theme presets");
      HLH_gui_group *group_theme_presets = HLH_gui_group_create(&gui_groups_left[4]->e,
                                              (HLH_gui_flags){.fill_x = true, .layout = HLH_GUI_LAYOUT_WRAP, .center_x = true});
      for(int i = 0;i<SLK_THEME_PRESET_COUNT;i++)
      {
         HLH_gui_button *btn = HLH_gui_button_create(&group_theme_presets->e,(HLH_gui_flags){},slk_theme_presets[i].name,NULL);
         btn->e.usr = (uint64_t)i;
         btn->e.msg_usr = button_theme_preset_msg;
      }

      HLH_gui_label_create(&gui_groups_left[4]->e,(HLH_gui_flags){},"                                ");
      HLH_gui_separator_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},0);
      HLH_gui_label_create(&gui_groups_left[4]->e,(HLH_gui_flags){},"                                ");

      HLH_gui_label_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},"Custom colors (hex RRGGBB)");

      HLH_gui_label_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},"Background");
      gui.entry_theme_bg = HLH_gui_entry_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},8);
      gui.entry_theme_bg->e.usr = ENTRY_THEME_BG;
      gui.entry_theme_bg->e.msg_usr = entry_msg;

      HLH_gui_label_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},"Border/shadow");
      gui.entry_theme_border = HLH_gui_entry_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},8);
      gui.entry_theme_border->e.usr = ENTRY_THEME_BORDER;
      gui.entry_theme_border->e.msg_usr = entry_msg;

      HLH_gui_label_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},"Bevel (dark)");
      gui.entry_theme_bevel_dark = HLH_gui_entry_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},8);
      gui.entry_theme_bevel_dark->e.usr = ENTRY_THEME_BEVEL_DARK;
      gui.entry_theme_bevel_dark->e.msg_usr = entry_msg;

      HLH_gui_label_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},"Bevel (light)");
      gui.entry_theme_bevel_light = HLH_gui_entry_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},8);
      gui.entry_theme_bevel_light->e.usr = ENTRY_THEME_BEVEL_LIGHT;
      gui.entry_theme_bevel_light->e.msg_usr = entry_msg;

      HLH_gui_label_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},"Text");
      gui.entry_theme_text = HLH_gui_entry_create(&gui_groups_left[4]->e,(HLH_gui_flags){.fill_x = true},8);
      gui.entry_theme_text->e.usr = ENTRY_THEME_TEXT;
      gui.entry_theme_text->e.msg_usr = entry_msg;

      gui_theme_refresh_entries();
   }
   //-------------------------------------

   //View / Mapart
   //-------------------------------------
   {
      gui_groups_left[5] = HLH_gui_group_create(&group_left->e,(HLH_gui_flags)
                              {.fill_x = true, .fill_y = true, .layout = HLH_GUI_LAYOUT_VERTICAL});

      //View tab is strictly for image-to-pixel preprocessing: the map-art
      //"Block grid" and "Coordinates" debug overlays were removed.
      static const char *check_labels[GUI_MAPART_CHECK_COUNT] = {
         "Sub-chunk grid (8)",
         "Chunk grid (16)",
         "Map grid (128)",
         "Sub-chunk highlight",
         "Reference layer",
         "Compare source/output",
      };
      for(int i = 0;i<GUI_MAPART_CHECK_COUNT;i++)
      {
         HLH_gui_checkbutton *ck = HLH_gui_checkbutton_create(&gui_groups_left[5]->e,
                                                             (HLH_gui_flags){.fill_x = true},check_labels[i],NULL);
         ck->e.usr = (uint64_t)gui_mapart_check_bits[i];
         ck->e.msg_usr = mapart_checkbutton_msg;
         gui_mapart_checks[i] = ck;
      }

      HLH_gui_separator_create(&gui_groups_left[5]->e,(HLH_gui_flags){.fill_x = true},0);
      gui_label_reference_opacity = HLH_gui_label_create(&gui_groups_left[5]->e,(HLH_gui_flags){.fill_x = true},"Reference opacity");
      gui_group_reference_opacity = HLH_gui_group_create(&gui_groups_left[5]->e,
                                    (HLH_gui_flags){.fill_x = true,.layout = HLH_GUI_LAYOUT_HORIZONTAL});
      gui.slider_mapart_alpha = HLH_gui_slider_create(&gui_group_reference_opacity->e,(HLH_gui_flags){.fill_x = true},0);
      HLH_gui_slider_set(gui.slider_mapart_alpha,0,100,1,1);
      gui.slider_mapart_alpha->e.usr = SLIDER_MAPART_ALPHA;
      gui.slider_mapart_alpha->e.msg_usr = mapart_slider_msg;
      gui.entry_mapart_alpha = HLH_gui_entry_create(&gui_group_reference_opacity->e,(HLH_gui_flags){},5);
      gui.entry_mapart_alpha->e.usr = ENTRY_MAPART_ALPHA;
      gui.entry_mapart_alpha->e.msg_usr = entry_msg;
      gui_update_reference_alpha_visibility();

      HLH_gui_button *fit = HLH_gui_button_create(&gui_groups_left[5]->e,(HLH_gui_flags){.fill_x = true},"Fit view",NULL);
      fit->e.msg_usr = mapart_button_msg;

      HLH_gui_label_create(&gui_groups_left[5]->e,(HLH_gui_flags){.fill_x = true},"Grid origin (blocks)");
      HLH_gui_group *group_origin = HLH_gui_group_create(&gui_groups_left[5]->e,
                                      (HLH_gui_flags){.fill_x = true,.layout = HLH_GUI_LAYOUT_HORIZONTAL});
      HLH_gui_entry *entry_origin_x = HLH_gui_entry_create(&group_origin->e,(HLH_gui_flags){.fill_x = true},6);
      entry_origin_x->e.usr = 0;
      entry_origin_x->e.msg_usr = mapart_origin_entry_msg;
      HLH_gui_entry *entry_origin_y = HLH_gui_entry_create(&group_origin->e,(HLH_gui_flags){.fill_x = true},6);
      entry_origin_y->e.usr = 1;
      entry_origin_y->e.msg_usr = mapart_origin_entry_msg;
      char origin_x[32];
      char origin_y[32];
      snprintf(origin_x,sizeof(origin_x),"%d",gui_settings.mapart_grid_origin_x);
      snprintf(origin_y,sizeof(origin_y),"%d",gui_settings.mapart_grid_origin_y);
      HLH_gui_entry_set(entry_origin_x,origin_x);
      HLH_gui_entry_set(entry_origin_y,origin_y);

      HLH_gui_separator_create(&gui_groups_left[5]->e,(HLH_gui_flags){.fill_x = true},0);
      gui_label_mapart_coords = HLH_gui_label_create(&gui_groups_left[5]->e,(HLH_gui_flags){.fill_x = true},"--");
      gui_label_mapart_color = HLH_gui_label_create(&gui_groups_left[5]->e,(HLH_gui_flags){.fill_x = true},"--");
   }
   //-------------------------------------

   gui_groups_left[0]->e.flags.ignore = true;
   gui_groups_left[1]->e.flags.ignore = true;
   gui_groups_left[2]->e.flags.ignore = true;
   gui_groups_left[3]->e.flags.ignore = true;
   gui_groups_left[4]->e.flags.ignore = true;
   gui_groups_left[5]->e.flags.ignore = true;

   //Middle: preview
   gui_canvas = slk_canvas_create(&group_middle->e,(HLH_gui_flags){.fill_x = true, .fill_y = true});
   slk_canvas_set_saved_view(gui_canvas,&gui_settings.viewport);
   slk_canvas_set_mapart_mask(gui_canvas,gui_settings.mapart_mask);
   slk_canvas_set_compare(gui_canvas,(gui_settings.mapart_mask&SLK_MAPART_COMPARE)!=0);
   slk_canvas_set_reference_alpha(gui_canvas,(float)gui_settings.mapart_reference_alpha/100.0f);
   slk_canvas_set_mapart_grid_origin(gui_canvas,gui_settings.mapart_grid_origin_x,gui_settings.mapart_grid_origin_y);
   slk_canvas_set_cursor_callback(gui_canvas,mapart_cursor_callback,NULL);
   slk_canvas_set_view_callback(gui_canvas,mapart_view_callback,NULL);
   mapart_refresh_widgets();

   //Right bar: settings tabs
   HLH_gui_radiobutton *rb = NULL;
   HLH_gui_radiobutton *sample = NULL;
   sample = rb = HLH_gui_radiobutton_create(&group_right->e,(HLH_gui_flags){.fill_x = true, .style = 2},"Sample",NULL);
   rb->e.usr = 0;
   rb->e.msg_usr = rb_radiobutton_msg;
   rb = HLH_gui_radiobutton_create(&group_right->e,(HLH_gui_flags){.fill_x = true, .style = 2},"Dither",NULL);
   rb->e.usr = 1;
   rb->e.msg_usr = rb_radiobutton_msg;
   rb = HLH_gui_radiobutton_create(&group_right->e,(HLH_gui_flags){.fill_x = true, .style = 2},"Palette",NULL);
   rb->e.usr = 2;
   rb->e.msg_usr = rb_radiobutton_msg;
   rb = HLH_gui_radiobutton_create(&group_right->e,(HLH_gui_flags){.fill_x = true, .style = 2},"Colors",NULL);
   rb->e.usr = 3;
   rb->e.msg_usr = rb_radiobutton_msg;
   rb = HLH_gui_radiobutton_create(&group_right->e,(HLH_gui_flags){.fill_x = true, .style = 2},"Theme",NULL);
   rb->e.usr = 4;
   rb->e.msg_usr = rb_radiobutton_msg;
   rb = HLH_gui_radiobutton_create(&group_right->e,(HLH_gui_flags){.fill_x = true, .style = 2},"View",NULL);
   rb->e.usr = 5;
   rb->e.msg_usr = rb_radiobutton_msg;

   HLH_gui_radiobutton_set(sample,1,1);

#endif
}

static int64_t rb_radiobutton_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_CLICK)
   {
      //Uncheck
      if(di==0)
      {
         gui_groups_left[e->usr]->e.flags.ignore = true;
      }
      //Check
      else if(di==1)
      {
         gui_groups_left[e->usr]->e.flags.ignore = false;
         HLH_gui_element_layout(&e->window->e, e->window->e.bounds);
         HLH_gui_element_redraw(&e->window->e);
      }
   }

   return 0;
}

static int64_t radiobutton_sample_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_radiobutton *r = (HLH_gui_radiobutton *)e;
   if(msg==HLH_GUI_MSG_CLICK)
   {
      if(di)
      {
         sample_mode = r->e.usr;
         char tmp[256];
         snprintf(tmp,256,"%s \x1f",r->text);
         HLH_gui_menubar_label_set(gui_bar_sample,tmp,0);

         gui_process(0);
      }
   }
   return 0;
}

static int64_t radiobutton_scale_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_CLICK)
   {
      //Uncheck
      if(di==0)
      {
         gui_groups_sample[e->usr]->e.flags.ignore = true;
      }
      //Check
      else if(di==1)
      {
      gui_groups_sample[e->usr]->e.flags.ignore = false;
         HLH_gui_element_layout(&e->window->e, e->window->e.bounds);
         HLH_gui_element_redraw(&e->window->e);
         scale_relative = e->usr;
         gui_process(0);
      }
   }

   return 0;
}

//Case-insensitive extension check, so "gif"/"GIF"/"Gif" all match
static int slk_ext_is(const char *ext, const char *name)
{
   if(ext==NULL||name==NULL)
      return 0;

   size_t i = 0;
   for(;ext[i]!='\0'&&name[i]!='\0';i++)
   {
      char a = ext[i];
      char b = name[i];
      if(a>='A'&&a<='Z') a = (char)(a-'A'+'a');
      if(b>='A'&&b<='Z') b = (char)(b-'A'+'a');
      if(a!=b)
         return 0;
   }

   return ext[i]=='\0'&&name[i]=='\0';
}

static void gui_report_save_error(const char *what, const char *path)
{
   char message[1024];
   if(path!=NULL&&path[0]!='\0')
      snprintf(message,sizeof(message),"Failed to save %s:\n%s",what!=NULL?what:"file",path);
   else
      snprintf(message,sizeof(message),"Failed to save %s.",what!=NULL?what:"file");

   fprintf(stderr,"%s\n",message);
   SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"SLK_img2pixel save error",message,
                            window_root!=NULL?window_root->sdl_window:NULL);
}

static void gui_report_load_error(const char *what, const char *path)
{
   char message[1024];
   if(path!=NULL&&path[0]!='\0')
      snprintf(message,sizeof(message),"Failed to load %s:\n%s",what!=NULL?what:"file",path);
   else
      snprintf(message,sizeof(message),"Failed to load %s.",what!=NULL?what:"file");

   fprintf(stderr,"%s\n",message);
   SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"SLK_img2pixel load error",message,
                            window_root!=NULL?window_root->sdl_window:NULL);
}

static int gui_alpha_threshold(void)
{
   int threshold = dither_config.alpha_threshold;
   if(threshold<0)
      threshold = 0;
   if(threshold>255)
      threshold = 255;
   return threshold;
}

static void gui_fill_transparency_mask_from_image64(const Image64 *img, uint8_t *mask, size_t count)
{
   if(mask==NULL||count==0)
      return;

   int threshold = gui_alpha_threshold();
   if(img==NULL||threshold<=0)
   {
      memset(mask,0,count);
      return;
   }

   for(size_t i = 0;i<count;i++)
      mask[i] = ((int)(color64_a(img->data[i])>>7)<threshold)?1:0;
}

static void gui_fill_transparency_mask_from_image32(const Image32 *img, uint8_t *mask, size_t count)
{
   if(mask==NULL||count==0)
      return;

   int threshold = gui_alpha_threshold();
   if(img==NULL||threshold<=0)
   {
      memset(mask,0,count);
      return;
   }

   for(size_t i = 0;i<count;i++)
      mask[i] = ((int)color32_a(img->data[i])<threshold)?1:0;
}

static int gui_gif_prepare_transparency(uint8_t **frames, uint8_t **masks,
                                        size_t pixel_count, int frame_count,
                                        const uint32_t *palette_in, int palette_colors_in,
                                        uint32_t *palette_out, int *palette_colors_out)
{
   int palette_colors = palette_colors_in;
   if(palette_colors<1)
      palette_colors = 1;
   if(palette_colors>256)
      palette_colors = 256;
   if(palette_out!=NULL&&palette_in!=NULL)
      memcpy(palette_out,palette_in,sizeof(uint32_t)*(size_t)palette_colors);
   if(palette_colors_out!=NULL)
      *palette_colors_out = palette_colors;

   if(frames==NULL||masks==NULL||frame_count<1||pixel_count==0)
      return -1;

   int has_transparency = 0;
   int opaque_uses_zero = 0;
   uint8_t opaque_used[256];
   memset(opaque_used,0,sizeof(opaque_used));

   for(int fidx = 0;fidx<frame_count;fidx++)
   {
      if(frames[fidx]==NULL||masks[fidx]==NULL)
         continue;
      for(size_t i = 0;i<pixel_count;i++)
      {
         if(masks[fidx][i])
         {
            has_transparency = 1;
            continue;
         }
         uint8_t idx = frames[fidx][i];
         opaque_used[idx] = 1;
         if(idx==0)
            opaque_uses_zero = 1;
      }
   }

   if(!has_transparency)
      return -1;
   if(!opaque_uses_zero)
      return 0;

   int transparent_index = -1;
   if(palette_colors<256)
   {
      transparent_index = palette_colors;
      if(palette_out!=NULL&&palette_in!=NULL)
         palette_out[transparent_index] = palette_in[0];
      if(palette_colors_out!=NULL)
         *palette_colors_out = palette_colors+1;
   }
   else
   {
      for(int i = 0;i<256;i++)
      {
         if(!opaque_used[i])
         {
            transparent_index = i;
            break;
         }
      }
   }

   //With all 256 entries used by opaque pixels there is no spare index that
   //can represent transparency without corrupting an opaque palette colour;
   //keep the opaque pixels intact rather than marking index 0 transparent.
   if(transparent_index<0)
      return -1;

   for(int fidx = 0;fidx<frame_count;fidx++)
   {
      if(frames[fidx]==NULL||masks[fidx]==NULL)
         continue;
      for(size_t i = 0;i<pixel_count;i++)
      {
         if(masks[fidx][i])
            frames[fidx][i] = (uint8_t)transparent_index;
      }
   }

   return transparent_index;
}

static void gui_input_gif_free(void)
{
   if(gui_input_gif_frames!=NULL)
   {
      for(int i = 0;i<gui_input_gif_frame_count;i++)
         free(gui_input_gif_frames[i]);
      free(gui_input_gif_frames);
      gui_input_gif_frames = NULL;
   }
   if(gui_input_gif_delays_cs!=NULL)
   {
      free(gui_input_gif_delays_cs);
      gui_input_gif_delays_cs = NULL;
   }
   gui_input_gif_frame_count = 1;
}

//UTF-8-aware GIF reader matching third_party/softlk/shared/gif_read.c,
//so Unicode paths work on Windows without modifying the vendored copy
static int gui_gif_read_all_frames(const char *path, Image32 ***out_frames, int *out_frame_count, int **out_delays_cs)
{
   if(path==NULL||out_frames==NULL||out_frame_count==NULL)
      return 0;
   *out_frames = NULL;
   *out_frame_count = 0;
   if(out_delays_cs!=NULL)
      *out_delays_cs = NULL;

   FILE *f = HLH_fopen(path,"rb");
   if(f==NULL)
      return 0;

   fseek(f,0,SEEK_END);
   long file_size = ftell(f);
   fseek(f,0,SEEK_SET);
   if(file_size<=0||file_size>INT_MAX)
   {
      fclose(f);
      return 0;
   }

   uint8_t *file_data = malloc((size_t)file_size);
   if(file_data==NULL)
   {
      fclose(f);
      return 0;
   }

   size_t read = fread(file_data,1,(size_t)file_size,f);
   fclose(f);
   if(read!=(size_t)file_size)
   {
      free(file_data);
      return 0;
   }

   int width,height,layers,comp;
   int *delays_ms = NULL;
   uint8_t *decoded = stbi_load_gif_from_memory(file_data,(int)file_size,&delays_ms,&width,&height,&layers,&comp,4);
   free(file_data);

   if(decoded==NULL||width<=0||height<=0||layers<=0)
   {
      if(decoded!=NULL)
         stbi_image_free(decoded);
      if(delays_ms!=NULL)
         free(delays_ms);
      return 0;
   }

   Image32 **frames = malloc(sizeof(*frames)*(size_t)layers);
   if(frames==NULL)
   {
      stbi_image_free(decoded);
      if(delays_ms!=NULL)
         free(delays_ms);
      return 0;
   }
   for(int i = 0;i<layers;i++)
   {
      Image32 *img = malloc(sizeof(*img)+sizeof(*img->data)*(size_t)width*(size_t)height);
      if(img==NULL)
      {
         for(int j = 0;j<i;j++)
            free(frames[j]);
         free(frames);
         stbi_image_free(decoded);
         if(delays_ms!=NULL)
            free(delays_ms);
         return 0;
      }
      img->width = width;
      img->height = height;
      memcpy(img->data,decoded+(size_t)i*(size_t)width*(size_t)height*4,sizeof(*img->data)*(size_t)width*(size_t)height);
      frames[i] = img;
   }
   stbi_image_free(decoded);

   int *delays_cs = NULL;
   if(out_delays_cs!=NULL)
   {
      delays_cs = malloc(sizeof(*delays_cs)*(size_t)layers);
      if(delays_cs==NULL)
      {
         for(int i = 0;i<layers;i++)
            free(frames[i]);
         free(frames);
         if(delays_ms!=NULL)
            free(delays_ms);
         return 0;
      }
      for(int i = 0;i<layers;i++)
      {
         //stb reports delays in milliseconds; GIF's native unit is
         //centiseconds (hundredths of a second)
         int cs = delays_ms!=NULL?delays_ms[i]/10:10;
         delays_cs[i] = cs>0?cs:1;
      }
   }

   if(delays_ms!=NULL)
      free(delays_ms);

   *out_frames = frames;
   *out_frame_count = layers;
   if(out_delays_cs!=NULL)
      *out_delays_cs = delays_cs;

   return 1;
}

//Shared by "Load > Image" and drag&drop - decodes every frame if it's a GIF
static void gui_set_input_path(const char *path)
{
   if(path==NULL)
      return;

   char ext[64];
   app_paths_normalize_extension(path,ext,sizeof(ext));

   Image32 *img = NULL;
   int is_gif = slk_ext_is(ext,"gif");

   if(is_gif)
   {
      Image32 **frames = NULL;
      int frame_count = 1;
      int *delays_cs = NULL;

      if(!gui_gif_read_all_frames(path,&frames,&frame_count,&delays_cs))
      {
         gui_report_load_error("GIF image",path);
         return;
      }

      gui_input_gif_free();
      gui_input_gif_frames = frames;
      gui_input_gif_frame_count = frame_count;
      gui_input_gif_delays_cs = delays_cs;

      img = image32_dup(frames[0]);
   }
   else
   {
      FILE *f = HLH_fopen(path,"rb");
      if(f==NULL)
      {
         gui_report_load_error("image",path);
         return;
      }

      int width,height;
      uint32_t *data = HLH_gui_image_load(f,&width,&height);
      if(data!=NULL&&width>0&&height>0)
      {
         img = malloc(sizeof(*img)+sizeof(*img->data)*(size_t)width*(size_t)height);
         if(img!=NULL)
         {
            img->width = width;
            img->height = height;
            memcpy(img->data,data,sizeof(*img->data)*(size_t)width*(size_t)height);
         }
      }
      HLH_gui_image_free(data);
      fclose(f);

      if(img==NULL)
      {
         gui_report_load_error("image",path);
         return;
      }

      gui_input_gif_free();
   }

   slk_canvas_set_source(gui_canvas,img->data,img->width,img->height,path);
   if(gui_input!=NULL)
   {
      free(gui_input);
      gui_input = NULL;
   }
   gui_input = img;
   gui_set_source_dir(&gui_settings.path_image_dir,path);

   gui_process(0);
}


static int64_t filewatch_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg == HLH_GUI_MSG_CLICK)
   {
      gui.watch = true;
   }
   else if(msg == HLH_GUI_MSG_TIMER)
   {
      if(!gui.watch)
      {
         return 0;
      }

      SDL_PathInfo info;
      char *path = HLH_string_clone_to_cstring(gui.watch_path);
      bool success = SDL_GetPathInfo(path, &info);
      if(!success)
      {
         free(path);
         return 0;
      }

      if(info.modify_time != gui.watch_modtime)
      {
         gui.watch_modtime = info.modify_time;

         gui_set_input_path(path);
      }

      free(path);
   }

   return 0;
}

static HLH_string gui_dialog_default_location(void)
{
   const char *folder = SDL_GetUserFolder(SDL_FOLDER_DOWNLOADS);
   if(folder==NULL||folder[0]=='\0')
      folder = SDL_GetUserFolder(SDL_FOLDER_HOME);
   if(folder==NULL)
      return HLH_string_lit("");
   return HLH_string_from_cstring(folder);
}

//Record the directory containing a loaded file so save dialogs can default
//back to the source location instead of the user's home directory.
static void gui_set_source_dir(HLH_string *dir, const char *full_path)
{
   if(dir==NULL||full_path==NULL)
      return;

   HLH_string directory = HLH_path_directory(HLH_string_from_cstring(full_path));
   HLH_string_delete(dir);
   if(directory.size>0)
      *dir = HLH_string_clone(directory);
   else
      *dir = HLH_string_lit("");
}

//Build the default save-dialog location from a recorded source directory,
//the previous output filename (if any), and the source filename (fallback).
//Adds a default extension when the chosen name has none.
static void gui_save_location(char *out, size_t out_size, HLH_string dir,
                              HLH_string filename, HLH_string fallback,
                              const char *fallback_ext)
{
   if(out==NULL||out_size==0)
      return;

   HLH_string name = filename.size>0?filename:fallback;
   if(name.size==0)
      name = HLH_string_lit("output");

   int has_ext = 0;
   for(int i = (int)name.size-1;i>=0&&name.str[i]!='/'&&name.str[i]!='\\';i--)
   {
      if(name.str[i]=='.')
      {
         has_ext = 1;
         break;
      }
   }

   if(dir.size>0)
      snprintf(out,out_size,"%.*s/%.*s%s",(int)dir.size,dir.str,(int)name.size,name.str,
               has_ext?"":fallback_ext);
   else
      snprintf(out,out_size,"%.*s%s",(int)name.size,name.str,has_ext?"":fallback_ext);
}

static int64_t menu_load_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_menubutton *m = (HLH_gui_menubutton *)e;

   if(msg==HLH_GUI_MSG_CLICK_MENU)
   {
      //Image
      if(m->index==0)
      {
         HLH_gui_file_filter filters[] = {{"Image files", "png;gif;bmp;tga;jpg;jpeg"}};
         HLH_gui_open_file_dialog(e->window, 0, 1, filters, gui_dialog_default_location(), false);
         gui.dialog_open = true;
      }
      //Preset
      else if(m->index==1)
      {
         HLH_gui_file_filter filters[] = {{"JSON", "json"}};
         HLH_gui_open_file_dialog(e->window, 1, 1, filters, gui_dialog_default_location(), false);
         gui.dialog_open = true;
      }
      //Palette
      else if(m->index==2)
      {
         HLH_gui_file_filter filters[] = {{"Colour Palette", "pal;hex;gpl;png"}};
         HLH_gui_open_file_dialog(e->window, 2, 1, filters, gui_dialog_default_location(), false);
         gui.dialog_open = true;
      }
   }

   return 0;
}

static int64_t menu_save_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_menubutton *m = (HLH_gui_menubutton *)e;

   if(msg==HLH_GUI_MSG_CLICK_MENU)
   {
      //Image
      if(m->index==0)
      {
         if(gui_output==NULL)
            return 0;

         HLH_gui_file_filter filters[] = {{"PNG", "png"}, {"GIF", "gif"},
         {"TARGA", "tga"}, {"BMP", "bmp"}, {"pcx", "pcx"}};
         char save_location[2048];
         gui_save_location(save_location,sizeof(save_location),
                           gui_settings.path_image_dir,gui_settings.path_image_output,
                           gui_settings.path_image_input,".png");
         HLH_string default_location = HLH_string_from_cstring(save_location);
         HLH_gui_save_file_dialog(e->window, 0, 5, filters, default_location);
         gui.dialog_open = true;

#if 0
         if(gui_output==NULL)
            return 0;

         char ext[512] = {0};
         char path[1024] = {0};
         image_save_select(path,ext);

         if(strcmp(ext, "PCX") == 0 || strcmp(ext, "pcx") == 0)
         {
            image8_save(gui_output,path,ext);
         }
         else if(strcmp(ext,"GIF")==0||strcmp(ext,"gif")==0)
         {
            int frame_count = gui_input_gif_frame_count;
            uint8_t **gif_frames = malloc(sizeof(*gif_frames)*(size_t)frame_count);
            int *gif_delays = malloc(sizeof(*gif_delays)*(size_t)frame_count);
            size_t frame_bytes = (size_t)gui_output->width*(size_t)gui_output->height;

            //Frame 0 is whatever's currently in the live-preview output
            gif_frames[0] = malloc(frame_bytes);
            memcpy(gif_frames[0],gui_output->data,frame_bytes);
            gif_delays[0] = (frame_count>1&&gui_input_gif_delays_cs!=NULL)?gui_input_gif_delays_cs[0]:10;

            //Same target size gui_process() computes for the live preview
            int out_width,out_height;
            if(scale_relative)
            {
               out_width = gui_input->width/HLH_non_zero(size_relative_x);
               out_height = gui_input->height/HLH_non_zero(size_relative_y);
            }
            else
            {
               out_width = size_absolute_x;
               out_height = size_absolute_y;
            }

            for(int fidx = 1;fidx<frame_count;fidx++)
            {
               Image64 *img64 = image32to64(gui_input_gif_frames[fidx]);
               image64_blur(img64,blur_amount);
               Image64 *sampled = image64_sample(img64,out_width,out_height,sample_mode,x_offset,y_offset);
               free(img64);
               image64_sharpen(sampled,sharp_amount);
               image64_hscb(sampled,hue,saturation,contrast,brightness);
               image64_gamma(sampled,gamma);
               image64_tint(sampled,tint_red,tint_green,tint_blue);

               Image64 *cleanup_src = (cleanup_enabled&&cleanup_protect_details)?image64_dup(sampled):NULL;
               SLK_img8and32 foutput = image64_dither(sampled,&dither_config);
               gui_cleanup_output(&foutput,cleanup_src);
               free(cleanup_src);
               free(sampled);

               gif_frames[fidx] = malloc(frame_bytes);
               memcpy(gif_frames[fidx],foutput.img8->data,frame_bytes);
               gif_delays[fidx] = gui_input_gif_delays_cs[fidx];

               free(foutput.img8);
               free(foutput.img32);
            }

            SLK_gif_write(path,gui_output->width,gui_output->height,dither_config.palette,dither_config.palette_colors,gif_frames,frame_count,gif_delays,1,-1);

            for(int fidx = 0;fidx<frame_count;fidx++)
               free(gif_frames[fidx]);
            free(gif_frames);
            free(gif_delays);
         }
         else
         {
            FILE *fp = HLH_fopen(path, "wb");
            if(fp != NULL)
            {
               HLH_gui_image_save(fp, gui_output32->data, gui_output32->width, gui_output32->height, ext);
               fclose(fp);
            }
         }
#endif
      }
      //Preset
      else if(m->index==1)
      {
         HLH_gui_file_filter filters[] = {{"JSON", "json"}};
         char save_location[2048];
         gui_save_location(save_location,sizeof(save_location),
                           gui_settings.path_preset_dir,gui_settings.path_preset_output,
                           gui_settings.path_preset_input,".json");
         HLH_string default_location = HLH_string_from_cstring(save_location);
         HLH_gui_save_file_dialog(e->window, 1, 1, filters, default_location);
         gui.dialog_open = true;
#if 0
         FILE *f = preset_save_select();
         //const char *preset = preset_save_select();
         //FILE *f = fopen(preset,"w");
         //if(f==NULL)
            //return 0;

         HLH_json5_root *root = HLH_json_create_root();
         HLH_json_object_add_real(&root->root,HLH_string_lit("blur_amount"),blur_amount);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("sample_mode"),sample_mode);
         HLH_json_object_add_real(&root->root,HLH_string_lit("x_offset"),x_offset);
         HLH_json_object_add_real(&root->root,HLH_string_lit("y_offset"),y_offset);
         HLH_json_object_add_boolean(&root->root,HLH_string_lit("scale_relative"),scale_relative);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("size_relative_x"),size_relative_x);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("size_relative_y"),size_relative_y);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("size_absolute_x"),size_absolute_x);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("size_absolute_y"),size_absolute_y);
         HLH_json_object_add_real(&root->root,HLH_string_lit("sharp_amount"),sharp_amount);
         HLH_json_object_add_real(&root->root,HLH_string_lit("brightness"),brightness);
         HLH_json_object_add_real(&root->root,HLH_string_lit("contrast"),contrast);
         HLH_json_object_add_real(&root->root,HLH_string_lit("saturation"),saturation);
         HLH_json_object_add_real(&root->root,HLH_string_lit("hue"),hue);
         HLH_json_object_add_real(&root->root,HLH_string_lit("gamma"),gamma);
         HLH_json_object_add_boolean(&root->root,HLH_string_lit("kmeanspp"),kmeanspp);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_alpha_threshold"),dither_config.alpha_threshold);
         HLH_json_object_add_real(&root->root,HLH_string_lit("dither_dither_amount"),dither_config.dither_amount);
         HLH_json_object_add_real(&root->root,HLH_string_lit("dither_diffusion_strength"),dither_config.diffusion_strength);
         HLH_json_object_add_real(&root->root,HLH_string_lit("dither_flat_protection"),dither_config.flat_protection);
         HLH_json_object_add_real(&root->root,HLH_string_lit("dither_edge_protection"),dither_config.edge_protection);
         HLH_json_object_add_boolean(&root->root,HLH_string_lit("cleanup_enabled"),cleanup_enabled);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("cleanup_min_region"),cleanup_min_region);
         HLH_json_object_add_real(&root->root,HLH_string_lit("cleanup_strength"),cleanup_strength);
         HLH_json_object_add_boolean(&root->root,HLH_string_lit("cleanup_protect_details"),cleanup_protect_details);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_target_colors"),dither_config.target_colors);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_dither_mode"),dither_config.dither_mode);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_color_dist"),dither_config.color_dist);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("tint_red"),tint_red);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("tint_green"),tint_green);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("tint_blue"),tint_blue);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_palette_colors"),dither_config.palette_colors);
         HLH_json5 array = HLH_json_create_array();
         for(int i = 0;i<256;i++)
            HLH_json_array_add_integer(&array,dither_config.palette[i]);
         HLH_json_object_add_array(&root->root,HLH_string_lit("dither_palette"),array);

         HLH_json_write_file(f,&root->root);
         HLH_json_free(root);

         if(f!=NULL)
            fclose(f);
#endif
      }
      //Palette
      else if(m->index==2)
      {
         HLH_gui_file_filter filters[] = {{"jasc-pal", "pal"}, {"hex", "hex"},
         {"gpl", "gpl"}};
         char save_location[2048];
         gui_save_location(save_location,sizeof(save_location),
                           gui_settings.path_palette_dir,gui_settings.path_palette_output,
                           gui_settings.path_palette_input,".gpl");
         HLH_string default_location = HLH_string_from_cstring(save_location);
         HLH_gui_save_file_dialog(e->window, 2, 3, filters, default_location);
         gui.dialog_open = true;
#if 0
         char ext[512] = {0};
         FILE *f = palette_save_select(ext);
         //const char *palette = palette_save_select();

         SLK_palette_save(f,dither_config.palette,dither_config.palette_colors,ext);
         if(f!=NULL)
            fclose(f);
#endif
      }
   }

   return 0;
}

static int64_t menu_help_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   return 0;
}

//Update the selected palette colour's hex text field. Kept in one place so
//palette selection, RGB sliders, hex entry and the colour picker all agree.
static void gui_update_color_hex(void)
{
   if(gui.entry_color_hex==NULL)
      return;
   if(color_selected<0||color_selected>=dither_config.palette_colors)
      color_selected = 0;
   uint32_t c = dither_config.palette[color_selected];
   char hex[8];
   snprintf(hex,sizeof(hex),"%02x%02x%02x",
            (unsigned)color32_r(c),(unsigned)color32_g(c),(unsigned)color32_b(c));
   HLH_gui_entry_set(gui.entry_color_hex,hex);
}

static int gui_map_cols_for_size(int size)
{
   if(size<1)
      size = 1;
   //A map tile is 128 blocks; round up so a 200px image still reports 2
   //columns while exact multiples stay exact.
   int cols = (size+127)/128;
   if(cols<1) cols = 1;
   if(cols>32) cols = 32;
   return cols;
}

//Width/height -> map grid. Called whenever an absolute size changes.
static void gui_sync_grid_from_size(void)
{
   int cols = gui_map_cols_for_size(size_absolute_x);
   int rows = gui_map_cols_for_size(size_absolute_y);
   map_grid_cols = cols;
   map_grid_rows = rows;

   if(gui.slider_map_cols!=NULL)
      HLH_gui_slider_set(gui.slider_map_cols,cols-1,31,0,1);
   if(gui.slider_map_rows!=NULL)
      HLH_gui_slider_set(gui.slider_map_rows,rows-1,31,0,1);
   char buffer[16];
   snprintf(buffer,sizeof(buffer),"%d",cols);
   if(gui.entry_map_cols!=NULL)
      HLH_gui_entry_set(gui.entry_map_cols,buffer);
   snprintf(buffer,sizeof(buffer),"%d",rows);
   if(gui.entry_map_rows!=NULL)
      HLH_gui_entry_set(gui.entry_map_rows,buffer);
}

//Map grid -> width/height. Keeps both pairs of controls and the canvas in
//sync without recursively firing the other pair's callbacks.
static void gui_apply_map_grid_dimensions(void)
{
   int mw = 0;
   int mh = 0;
   if(!slk_map_grid_dimensions(map_grid_cols,map_grid_rows,&mw,&mh))
      return;

   scale_relative = 0;
   size_absolute_x = mw;
   size_absolute_y = mh;

   if(gui.slider_width!=NULL)
      HLH_gui_slider_set(gui.slider_width,size_absolute_x-1,SLK_MAX_SLIDER_DIM-1,0,1);
   if(gui.slider_height!=NULL)
      HLH_gui_slider_set(gui.slider_height,size_absolute_y-1,SLK_MAX_SLIDER_DIM-1,0,1);
   if(gui.entry_width!=NULL)
   {
      char buffer[16];
      snprintf(buffer,sizeof(buffer),"%d",size_absolute_x);
      HLH_gui_entry_set(gui.entry_width,buffer);
      snprintf(buffer,sizeof(buffer),"%d",size_absolute_y);
      HLH_gui_entry_set(gui.entry_height,buffer);
   }
   if(gui.sample_scale_mode[0]!=NULL)
      HLH_gui_radiobutton_set(gui.sample_scale_mode[0],1,1);
   gui_process(0);
}

static int64_t slider_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_slider *s = (HLH_gui_slider *)e;
   if(msg==HLH_GUI_MSG_SLIDER_VALUE_CHANGED)
   {
      char buffer[512];
      if(s->e.usr==SLIDER_BLUR)
      {
         blur_amount = (float)s->value/16.f;
         snprintf(buffer,512,"%.2f",blur_amount);
         HLH_gui_entry_set(gui.entry_blur,buffer);
         gui_process(0);
      }
      else if(s->e.usr==SLIDER_X_OFF)
      {
         x_offset = (float)s->value/500.f;
         snprintf(buffer,512,"%.2f",x_offset);
         HLH_gui_entry_set(gui.entry_x_off,buffer);
         gui_process(0);
      }
      else if(s->e.usr==SLIDER_Y_OFF)
      {
         y_offset = (float)s->value/500.f;
         snprintf(buffer,512,"%.2f",y_offset);
         HLH_gui_entry_set(gui.entry_y_off,buffer);
         gui_process(0);
      }
      else if(s->e.usr==SLIDER_WIDTH)
      {
         size_absolute_x = s->value+1;
         snprintf(buffer,512,"%d",size_absolute_x);
         HLH_gui_entry_set(gui.entry_width,buffer);
         gui_sync_grid_from_size();
         gui_process(0);
      }
      else if(s->e.usr==SLIDER_HEIGHT)
      {
         size_absolute_y = s->value+1;
         snprintf(buffer,512,"%d",size_absolute_y);
         HLH_gui_entry_set(gui.entry_height,buffer);
         gui_sync_grid_from_size();
         gui_process(0);
      }
      else if(s->e.usr==SLIDER_SCALE_X)
      {
         size_relative_x = s->value+1;
         snprintf(buffer,512,"%d",size_relative_x);
         HLH_gui_entry_set(gui.entry_scale_x,buffer);
         gui_process(0);
      }
      else if(s->e.usr==SLIDER_SCALE_Y)
      {
         size_relative_y = s->value+1;
         snprintf(buffer,512,"%d",size_relative_y);
         HLH_gui_entry_set(gui.entry_scale_y,buffer);
         gui_process(0);
      }
      else if(s->e.usr==SLIDER_ALPHA_THRESHOLD)
      {
         dither_config.alpha_threshold = s->value;
         snprintf(buffer,512,"%d",dither_config.alpha_threshold);
         HLH_gui_entry_set(gui.entry_alpha_threshold,buffer);
         gui_process(3);
      }
      else if(s->e.usr==SLIDER_DITHER_AMOUNT)
      {
         dither_config.dither_amount = (float)s->value/500.f;
         snprintf(buffer,512,"%.2f",dither_config.dither_amount);
         HLH_gui_entry_set(gui.entry_dither_amount,buffer);
         gui_process(3);
      }
      else if(s->e.usr==SLIDER_DIFFUSION_STRENGTH)
      {
         dither_config.diffusion_strength = (float)s->value/500.f;
         snprintf(buffer,512,"%.2f",dither_config.diffusion_strength);
         HLH_gui_entry_set(gui.entry_diffusion_strength,buffer);
         gui_process(3);
      }
      else if(s->e.usr==SLIDER_FLAT_PROTECTION)
      {
         dither_config.flat_protection = (float)s->value/500.f;
         snprintf(buffer,512,"%.2f",dither_config.flat_protection);
         HLH_gui_entry_set(gui.entry_flat_protection,buffer);
         gui_process(3);
      }
      else if(s->e.usr==SLIDER_EDGE_PROTECTION)
      {
         dither_config.edge_protection = (float)s->value/500.f;
         snprintf(buffer,512,"%.2f",dither_config.edge_protection);
         HLH_gui_entry_set(gui.entry_edge_protection,buffer);
         gui_process(3);
      }
      else if(s->e.usr==SLIDER_CLEANUP_MIN)
      {
         cleanup_min_region = s->value+1;
         snprintf(buffer,512,"%d",cleanup_min_region);
         HLH_gui_entry_set(gui.entry_cleanup_min,buffer);
         gui_process(3);
      }
      else if(s->e.usr==SLIDER_CLEANUP_STRENGTH)
      {
         cleanup_strength = (float)s->value/100.f;
         snprintf(buffer,512,"%.2f",cleanup_strength);
         HLH_gui_entry_set(gui.entry_cleanup_strength,buffer);
         gui_process(3);
      }
      else if(s->e.usr==SLIDER_MAP_COLS||s->e.usr==SLIDER_MAP_ROWS)
      {
         if(s->e.usr==SLIDER_MAP_COLS)
            map_grid_cols = s->value+1;
         else
            map_grid_rows = s->value+1;
         char grid_buffer[64];
         snprintf(grid_buffer,sizeof(grid_buffer),"%d",map_grid_cols);
         HLH_gui_entry_set(gui.entry_map_cols,grid_buffer);
         snprintf(grid_buffer,sizeof(grid_buffer),"%d",map_grid_rows);
         HLH_gui_entry_set(gui.entry_map_rows,grid_buffer);
         gui_apply_map_grid_dimensions();
      }
      else if(s->e.usr==SLIDER_TARGET_COLORS)
      {
         dither_config.target_colors = s->value+1;
         snprintf(buffer,512,"%d",dither_config.target_colors);
         HLH_gui_entry_set(gui.entry_target_colors,buffer);
         gui_process(3);
      }
      else if(s->e.usr==SLIDER_SHARP)
      {
         sharp_amount = (float)s->value/500.f;
         snprintf(buffer,512,"%.2f",sharp_amount);
         HLH_gui_entry_set(gui.entry_sharp,buffer);
         gui_process(1);
      }
      else if(s->e.usr==SLIDER_BRIGHTNESS)
      {
         brightness = (float)(s->value-250)/250.f;
         snprintf(buffer,512,"%.2f",brightness);
         HLH_gui_entry_set(gui.entry_brightness,buffer);
         gui_process(2);
      }
      else if(s->e.usr==SLIDER_CONTRAST)
      {
         contrast = (float)s->value/100.f;
         snprintf(buffer,512,"%.2f",contrast);
         HLH_gui_entry_set(gui.entry_contrast,buffer);
         gui_process(2);
      }
      else if(s->e.usr==SLIDER_SATURATION)
      {
         saturation = (float)s->value/100.f;
         snprintf(buffer,512,"%.2f",saturation);
         HLH_gui_entry_set(gui.entry_saturation,buffer);
         gui_process(2);
      }
      else if(s->e.usr==SLIDER_HUE)
      {
         hue = (float)s->value-180.f;
         snprintf(buffer,512,"%.0f",hue);
         HLH_gui_entry_set(gui.entry_hue,buffer);
         gui_process(2);
      }
      else if(s->e.usr==SLIDER_GAMMA)
      {
         gamma = (float)s->value/100.f;
         snprintf(buffer,512,"%.2f",gamma);
         HLH_gui_entry_set(gui.entry_gamma,buffer);
         gui_process(2);
      }
      else if(s->e.usr==SLIDER_COLOR_COUNT)
      {
         dither_config.palette_colors = s->value+1;
         snprintf(buffer,512,"%d",dither_config.palette_colors);
         HLH_gui_entry_set(gui.entry_color_count,buffer);
         HLH_gui_element_redraw(&gui.group_palette->e);
         gui_process(3);
      }
      else if(s->e.usr==SLIDER_COLOR_RED)
      {
         uint32_t c = dither_config.palette[color_selected];
         dither_config.palette[color_selected] = ((uint32_t)s->value)|(color32_g(c)<<8)|(color32_b(c)<<16)|(color32_a(c)<<24);
         snprintf(buffer,512,"%d",s->value);
         HLH_gui_entry_set(gui.entry_color_red,buffer);

         if(c!=dither_config.palette[color_selected])
         {
            gui_update_color_hex();
            HLH_gui_element_redraw(&gui.group_palette->e);
            gui_process(3);
         }
      }
      else if(s->e.usr==SLIDER_COLOR_GREEN)
      {
         uint32_t c = dither_config.palette[color_selected];
         dither_config.palette[color_selected] = (color32_r(c))|((uint32_t)s->value<<8)|(color32_b(c)<<16)|(color32_a(c)<<24);
         snprintf(buffer,512,"%d",s->value);
         HLH_gui_entry_set(gui.entry_color_green,buffer);

         if(c!=dither_config.palette[color_selected])
         {
            gui_update_color_hex();
            HLH_gui_element_redraw(&gui.group_palette->e);
            gui_process(3);
         }
      }
      else if(s->e.usr==SLIDER_COLOR_BLUE)
      {
         uint32_t c = dither_config.palette[color_selected];
         dither_config.palette[color_selected] = (color32_r(c))|(color32_g(c)<<8)|((uint32_t)s->value<<16)|(color32_a(c)<<24);
         snprintf(buffer,512,"%d",s->value);
         HLH_gui_entry_set(gui.entry_color_blue,buffer);

         if(c!=dither_config.palette[color_selected])
         {
            gui_update_color_hex();
            HLH_gui_element_redraw(&gui.group_palette->e);
            gui_process(3);
         }
      }
      else if(s->e.usr==SLIDER_TINT_RED)
      {
         tint_red = (uint8_t)s->value;
         snprintf(buffer,512,"%d",s->value);
         HLH_gui_entry_set(gui.entry_tint_red,buffer);
         gui_process(2);
      }
      else if(s->e.usr==SLIDER_TINT_GREEN)
      {
         tint_green = (uint8_t)s->value;
         snprintf(buffer,512,"%d",s->value);
         HLH_gui_entry_set(gui.entry_tint_green,buffer);
         gui_process(2);
      }
      else if(s->e.usr==SLIDER_TINT_BLUE)
      {
         tint_blue = (uint8_t)s->value;
         snprintf(buffer,512,"%d",s->value);
         HLH_gui_entry_set(gui.entry_tint_blue,buffer);
         gui_process(2);
      }
   }

   return 0;
}

static int64_t entry_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_entry *entry = (HLH_gui_entry *)e;
   if(msg==HLH_GUI_MSG_TEXTINPUT_END)
   {
      if(entry->e.usr==ENTRY_BLUR)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_blur,(int)(value*16.f),512,1,1);
      }
      else if(entry->e.usr==ENTRY_X_OFF)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_x_off,(int)(value*500.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_Y_OFF)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_y_off,(int)(value*500.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_WIDTH||entry->e.usr==ENTRY_HEIGHT)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         if(value<1)
            value = 1;
         if(entry->e.usr==ENTRY_WIDTH)
            size_absolute_x = value;
         else
            size_absolute_y = value;
         slk_image_dimensions_clamp(&size_absolute_x,&size_absolute_y);
         scale_relative = 0;
         HLH_gui_slider_set(gui.slider_width,size_absolute_x>SLK_MAX_SLIDER_DIM?SLK_MAX_SLIDER_DIM-1:size_absolute_x-1,SLK_MAX_SLIDER_DIM-1,0,1);
         HLH_gui_slider_set(gui.slider_height,size_absolute_y>SLK_MAX_SLIDER_DIM?SLK_MAX_SLIDER_DIM-1:size_absolute_y-1,SLK_MAX_SLIDER_DIM-1,0,1);
         HLH_gui_radiobutton_set(gui.sample_scale_mode[0],1,1);
         char dimension_buffer[64];
         snprintf(dimension_buffer,sizeof(dimension_buffer),"%d",size_absolute_x);
         HLH_gui_entry_set(gui.entry_width,dimension_buffer);
          snprintf(dimension_buffer,sizeof(dimension_buffer),"%d",size_absolute_y);
          HLH_gui_entry_set(gui.entry_height,dimension_buffer);
          gui_sync_grid_from_size();
          gui_process(0);
       }
      else if(entry->e.usr==ENTRY_SCALE_X)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_scale_x,value-1,31,1,1);
      }
      else if(entry->e.usr==ENTRY_SCALE_Y)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_scale_y,value-1,31,1,1);
      }
      else if(entry->e.usr==ENTRY_SHARP)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_sharp,(int)(value*500.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_ALPHA_THRESHOLD)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_alpha_threshold,value,255,1,1);
      }
      else if(entry->e.usr==ENTRY_DITHER_AMOUNT)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_dither_amount,(int)(value*500.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_DIFFUSION_STRENGTH)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_diffusion_strength,(int)(value*500.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_FLAT_PROTECTION)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_flat_protection,(int)(value*500.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_EDGE_PROTECTION)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_edge_protection,(int)(value*500.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_CLEANUP_MIN)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         if(value<1) value = 1;
         if(value>64) value = 64;
         HLH_gui_slider_set(gui.slider_cleanup_min,value-1,63,1,1);
      }
      else if(entry->e.usr==ENTRY_CLEANUP_STRENGTH)
      {
         float value = strtof(entry->entry,NULL);
         if(value<0.f) value = 0.f;
         if(value>1.f) value = 1.f;
         HLH_gui_slider_set(gui.slider_cleanup_strength,(int)(value*100.f),100,1,1);
      }
       else if(entry->e.usr==ENTRY_MAP_COLS)
       {
          int value = (int)strtol(entry->entry,NULL,10);
          if(value<1) value = 1;
          if(value>32) value = 32;
          map_grid_cols = value;
          //Update the slider display without relying on its callback: if the
          //typed value happens to equal the slider's current value,
          //HLH_gui_slider_set() suppresses the callback and the grid/size
          //sync would be skipped.
          HLH_gui_slider_set(gui.slider_map_cols,value-1,31,0,1);
          char dimension_buffer[16];
          snprintf(dimension_buffer,sizeof(dimension_buffer),"%d",map_grid_cols);
          HLH_gui_entry_set(gui.entry_map_cols,dimension_buffer);
          gui_apply_map_grid_dimensions();
       }
       else if(entry->e.usr==ENTRY_MAP_ROWS)
       {
          int value = (int)strtol(entry->entry,NULL,10);
          if(value<1) value = 1;
          if(value>32) value = 32;
          map_grid_rows = value;
          HLH_gui_slider_set(gui.slider_map_rows,value-1,31,0,1);
          char dimension_buffer[16];
          snprintf(dimension_buffer,sizeof(dimension_buffer),"%d",map_grid_rows);
          HLH_gui_entry_set(gui.entry_map_rows,dimension_buffer);
          gui_apply_map_grid_dimensions();
       }
       else if(entry->e.usr==ENTRY_MAPART_ALPHA)
       {
          int value = (int)strtol(entry->entry,NULL,10);
          if(value<0) value = 0;
          if(value>100) value = 100;
          gui_settings.mapart_reference_alpha = value;
          if(gui_canvas!=NULL)
             slk_canvas_set_reference_alpha(gui_canvas,(float)value/100.0f);
          HLH_gui_slider_set(gui.slider_mapart_alpha,value,100,0,1);
          char alpha_buffer[16];
          snprintf(alpha_buffer,sizeof(alpha_buffer),"%d",value);
          HLH_gui_entry_set(gui.entry_mapart_alpha,alpha_buffer);
       }
      else if(entry->e.usr==ENTRY_TARGET_COLORS)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_target_colors,value-1,255,1,1);
      }
      else if(entry->e.usr==ENTRY_COLOR_COUNT)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_color_count,value-1,255,1,1);
      }
      else if(entry->e.usr==ENTRY_COLOR_RED)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_color_red,value,255,1,1);
      }
      else if(entry->e.usr==ENTRY_COLOR_GREEN)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_color_green,value,255,1,1);
      }
       else if(entry->e.usr==ENTRY_COLOR_BLUE)
       {
          int value = (int)strtol(entry->entry,NULL,10);
          HLH_gui_slider_set(gui.slider_color_blue,value,255,1,1);
       }
       else if(entry->e.usr==ENTRY_COLOR_HEX)
       {
          uint32_t color;
          if(gui_theme_from_hex(entry->entry,&color))
          {
             if(color_selected<0||color_selected>=dither_config.palette_colors)
                color_selected = 0;
             dither_config.palette[color_selected] = color;
             HLH_gui_slider_set(gui.slider_color_red,color32_r(color),255,0,1);
             HLH_gui_slider_set(gui.slider_color_green,color32_g(color),255,0,1);
             HLH_gui_slider_set(gui.slider_color_blue,color32_b(color),255,0,1);
             char rgb_buffer[16];
             snprintf(rgb_buffer,sizeof(rgb_buffer),"%u",(unsigned)color32_r(color));
             HLH_gui_entry_set(gui.entry_color_red,rgb_buffer);
             snprintf(rgb_buffer,sizeof(rgb_buffer),"%u",(unsigned)color32_g(color));
             HLH_gui_entry_set(gui.entry_color_green,rgb_buffer);
             snprintf(rgb_buffer,sizeof(rgb_buffer),"%u",(unsigned)color32_b(color));
             HLH_gui_entry_set(gui.entry_color_blue,rgb_buffer);
             gui_update_color_hex();
             HLH_gui_element_redraw(&gui.group_palette->e);
             gui_process(3);
          }
          else
          {
             //Invalid input: restore the previous valid value.
             gui_update_color_hex();
          }
       }
       else if(entry->e.usr==ENTRY_TINT_RED)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_tint_red,value,255,1,1);
      }
      else if(entry->e.usr==ENTRY_TINT_GREEN)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_tint_green,value,255,1,1);
      }
      else if(entry->e.usr==ENTRY_TINT_BLUE)
      {
         int value = (int)strtol(entry->entry,NULL,10);
         HLH_gui_slider_set(gui.slider_tint_blue,value,255,1,1);
      }
      else if(entry->e.usr==ENTRY_BRIGHTNESS)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_brightness,(int)(value*250.f+250.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_CONTRAST)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_contrast,(int)(value*100.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_SATURATION)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_saturation,(int)(value*100.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_HUE)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_hue,(int)(value+180.f),360,1,1);
      }
      else if(entry->e.usr==ENTRY_GAMMA)
      {
         float value = strtof(entry->entry,NULL);
         HLH_gui_slider_set(gui.slider_gamma,(int)(value*100.f),500,1,1);
      }
      else if(entry->e.usr==ENTRY_THEME_BG||entry->e.usr==ENTRY_THEME_BORDER||
              entry->e.usr==ENTRY_THEME_BEVEL_DARK||entry->e.usr==ENTRY_THEME_BEVEL_LIGHT||
              entry->e.usr==ENTRY_THEME_TEXT)
      {
         uint32_t color;
          if(gui_theme_from_hex(entry->entry,&color))
          {
            //Manual colour edits make the theme custom rather than one of
            //the built-in presets.
            gui_settings.theme_preset = -1;
            if(entry->e.usr==ENTRY_THEME_BG)
               HLH_gui_theme_current.bg = color;
            else if(entry->e.usr==ENTRY_THEME_BORDER)
               HLH_gui_theme_current.border = color;
            else if(entry->e.usr==ENTRY_THEME_BEVEL_DARK)
               HLH_gui_theme_current.bevel_dark = color;
            else if(entry->e.usr==ENTRY_THEME_BEVEL_LIGHT)
               HLH_gui_theme_current.bevel_light = color;
            else if(entry->e.usr==ENTRY_THEME_TEXT)
               HLH_gui_theme_current.text = color;
         }

         //Re-sync the field with the actual current value - either the
         //newly parsed color, or (if what was typed wasn't valid hex) the
         //previous value, so the box never shows something that wasn't
         //actually applied.
         gui_theme_refresh_entries();
         HLH_gui_element_layout(&e->window->e,e->window->e.bounds);
         HLH_gui_element_redraw(&e->window->e);
      }
   }

   return 0;
}

static int64_t button_add_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_button *button = (HLH_gui_button *)e;
   if(msg==HLH_GUI_MSG_CLICK)
   {
      if(button->e.usr==BUTTON_BLUR)
         HLH_gui_slider_set(gui.slider_blur,(int)((blur_amount+0.25f)*16.f),512,1,1);
      else if(button->e.usr==BUTTON_X_OFF)
         HLH_gui_slider_set(gui.slider_x_off,(int)((x_offset+0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_Y_OFF)
         HLH_gui_slider_set(gui.slider_y_off,(int)((y_offset+0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_WIDTH)
         HLH_gui_slider_set(gui.slider_width,size_absolute_x+8-1,4095,1,1);
      else if(button->e.usr==BUTTON_HEIGHT)
         HLH_gui_slider_set(gui.slider_height,size_absolute_y+8-1,4095,1,1);
      else if(button->e.usr==BUTTON_SCALE_X)
         HLH_gui_slider_set(gui.slider_scale_x,size_relative_x+1-1,31,1,1);
      else if(button->e.usr==BUTTON_SCALE_Y)
         HLH_gui_slider_set(gui.slider_scale_y,size_relative_y+1-1,31,1,1);
      else if(button->e.usr==BUTTON_SHARP)
         HLH_gui_slider_set(gui.slider_sharp,(int)((sharp_amount+0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_ALPHA_THRESHOLD)
         HLH_gui_slider_set(gui.slider_alpha_threshold,dither_config.alpha_threshold+8,255,1,1);
      else if(button->e.usr==BUTTON_DITHER_AMOUNT)
         HLH_gui_slider_set(gui.slider_dither_amount,(int)((dither_config.dither_amount+0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_DIFFUSION_STRENGTH)
         HLH_gui_slider_set(gui.slider_diffusion_strength,(int)((dither_config.diffusion_strength+0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_FLAT_PROTECTION)
         HLH_gui_slider_set(gui.slider_flat_protection,(int)((dither_config.flat_protection+0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_EDGE_PROTECTION)
         HLH_gui_slider_set(gui.slider_edge_protection,(int)((dither_config.edge_protection+0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_TARGET_COLORS)
         HLH_gui_slider_set(gui.slider_target_colors,dither_config.target_colors+1-1,255,1,1);
      else if(button->e.usr==BUTTON_COLOR_COUNT)
         HLH_gui_slider_set(gui.slider_color_count,dither_config.palette_colors+4-1,255,1,1);
      else if(button->e.usr==BUTTON_COLOR_RED)
         HLH_gui_slider_set(gui.slider_color_red,color32_r(dither_config.palette[color_selected])+4,255,1,1);
      else if(button->e.usr==BUTTON_COLOR_GREEN)
         HLH_gui_slider_set(gui.slider_color_green,color32_g(dither_config.palette[color_selected])+4,255,1,1);
      else if(button->e.usr==BUTTON_COLOR_BLUE)
         HLH_gui_slider_set(gui.slider_color_blue,color32_b(dither_config.palette[color_selected])+4,255,1,1);
      else if(button->e.usr==BUTTON_TINT_RED)
         HLH_gui_slider_set(gui.slider_tint_red,tint_red+4,255,1,1);
      else if(button->e.usr==BUTTON_TINT_GREEN)
         HLH_gui_slider_set(gui.slider_tint_green,tint_green+4,255,1,1);
      else if(button->e.usr==BUTTON_TINT_BLUE)
         HLH_gui_slider_set(gui.slider_tint_blue,tint_blue+4,255,1,1);
      else if(button->e.usr==BUTTON_BRIGHTNESS)
         HLH_gui_slider_set(gui.slider_brightness,(int)((brightness+0.1f)*250.f+250.f),500,1,1);
      else if(button->e.usr==BUTTON_CONTRAST)
         HLH_gui_slider_set(gui.slider_contrast,(int)((contrast+0.1f)*100.f),500,1,1);
      else if(button->e.usr==BUTTON_SATURATION)
         HLH_gui_slider_set(gui.slider_saturation,(int)((saturation+0.1f)*100.f),500,1,1);
      else if(button->e.usr==BUTTON_HUE)
         HLH_gui_slider_set(gui.slider_hue,(int)((hue+10.f)+180.f),360,1,1);
      else if(button->e.usr==BUTTON_GAMMA)
         HLH_gui_slider_set(gui.slider_gamma,(int)((gamma+0.1f)*100.f),500,1,1);
      else if(button->e.usr==BUTTON_CLEANUP_MIN)
         HLH_gui_slider_set(gui.slider_cleanup_min,cleanup_min_region+4-1,63,1,1);
      else if(button->e.usr==BUTTON_CLEANUP_STRENGTH)
         HLH_gui_slider_set(gui.slider_cleanup_strength,(int)((cleanup_strength+0.1f)*100.f),100,1,1);
      else if(button->e.usr==BUTTON_MAP_COLS)
         HLH_gui_slider_set(gui.slider_map_cols,map_grid_cols+1-1,31,1,1);
      else if(button->e.usr==BUTTON_MAP_ROWS)
         HLH_gui_slider_set(gui.slider_map_rows,map_grid_rows+1-1,31,1,1);
   }

   return 0;
}

static int64_t button_sub_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_button *button = (HLH_gui_button *)e;
   if(msg==HLH_GUI_MSG_CLICK)
   {
      if(button->e.usr==BUTTON_BLUR)
         HLH_gui_slider_set(gui.slider_blur,(int)((blur_amount-0.25f)*16.f),512,1,1);
      else if(button->e.usr==BUTTON_X_OFF)
         HLH_gui_slider_set(gui.slider_x_off,(int)((x_offset-0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_Y_OFF)
         HLH_gui_slider_set(gui.slider_y_off,(int)((y_offset-0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_WIDTH)
         HLH_gui_slider_set(gui.slider_width,size_absolute_x-8-1,4095,1,1);
      else if(button->e.usr==BUTTON_HEIGHT)
         HLH_gui_slider_set(gui.slider_height,size_absolute_y-8-1,4095,1,1);
      else if(button->e.usr==BUTTON_SCALE_X)
         HLH_gui_slider_set(gui.slider_scale_x,size_relative_x-1-1,31,1,1);
      else if(button->e.usr==BUTTON_SCALE_Y)
         HLH_gui_slider_set(gui.slider_scale_y,size_relative_y-1-1,31,1,1);
      else if(button->e.usr==BUTTON_SHARP)
         HLH_gui_slider_set(gui.slider_sharp,(int)((sharp_amount-0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_ALPHA_THRESHOLD)
         HLH_gui_slider_set(gui.slider_alpha_threshold,dither_config.alpha_threshold-8,255,1,1);
      else if(button->e.usr==BUTTON_DITHER_AMOUNT)
         HLH_gui_slider_set(gui.slider_dither_amount,(int)((dither_config.dither_amount-0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_DIFFUSION_STRENGTH)
         HLH_gui_slider_set(gui.slider_diffusion_strength,(int)((dither_config.diffusion_strength-0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_FLAT_PROTECTION)
         HLH_gui_slider_set(gui.slider_flat_protection,(int)((dither_config.flat_protection-0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_EDGE_PROTECTION)
         HLH_gui_slider_set(gui.slider_edge_protection,(int)((dither_config.edge_protection-0.1f)*500.f),500,1,1);
      else if(button->e.usr==BUTTON_TARGET_COLORS)
         HLH_gui_slider_set(gui.slider_target_colors,dither_config.target_colors-1-1,255,1,1);
      else if(button->e.usr==BUTTON_COLOR_COUNT)
         HLH_gui_slider_set(gui.slider_color_count,dither_config.palette_colors-4-1,255,1,1);
      else if(button->e.usr==BUTTON_COLOR_RED)
         HLH_gui_slider_set(gui.slider_color_red,color32_r(dither_config.palette[color_selected])-4,255,1,1);
      else if(button->e.usr==BUTTON_COLOR_GREEN)
         HLH_gui_slider_set(gui.slider_color_green,color32_g(dither_config.palette[color_selected])-4,255,1,1);
      else if(button->e.usr==BUTTON_COLOR_BLUE)
         HLH_gui_slider_set(gui.slider_color_blue,color32_b(dither_config.palette[color_selected])-4,255,1,1);
      else if(button->e.usr==BUTTON_TINT_RED)
         HLH_gui_slider_set(gui.slider_tint_red,tint_red-4,255,1,1);
      else if(button->e.usr==BUTTON_TINT_GREEN)
         HLH_gui_slider_set(gui.slider_tint_green,tint_green-4,255,1,1);
      else if(button->e.usr==BUTTON_TINT_BLUE)
         HLH_gui_slider_set(gui.slider_tint_blue,tint_blue-4,255,1,1);
      else if(button->e.usr==BUTTON_BRIGHTNESS)
         HLH_gui_slider_set(gui.slider_brightness,(int)((brightness-0.1f)*250.f+250.f),500,1,1);
      else if(button->e.usr==BUTTON_CONTRAST)
         HLH_gui_slider_set(gui.slider_contrast,(int)((contrast-0.1f)*100.f),500,1,1);
      else if(button->e.usr==BUTTON_SATURATION)
         HLH_gui_slider_set(gui.slider_saturation,(int)((saturation-0.1f)*100.f),500,1,1);
      else if(button->e.usr==BUTTON_HUE)
         HLH_gui_slider_set(gui.slider_hue,(int)((hue-10.f)+180.f),360,1,1);
      else if(button->e.usr==BUTTON_GAMMA)
         HLH_gui_slider_set(gui.slider_gamma,(int)((gamma-0.1f)*100.f),500,1,1);
      else if(button->e.usr==BUTTON_CLEANUP_MIN)
         HLH_gui_slider_set(gui.slider_cleanup_min,cleanup_min_region-4-1,63,1,1);
      else if(button->e.usr==BUTTON_CLEANUP_STRENGTH)
         HLH_gui_slider_set(gui.slider_cleanup_strength,(int)((cleanup_strength-0.1f)*100.f),100,1,1);
      else if(button->e.usr==BUTTON_MAP_COLS)
         HLH_gui_slider_set(gui.slider_map_cols,map_grid_cols-1-1,31,1,1);
      else if(button->e.usr==BUTTON_MAP_ROWS)
         HLH_gui_slider_set(gui.slider_map_rows,map_grid_rows-1-1,31,1,1);
   }

   return 0;
}

static int64_t checkbutton_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_CLICK)
   {
      if(e->usr==CHECKBUTTON_KMEANSPP)
      {
         kmeanspp = di;
      }
      else if(e->usr==CHECKBUTTON_CLEANUP)
      {
         cleanup_enabled = di;
         gui_process(3);
      }
      else if(e->usr==CHECKBUTTON_CLEANUP_PROTECT)
      {
         cleanup_protect_details = di;
         gui_process(3);
      }
   }

   return 0;
}

static void gui_set_mapart_bit(uint32_t bit, int enabled)
{
   if(bit==0)
      return;

   uint32_t mask = gui_settings.mapart_mask;
   if(enabled)
      mask |= bit;
   else
      mask &= ~bit;
   gui_settings.mapart_mask = mask;

   slk_canvas_set_mapart_mask(gui_canvas,mask);
   if(bit==SLK_MAPART_COMPARE)
      slk_canvas_set_compare(gui_canvas,(mask&SLK_MAPART_COMPARE)!=0);

   for(int i = 0;i<GUI_MAPART_CHECK_COUNT;i++)
   {
      if(gui_mapart_check_bits[i]==bit&&gui_mapart_checks[i]!=NULL)
         HLH_gui_checkbutton_set(gui_mapart_checks[i],(mask&bit)!=0,0,1);
   }

   if(bit==SLK_MAPART_REFERENCE_ALPHA)
   {
      gui_update_reference_alpha_visibility();
      if(gui_label_reference_opacity!=NULL&&gui_label_reference_opacity->e.window!=NULL)
      {
         HLH_gui_element_layout(&gui_label_reference_opacity->e.window->e,
                                gui_label_reference_opacity->e.window->e.bounds);
         HLH_gui_element_redraw(&gui_label_reference_opacity->e.window->e);
      }
   }
}

static int64_t mapart_checkbutton_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_CLICK)
      gui_set_mapart_bit((uint32_t)e->usr,di!=0);

   return 0;
}

static int64_t mapart_slider_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_slider *s = (HLH_gui_slider *)e;
   if(msg==HLH_GUI_MSG_SLIDER_VALUE_CHANGED&&s->e.usr==SLIDER_MAPART_ALPHA)
   {
      gui_settings.mapart_reference_alpha = s->value;
      if(gui_canvas!=NULL)
         slk_canvas_set_reference_alpha(gui_canvas,(float)s->value/100.0f);
      if(gui.entry_mapart_alpha!=NULL)
      {
         char buffer[16];
         snprintf(buffer,sizeof(buffer),"%d",s->value);
         HLH_gui_entry_set(gui.entry_mapart_alpha,buffer);
      }
   }

   return 0;
}


static int64_t mapart_button_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_CLICK&&gui_canvas!=NULL)
      slk_canvas_reset_view(gui_canvas);

   return 0;
}

static int64_t mapart_origin_entry_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_TEXTINPUT_END)
   {
      HLH_gui_entry *entry = (HLH_gui_entry *)e;
      int value = (int)strtol(entry->entry,NULL,10);
      if(entry->e.usr==0)
         gui_settings.mapart_grid_origin_x = value;
      else
         gui_settings.mapart_grid_origin_y = value;
      if(gui_canvas!=NULL)
         slk_canvas_set_mapart_grid_origin(gui_canvas,
                                           gui_settings.mapart_grid_origin_x,
                                           gui_settings.mapart_grid_origin_y);
   }

   return 0;
}

static void mapart_cursor_callback(void *user, const SlkMapartSample *sample, bool inside)
{
   (void)user;
   if(gui_label_mapart_coords==NULL||gui_label_mapart_color==NULL)
      return;

   char text[256];
   char text2[128];
   if(!inside||sample==NULL)
   {
      snprintf(text,sizeof(text),"X: --  Y: --  Chunk: --");
      snprintf(text2,sizeof(text2),"RGB: --  Palette: --");
   }
   else
   {
      snprintf(text,sizeof(text),
               "Block %d,%d  Chunk %d,%d [%d,%d]  Map %d,%d",
               sample->block_x,sample->block_y,
               sample->chunk_x,sample->chunk_y,
               sample->chunk_local_x,sample->chunk_local_y,
               sample->map_x,sample->map_y);
      if(sample->has_color)
      {
         unsigned r = sample->color&0xffu;
         unsigned g = (sample->color>>8)&0xffu;
         unsigned b = (sample->color>>16)&0xffu;
         snprintf(text2,sizeof(text2),"#%02X%02X%02X  RGB %u,%u,%u  Palette %d",
                  r,g,b,r,g,b,sample->palette_index);
      }
      else
      {
         snprintf(text2,sizeof(text2),"RGB: --  Palette: --");
      }
   }

   HLH_gui_label_set(gui_label_mapart_coords,text);
   HLH_gui_label_set(gui_label_mapart_color,text2);
}

static void mapart_view_callback(void *user, const SlkViewportRecord *record)
{
   (void)user;
   if(record!=NULL&&record->valid)
      gui_settings.viewport = *record;
}

static void gui_update_reference_alpha_visibility(void)
{
   if(gui_label_reference_opacity==NULL||gui_group_reference_opacity==NULL)
      return;

   int visible = (gui_settings.mapart_mask&SLK_MAPART_REFERENCE_ALPHA)!=0;
   HLH_gui_element_invisible(&gui_label_reference_opacity->e,!visible);
   HLH_gui_element_invisible(&gui_group_reference_opacity->e,!visible);
}

static void mapart_refresh_widgets(void)
{
   for(int i = 0;i<GUI_MAPART_CHECK_COUNT;i++)
   {
      if(gui_mapart_checks[i]==NULL)
         continue;
      uint32_t bit = gui_mapart_check_bits[i];
      HLH_gui_checkbutton_set(gui_mapart_checks[i],(gui_settings.mapart_mask&bit)!=0,0,1);
   }
   if(gui.slider_mapart_alpha!=NULL)
      HLH_gui_slider_set(gui.slider_mapart_alpha,gui_settings.mapart_reference_alpha,100,0,1);
   if(gui.entry_mapart_alpha!=NULL)
   {
      char buffer[16];
      snprintf(buffer,sizeof(buffer),"%d",gui_settings.mapart_reference_alpha);
      HLH_gui_entry_set(gui.entry_mapart_alpha,buffer);
   }
   gui_update_reference_alpha_visibility();
}

static int64_t radiobutton_dither_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_radiobutton *r = (HLH_gui_radiobutton *)e;
   if(msg==HLH_GUI_MSG_CLICK)
   {
      if(di)
      {
         dither_config.dither_mode = r->e.usr;
         char tmp[256];
         snprintf(tmp,256,"%s \x1f",r->text);
         HLH_gui_menubar_label_set(gui_bar_dither,tmp,0);

         gui_groups_dither[0]->e.flags.ignore = true;
         gui_groups_dither[1]->e.flags.ignore = true;
         gui_groups_dither[2]->e.flags.ignore = true;
         
         switch(dither_config.dither_mode)
         {
         case SLK_DITHER_BAYER8X8:
         case SLK_DITHER_BAYER4X4:
         case SLK_DITHER_BAYER2X2:
         case SLK_DITHER_CLUSTER8X8:
         case SLK_DITHER_CLUSTER4X4:
         case SLK_DITHER_BAYER5X5:
         case SLK_DITHER_BAYER3X3:
            gui_groups_dither[1]->e.flags.ignore = false;
            break;
         case SLK_DITHER_NONE:
         case SLK_DITHER_FLOYD:
         case SLK_DITHER_FLOYD2:
         case SLK_DITHER_ATKINSON:
         case SLK_DITHER_STUCKI:
         case SLK_DITHER_BURKES:
         case SLK_DITHER_SIERRA:
         case SLK_DITHER_SIERRA_TWOROW:
         case SLK_DITHER_SIERRA_LITE:
         case SLK_DITHER_PICOCAD:
            gui_groups_dither[0]->e.flags.ignore = false;
            break;
         case SLK_DITHER_MEDIAN_CUT:
            gui_groups_dither[2]->e.flags.ignore = false;
            break;
         }

         HLH_gui_element_layout(&gui_groups_left[1]->e,gui_groups_left[1]->e.bounds);
         HLH_gui_element_redraw(&gui_groups_left[1]->e);

         gui_process(3);
      }
   }

   return 0;
}

static int64_t radiobutton_distance_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_radiobutton *r = (HLH_gui_radiobutton *)e;
   if(msg==HLH_GUI_MSG_CLICK)
   {
      if(di==1)
      {
         dither_config.color_dist = r->e.usr;
         char tmp[256];
         snprintf(tmp,256,"%s \x1f",r->text);
         HLH_gui_menubar_label_set(gui_bar_distance,tmp,0);

         gui_process(3);
      }
   }

   return 0;
}

static int64_t radiobutton_palette_builtin_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_radiobutton *r = (HLH_gui_radiobutton *)e;
   if(msg==HLH_GUI_MSG_CLICK&&di)
   {
      int count = slk_palette_builtin_fill((int)r->e.usr,dither_config.palette,256);
      if(count<=0)
         return 0;

      dither_config.palette_colors = count;
      color_selected = 0;
      gui_refresh_settings_widgets();
      gui_process(3);
      HLH_gui_element_redraw(&gui_groups_left[2]->e);
   }
   return 0;
}

static int64_t radiobutton_palette_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_radiobutton *r = (HLH_gui_radiobutton *)e;

   if(msg==HLH_GUI_MSG_DRAW)
   {
      if(r->e.usr>=dither_config.palette_colors)
         return 1;

      int scale = HLH_gui_get_scale();
      HLH_gui_rect bounds = r->e.bounds;

      uint32_t color = *((uint32_t *)r->e.usr_ptr);

      //Infill
      HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.min[0], bounds.min[1], bounds.max[0], bounds.max[1]),color);

      //Border
      if(r->state||r->checked)
      {
         HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.min[0] + 0 * scale, bounds.min[1] + 1 * scale, bounds.min[0] + 1 * scale, bounds.max[1] - 1 * scale), 0xff000000);
         HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.min[0] + 0 * scale, bounds.max[1] - 1 * scale, bounds.max[0] - 1 * scale, bounds.max[1] - 0 * scale), 0xff000000);

         HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.max[0] - 1 * scale, bounds.min[1] + 1 * scale, bounds.max[0] - 0 * scale, bounds.max[1] - 1 * scale), 0xff323232);
         HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.min[0] + 1 * scale, bounds.min[1] + 0 * scale, bounds.max[0] - 0 * scale, bounds.min[1] + 1 * scale), 0xff323232);
      }
      else
      {
         HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.min[0] + 0 * scale, bounds.min[1] + 1 * scale, bounds.min[0] + 1 * scale, bounds.max[1] - 0 * scale), 0xff323232);
         HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.min[0] + 0 * scale, bounds.max[1] - 1 * scale, bounds.max[0] - 1 * scale, bounds.max[1] - 0 * scale), 0xff323232);

         HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.max[0] - 1 * scale, bounds.min[1] + 1 * scale, bounds.max[0] - 0 * scale, bounds.max[1] - 1 * scale), 0xffc8c8c8);
         HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.min[0] + 1 * scale, bounds.min[1] + 0 * scale, bounds.max[0] - 0 * scale, bounds.min[1] + 1 * scale), 0xffc8c8c8);
      }

      int height = (bounds.max[1] - bounds.min[1]);
      int dim = (HLH_GUI_GLYPH_HEIGHT)*HLH_gui_get_scale();
      int offset = (height - dim) / 2;
      if(r->checked)
      {
         uint32_t box_color = 0xff000000;
         if(color32_r(color)<128&&color32_g(color)<128&&color32_b(color)<128)
            box_color = 0xffffffff;
         HLH_gui_draw_rectangle_fill(&r->e, HLH_gui_rect_make(bounds.min[0] + offset + 5 * scale, bounds.min[1] + offset + 4 * scale, bounds.min[0] + dim + offset - 4 * scale, bounds.min[1] + offset - 5 * scale + dim), box_color);
      }

      return 1;
   }
   else if(msg==HLH_GUI_MSG_GET_WIDTH)
   {
      return 16*HLH_gui_get_scale();
   }
   else if(msg==HLH_GUI_MSG_GET_HEIGHT)
   {
      return 16*HLH_gui_get_scale();
   }
   else if(msg==HLH_GUI_MSG_CLICK)
   {
      if(di)
      {
         color_selected = r->e.usr;
         uint32_t c = dither_config.palette[color_selected];
         HLH_gui_slider_set(gui.slider_color_red,color32_r(c),255,1,1);
         HLH_gui_slider_set(gui.slider_color_green,color32_g(c),255,1,1);
         HLH_gui_slider_set(gui.slider_color_blue,color32_b(c),255,1,1);
         gui_update_color_hex();
      }
   }

   return 0;
}

static int64_t button_palette_gen_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_CLICK)
   {
      Image32 *img_kmeans = image64to32(cache_tint);
      image32_kmeans(img_kmeans,dither_config.palette,dither_config.palette_colors,time(NULL),kmeanspp);
      free(img_kmeans);
      HLH_gui_element_redraw(&gui.group_palette->e);
      gui_process(3);
   }

   return 0;
}

static void gui_cleanup_output(SLK_img8and32 *out, const Image64 *source)
{
   if(out==NULL||out->img8==NULL||out->img32==NULL||!cleanup_enabled)
      return;
   SLK_cleanup_config cleanup;
   cleanup.enabled = cleanup_enabled;
   cleanup.min_region = cleanup_min_region;
   cleanup.strength = cleanup_strength;
   cleanup.protect_details = cleanup_protect_details;
   slk_cleanup_apply(out->img8,out->img32,dither_config.palette,
                     dither_config.palette_colors,source,&cleanup);
}

static void gui_process(int from)
{
   if(block_process)
      return;

   if(gui_input==NULL)
   {
      //No source image: make sure a stale output texture cannot keep the
      //canvas in a half-valid state.
      slk_canvas_clear_output(gui_canvas);
      return;
   }

   if(gui_output!=NULL||gui_output32!=NULL)
   {
      free(gui_output);
      free(gui_output32);
      gui_output = NULL;
      gui_output32 = NULL;
   }

   if(from<=0||cache_sample==NULL)
   {
      if(cache_sample!=NULL)
      {
         free(cache_sample);
         cache_sample = NULL;
      }

      Image64 *img = image32to64(gui_input);
      if(img==NULL)
      {
         slk_canvas_clear_output(gui_canvas);
         return;
      }
      image64_blur(img,blur_amount);

      int width = 0;
      int height = 0;
      if(scale_relative)
      {
         width = img->width/HLH_non_zero(size_relative_x);
         height = img->height/HLH_non_zero(size_relative_y);
      }
      else
      {
         width = size_absolute_x;
         height = size_absolute_y;
      }
      slk_image_dimensions_clamp(&width,&height);
      cache_sample = image64_sample(img,width,height,sample_mode,x_offset,y_offset);
      free(img);
      if(cache_sample==NULL)
      {
         slk_canvas_clear_output(gui_canvas);
         return;
      }
   }

   if(from<=1||cache_sharp==NULL)
   {
      if(cache_sharp!=NULL)
      {
         free(cache_sharp);
         cache_sharp = NULL;
      }

      cache_sharp = image64_dup(cache_sample);
      if(cache_sharp==NULL)
      {
         slk_canvas_clear_output(gui_canvas);
         return;
      }
      image64_sharpen(cache_sharp,sharp_amount);
   }

   if(from<=2||cache_tint==NULL)
   {
      if(cache_tint!=NULL)
      {
         free(cache_tint);
         cache_tint = NULL;
      }

      cache_tint = image64_dup(cache_sharp);
      if(cache_tint==NULL)
      {
         slk_canvas_clear_output(gui_canvas);
         return;
      }
      image64_hscb(cache_tint,hue,saturation,contrast,brightness);
      image64_gamma(cache_tint,gamma);
      image64_tint(cache_tint,tint_red,tint_green,tint_blue);
   }

   Image64 *dither_input = image64_dup(cache_tint);
   if(dither_input==NULL)
   {
      slk_canvas_clear_output(gui_canvas);
      return;
   }
   SLK_img8and32 output = image64_dither(dither_input, &dither_config);
   free(dither_input);
   gui_output = output.img8;
   gui_output32 = output.img32;

   if(gui_output!=NULL&&gui_output32!=NULL)
   {
      SLK_img8and32 cleanup_output = {gui_output,gui_output32};
      gui_cleanup_output(&cleanup_output,cache_tint);
      slk_canvas_set_output(gui_canvas,gui_output32->data,
                            gui_output->data,dither_config.palette,dither_config.palette_colors,
                            gui_output32->width,gui_output32->height);
   }
   else
   {
      //Partial allocation: release whichever half succeeded.
      free(gui_output);
      free(gui_output32);
      gui_output = NULL;
      gui_output32 = NULL;
      slk_canvas_clear_output(gui_canvas);
   }
}

void gui_load_preset(FILE *f)
{
   block_process = 1;
   if(f!=NULL)
   {
      HLH_json5 fallback = {0};
      HLH_json5_root *root = HLH_json_parse_file_stream(f);

      blur_amount = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("blur_amount"),0.);
      sample_mode = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("sample_mode"),0);
      x_offset = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("x_offset"),0.f);
      y_offset = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("y_offset"),0.f);
      scale_relative = HLH_json_get_object_boolean(&root->root,HLH_string_lit("scale_relative"),0);
      size_relative_x = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("size_relative_x"),2);
      size_relative_y = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("size_relative_y"),2);
      size_absolute_x = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("size_absolute_x"),64);
      size_absolute_y = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("size_absolute_y"),64);
      slk_image_dimensions_clamp(&size_absolute_x,&size_absolute_y);
      map_grid_cols = gui_map_cols_for_size(size_absolute_x);
      map_grid_rows = gui_map_cols_for_size(size_absolute_y);
      sharp_amount = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("sharp_amount"),0.f);
      brightness = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("brightness"),0.f);
      contrast = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("contrast"),1.f);
      saturation = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("saturation"),1.f);
      hue = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("hue"),0.f);
      gamma = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("gamma"),1.f);
      kmeanspp = HLH_json_get_object_boolean(&root->root,HLH_string_lit("kmeanspp"),1);
      tint_red = (uint8_t)HLH_json_get_object_integer(&root->root,HLH_string_lit("tint_red"),255);
      tint_green = (uint8_t)HLH_json_get_object_integer(&root->root,HLH_string_lit("tint_green"),255);
      tint_blue = (uint8_t)HLH_json_get_object_integer(&root->root,HLH_string_lit("tint_blue"),255);
      dither_config.alpha_threshold = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("dither_alpha_threshold"),128);
      dither_config.dither_amount = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("dither_dither_amount"),0.2f);
      dither_config.target_colors = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("dither_target_colors"),8);
      //dither_config.use_median = HLH_json_get_object_boolean(&root->root,HLH_string_lit("dither_use_median"),0);
      dither_config.dither_mode = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("dither_dither_mode"),2);
      dither_config.color_dist = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("dither_color_dist"),SLK_OKLAB);
      dither_config.palette_colors = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("dither_palette_colors"),2);
      HLH_json5 *array = HLH_json_get_object_array(&root->root,HLH_string_lit("dither_palette"),&fallback);
      for(int i = 0;i<256;i++)
         dither_config.palette[i] = (uint32_t)HLH_json_get_array_integer(array,i,0);

      cleanup_enabled = HLH_json_get_object_boolean(&root->root,HLH_string_lit("cleanup_enabled"),0);
      cleanup_min_region = (int)HLH_json_get_object_integer(&root->root,HLH_string_lit("cleanup_min_region"),4);
      cleanup_strength = (float)HLH_json_get_object_real(&root->root,HLH_string_lit("cleanup_strength"),0.35f);
      cleanup_protect_details = (int)HLH_json_get_object_boolean(&root->root,HLH_string_lit("cleanup_protect_details"),1);
      if(cleanup_min_region<1) cleanup_min_region = 1;
      if(cleanup_min_region>64) cleanup_min_region = 64;
      if(cleanup_strength<0.f) cleanup_strength = 0.f;
      if(cleanup_strength>1.f) cleanup_strength = 1.f;
      if(sample_mode<0||sample_mode>SLK_SAMPLE_AREA)
         sample_mode = 0;
      if(dither_config.dither_mode<SLK_DITHER_NONE||dither_config.dither_mode>SLK_DITHER_ATKINSON)
         dither_config.dither_mode = SLK_DITHER_NONE;
      if(dither_config.color_dist<0||dither_config.color_dist>SLK_CAM16_UCS)
         dither_config.color_dist = SLK_OKLAB;
      if(dither_config.palette_colors<1)
         dither_config.palette_colors = 1;
      if(dither_config.palette_colors>256)
         dither_config.palette_colors = 256;

      HLH_json_free(root);

      color_selected = 0;
   }
   else
   {
      blur_amount = 0.;
      sample_mode = 0;
      x_offset = 0.f;
      y_offset = 0.f;
      scale_relative = 0;
      size_relative_x = 2;
      size_relative_y = 2;
      size_absolute_x = 64;
      size_absolute_y = 64;
      sharp_amount = 0.f;
      brightness = 0.f;
      contrast = 1.f;
      saturation = 1.f;
      hue = 0.f;
      gamma = 1.f;
      color_selected = 0;
      kmeanspp = 1;
      tint_red = 255;
      tint_green = 255;
      tint_blue = 255;
      dither_config.alpha_threshold = 128;
      dither_config.dither_amount = 0.2f;
      dither_config.diffusion_strength = 1.0f;
      dither_config.flat_protection = 0.0f;
      dither_config.edge_protection = 0.0f;
      //dither_config.use_median = 0;
      dither_config.dither_mode = SLK_DITHER_NONE;
      dither_config.color_dist = SLK_OKLAB;
      dither_config.target_colors = 8;

      //Default palette: Flat Fullblock. Its colours are ingested from the
      //provided FlatFullblock.gpl (also copied into palettes/ in the repo).
      int default_palette = slk_palette_builtin_default();
      int default_count = slk_palette_builtin_fill(default_palette,dither_config.palette,256);
      if(default_count<=0)
      {
         dither_config.palette[0] = 0xff000000;
         default_count = 1;
      }
      dither_config.palette_colors = default_count;
      cleanup_enabled = 0;
      cleanup_min_region = 4;
      cleanup_strength = 0.35f;
      cleanup_protect_details = 1;
   }

   gui_refresh_settings_widgets();

   block_process = 0;
   gui_process(0);
}

//Push the model values into every edit box. Slider callbacks normally do
//this incrementally, but presets/scripts/palette loads change many settings
//at once and the old refresh only updated a handful of fields.
static void gui_refresh_entries(void)
{
   char buffer[64];
#define GUI_SET_ENTRY(field,fmt,value) \
   do{ if(gui.field!=NULL){ snprintf(buffer,sizeof(buffer),fmt,value); HLH_gui_entry_set(gui.field,buffer); } }while(0)

   GUI_SET_ENTRY(entry_blur,"%.2f",blur_amount);
   GUI_SET_ENTRY(entry_x_off,"%.2f",x_offset);
   GUI_SET_ENTRY(entry_y_off,"%.2f",y_offset);
   GUI_SET_ENTRY(entry_width,"%d",size_absolute_x);
   GUI_SET_ENTRY(entry_height,"%d",size_absolute_y);
   GUI_SET_ENTRY(entry_scale_x,"%d",size_relative_x);
   GUI_SET_ENTRY(entry_scale_y,"%d",size_relative_y);
   GUI_SET_ENTRY(entry_sharp,"%.2f",sharp_amount);
   GUI_SET_ENTRY(entry_brightness,"%.2f",brightness);
   GUI_SET_ENTRY(entry_contrast,"%.2f",contrast);
   GUI_SET_ENTRY(entry_saturation,"%.2f",saturation);
   GUI_SET_ENTRY(entry_hue,"%.0f",hue);
   GUI_SET_ENTRY(entry_gamma,"%.2f",gamma);
   GUI_SET_ENTRY(entry_alpha_threshold,"%d",dither_config.alpha_threshold);
   GUI_SET_ENTRY(entry_dither_amount,"%.2f",dither_config.dither_amount);
   GUI_SET_ENTRY(entry_diffusion_strength,"%.2f",dither_config.diffusion_strength);
   GUI_SET_ENTRY(entry_flat_protection,"%.2f",dither_config.flat_protection);
   GUI_SET_ENTRY(entry_edge_protection,"%.2f",dither_config.edge_protection);
   GUI_SET_ENTRY(entry_target_colors,"%d",dither_config.target_colors);
   GUI_SET_ENTRY(entry_color_count,"%d",dither_config.palette_colors);
   GUI_SET_ENTRY(entry_tint_red,"%u",(unsigned)tint_red);
   GUI_SET_ENTRY(entry_tint_green,"%u",(unsigned)tint_green);
   GUI_SET_ENTRY(entry_tint_blue,"%u",(unsigned)tint_blue);
   GUI_SET_ENTRY(entry_cleanup_min,"%d",cleanup_min_region);
   GUI_SET_ENTRY(entry_cleanup_strength,"%.2f",cleanup_strength);
   GUI_SET_ENTRY(entry_map_cols,"%d",map_grid_cols);
   GUI_SET_ENTRY(entry_map_rows,"%d",map_grid_rows);
   GUI_SET_ENTRY(entry_mapart_alpha,"%d",gui_settings.mapart_reference_alpha);

   if(dither_config.palette_colors>0)
   {
      if(color_selected<0||color_selected>=dither_config.palette_colors)
         color_selected = 0;
      uint32_t c = dither_config.palette[color_selected];
      GUI_SET_ENTRY(entry_color_red,"%u",(unsigned)color32_r(c));
      GUI_SET_ENTRY(entry_color_green,"%u",(unsigned)color32_g(c));
      GUI_SET_ENTRY(entry_color_blue,"%u",(unsigned)color32_b(c));
      gui_update_color_hex();
   }
#undef GUI_SET_ENTRY
}

static void gui_refresh_settings_widgets(void)
{
   //Keep script/preset values in range before indexing the option arrays.
   if(sample_mode<0||sample_mode>SLK_SAMPLE_AREA)
      sample_mode = 0;
   if(scale_relative<0||scale_relative>1)
      scale_relative = scale_relative?1:0;
   if(dither_config.dither_mode<SLK_DITHER_NONE||dither_config.dither_mode>SLK_DITHER_ATKINSON)
      dither_config.dither_mode = SLK_DITHER_NONE;
   if(dither_config.color_dist<SLK_RGB_EUCLIDIAN||dither_config.color_dist>SLK_CAM16_UCS)
      dither_config.color_dist = SLK_OKLAB;
   if(dither_config.palette_colors<1)
      dither_config.palette_colors = 1;
   if(dither_config.palette_colors>256)
      dither_config.palette_colors = 256;
   if(color_selected<0||color_selected>=dither_config.palette_colors)
      color_selected = 0;

   //trigger_msg=0: a refresh should only update the widgets, not fire the
   //same callbacks (and image reprocessing) that a user edit would.
   HLH_gui_slider_set(gui.slider_blur,(int)(blur_amount*16.f),512,0,1);
   HLH_gui_slider_set(gui.slider_x_off,(int)(x_offset*500.f),500,0,1);
   HLH_gui_slider_set(gui.slider_y_off,(int)(y_offset*500.f),500,0,1);
   HLH_gui_slider_set(gui.slider_width,size_absolute_x>SLK_MAX_SLIDER_DIM?SLK_MAX_SLIDER_DIM-1:size_absolute_x-1,SLK_MAX_SLIDER_DIM-1,0,1);
   HLH_gui_slider_set(gui.slider_height,size_absolute_y>SLK_MAX_SLIDER_DIM?SLK_MAX_SLIDER_DIM-1:size_absolute_y-1,SLK_MAX_SLIDER_DIM-1,0,1);
   HLH_gui_slider_set(gui.slider_map_cols,map_grid_cols-1,31,0,1);
   HLH_gui_slider_set(gui.slider_map_rows,map_grid_rows-1,31,0,1);
   HLH_gui_slider_set(gui.slider_scale_x,size_relative_x-1,31,0,1);
   HLH_gui_slider_set(gui.slider_scale_y,size_relative_y-1,31,0,1);
   HLH_gui_slider_set(gui.slider_sharp,(int)(sharp_amount*500.f),500,0,1);
   HLH_gui_slider_set(gui.slider_brightness,(int)(brightness*250.f+250.f),500,0,1);
   HLH_gui_slider_set(gui.slider_contrast,(int)(contrast*100.f),500,0,1);
   HLH_gui_slider_set(gui.slider_saturation,(int)(saturation*100.f),500,0,1);
   HLH_gui_slider_set(gui.slider_hue,(int)(hue+180.f),360,0,1);
   HLH_gui_slider_set(gui.slider_gamma,(int)(gamma*100.f),500,0,1);
   HLH_gui_slider_set(gui.slider_alpha_threshold,dither_config.alpha_threshold,255,0,1);
   HLH_gui_slider_set(gui.slider_dither_amount,(int)(dither_config.dither_amount*500.f),500,0,1);
   HLH_gui_slider_set(gui.slider_diffusion_strength,(int)(dither_config.diffusion_strength*500.f),500,0,1);
   HLH_gui_slider_set(gui.slider_flat_protection,(int)(dither_config.flat_protection*500.f),500,0,1);
   HLH_gui_slider_set(gui.slider_edge_protection,(int)(dither_config.edge_protection*500.f),500,0,1);
   HLH_gui_slider_set(gui.slider_target_colors,dither_config.target_colors-1,255,0,1);
   HLH_gui_slider_set(gui.slider_cleanup_min,cleanup_min_region-1,63,0,1);
   HLH_gui_slider_set(gui.slider_cleanup_strength,(int)(cleanup_strength*100.f),100,0,1);
   HLH_gui_slider_set(gui.slider_color_count,dither_config.palette_colors-1,255,0,1);
   HLH_gui_slider_set(gui.slider_tint_red,tint_red,255,0,1);
   HLH_gui_slider_set(gui.slider_tint_green,tint_green,255,0,1);
   HLH_gui_slider_set(gui.slider_tint_blue,tint_blue,255,0,1);
   if(dither_config.palette_colors>0)
   {
      if(color_selected<0||color_selected>=dither_config.palette_colors)
         color_selected = 0;
      uint32_t c = dither_config.palette[color_selected];
      HLH_gui_slider_set(gui.slider_color_red,color32_r(c),255,0,1);
      HLH_gui_slider_set(gui.slider_color_green,color32_g(c),255,0,1);
      HLH_gui_slider_set(gui.slider_color_blue,color32_b(c),255,0,1);
   }
   if(gui.slider_mapart_alpha!=NULL)
      HLH_gui_slider_set(gui.slider_mapart_alpha,gui_settings.mapart_reference_alpha,100,0,1);

   //Radios still trigger their click callbacks so dependent groups (e.g.
   //dither option panels) become visible/hidden correctly.
   HLH_gui_radiobutton_set(gui.sample_sample_mode[sample_mode],1,1);
   HLH_gui_radiobutton_set(gui.sample_scale_mode[scale_relative],1,1);
   HLH_gui_radiobutton_set(gui.dither_dither_mode[dither_config.dither_mode],1,1);
   HLH_gui_radiobutton_set(gui.dither_color_dist[dither_config.color_dist],1,1);
   HLH_gui_radiobutton_set(gui.palette_colors[color_selected],1,1);

   HLH_gui_checkbutton_set(gui.palette_kmeanspp,kmeanspp,1,1);
   HLH_gui_checkbutton_set(gui.cleanup_check,cleanup_enabled,1,1);
   HLH_gui_checkbutton_set(gui.cleanup_protect_check,cleanup_protect_details,1,1);

   gui_refresh_entries();
   gui_theme_refresh_entries();
}

static int64_t main_window_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_DRAGNDROP)
   {
      const char *path = dp;
      gui_set_input_path(path);
   }
   else if(msg == HLH_GUI_MSG_OPENFILE)
   {
      HLH_gui_open_file_msg *msg_ctx = dp;
      if(msg_ctx->ident == 0) // Load image
      {
         if(msg_ctx->file_list_size != 1)
         {
            return 0;
         }

         HLH_string_delete(&gui_settings.path_image_input);
         gui_settings.path_image_input = HLH_string_clone(
            HLH_path_base(HLH_string_from_cstring(msg_ctx->file_list[0])));
         HLH_string_delete(&gui.watch_path);
         gui.watch_path = HLH_string_clone_cstring(msg_ctx->file_list[0]);
         SDL_PathInfo path_info;
         if(SDL_GetPathInfo(msg_ctx->file_list[0], &path_info))
         {
            gui.watch_modtime = path_info.modify_time;
         }

         gui_set_input_path(msg_ctx->file_list[0]);
      }
      else if(msg_ctx->ident == 1) // Load preset
      {
         if(msg_ctx->file_list_size != 1)
         {
            return 0;
         }

         HLH_string_delete(&gui_settings.path_preset_input);
         gui_settings.path_preset_input = HLH_string_clone(
            HLH_path_base(HLH_string_from_cstring(msg_ctx->file_list[0])));
         gui_set_source_dir(&gui_settings.path_preset_dir,msg_ctx->file_list[0]);
         FILE *f = HLH_fopen(msg_ctx->file_list[0], "r");
         if(f!= NULL)
         {
            gui_load_preset(f);
            fclose(f);
         }
      }
      else if(msg_ctx->ident == 2) // Load palette
      {
         if(msg_ctx->file_list_size != 1)
         {
            return 0;
         }

         HLH_string_delete(&gui_settings.path_palette_input);
         gui_settings.path_palette_input = HLH_string_clone(
            HLH_path_base(HLH_string_from_cstring(msg_ctx->file_list[0])));
         gui_set_source_dir(&gui_settings.path_palette_dir,msg_ctx->file_list[0]);

         char cext[64];
         app_paths_normalize_extension(msg_ctx->file_list[0],cext,sizeof(cext));
         FILE *f = HLH_fopen(msg_ctx->file_list[0], "r");
         if(f!= NULL)
         {
            SLK_palette_load(f,dither_config.palette,&dither_config.palette_colors,cext);
            fclose(f);
            block_process = 1;
            color_selected = 0;
            HLH_gui_slider_set(gui.slider_color_count,dither_config.palette_colors-1,255,1,1);
            HLH_gui_slider_set(gui.slider_color_red,color32_r(dither_config.palette[color_selected]),255,1,1);
            HLH_gui_slider_set(gui.slider_color_green,color32_g(dither_config.palette[color_selected]),255,1,1);
            HLH_gui_slider_set(gui.slider_color_blue,color32_b(dither_config.palette[color_selected]),255,1,1);
            gui_update_color_hex();
            block_process = 0;
            gui_process(3);
         }
      }
   }
   else if(msg == HLH_GUI_MSG_SAVEFILE)
   {
      HLH_gui_open_file_msg *msg_ctx = dp;
      if(msg_ctx->ident == 0) // Save image
      {
          if(msg_ctx->file_list_size != 1)
          {
             return 0;
          }
         if(gui_output==NULL||gui_output32==NULL)
            return 0;

         HLH_string_delete(&gui_settings.path_image_output);
         gui_settings.path_image_output = HLH_string_clone(
            HLH_path_base(HLH_string_from_cstring(msg_ctx->file_list[0])));
         char cext[64];
         app_paths_normalize_extension(msg_ctx->file_list[0],cext,sizeof(cext));
         const char *path = msg_ctx->file_list[0];

         int save_ok = 1;
         if(strcmp(cext,"pcx")==0)
         {
            if(image8_save(gui_output, path, cext)!=0)
               save_ok = 0;
         }
         else if(strcmp(cext,"gif")==0)
         {
            int frame_count = gui_input_gif_frame_count;
            if(frame_count<1)
               frame_count = 1;
            uint8_t **gif_frames = calloc((size_t)frame_count,sizeof(*gif_frames));
            int *gif_delays = calloc((size_t)frame_count,sizeof(*gif_delays));
            uint8_t **gif_masks = calloc((size_t)frame_count,sizeof(*gif_masks));
            size_t frame_bytes = (size_t)gui_output->width*(size_t)gui_output->height;
            int gif_ok = (gif_frames!=NULL&&gif_delays!=NULL&&gif_masks!=NULL);

            //Frame 0 is whatever's currently in the live-preview output
            if(gif_ok)
            {
               gif_frames[0] = malloc(frame_bytes);
               gif_masks[0] = malloc(frame_bytes);
               if(gif_frames[0]==NULL||gif_masks[0]==NULL)
               {
                  gif_ok = 0;
               }
               else
               {
                  memcpy(gif_frames[0],gui_output->data,frame_bytes);
                  if(cache_tint!=NULL&&cache_tint->width==gui_output->width&&cache_tint->height==gui_output->height)
                     gui_fill_transparency_mask_from_image64(cache_tint,gif_masks[0],frame_bytes);
                  else
                     gui_fill_transparency_mask_from_image32(gui_output32,gif_masks[0],frame_bytes);
               }
            }
            if(gif_ok)
               gif_delays[0] = (frame_count>1&&gui_input_gif_delays_cs!=NULL)?gui_input_gif_delays_cs[0]:10;

            //Same target size gui_process() computes for the live preview
            int out_width,out_height;
            if(scale_relative)
            {
               out_width = gui_input->width/HLH_non_zero(size_relative_x);
               out_height = gui_input->height/HLH_non_zero(size_relative_y);
            }
            else
            {
               out_width = size_absolute_x;
               out_height = size_absolute_y;
            }

            for(int fidx = 1;fidx<frame_count&&gif_ok;fidx++)
            {
               if(gui_input_gif_frames==NULL||gui_input_gif_frames[fidx]==NULL)
               {
                  gif_ok = 0;
                  break;
               }
               Image64 *img64 = image32to64(gui_input_gif_frames[fidx]);
               if(img64==NULL)
               {
                  gif_ok = 0;
                  break;
               }
               image64_blur(img64,blur_amount);
               Image64 *sampled = image64_sample(img64,out_width,out_height,sample_mode,x_offset,y_offset);
               free(img64);
               if(sampled==NULL)
               {
                  gif_ok = 0;
                  break;
               }
               image64_sharpen(sampled,sharp_amount);
               image64_hscb(sampled,hue,saturation,contrast,brightness);
               image64_gamma(sampled,gamma);
               image64_tint(sampled,tint_red,tint_green,tint_blue);

               Image64 *cleanup_src = (cleanup_enabled&&cleanup_protect_details)?image64_dup(sampled):NULL;
               SLK_img8and32 foutput = image64_dither(sampled,&dither_config);
               gui_cleanup_output(&foutput,cleanup_src);
               free(cleanup_src);

               if(foutput.img8==NULL||foutput.img32==NULL||
                  foutput.img8->width!=gui_output->width||foutput.img8->height!=gui_output->height)
               {
                  free(sampled);
                  free(foutput.img8);
                  free(foutput.img32);
                  gif_ok = 0;
                  break;
               }

               gif_frames[fidx] = malloc(frame_bytes);
               gif_masks[fidx] = malloc(frame_bytes);
               if(gif_frames[fidx]==NULL||gif_masks[fidx]==NULL)
               {
                  free(sampled);
                  free(foutput.img8);
                  free(foutput.img32);
                  gif_ok = 0;
                  break;
               }
               memcpy(gif_frames[fidx],foutput.img8->data,frame_bytes);
               gui_fill_transparency_mask_from_image64(sampled,gif_masks[fidx],frame_bytes);
               gif_delays[fidx] = gui_input_gif_delays_cs!=NULL?gui_input_gif_delays_cs[fidx]:10;

               free(sampled);
               free(foutput.img8);
               free(foutput.img32);
            }

            save_ok = gif_ok;
            if(gif_ok)
            {
               uint32_t gif_palette[256];
               int gif_palette_colors = 0;
               int transparent_index = gui_gif_prepare_transparency(
                  gif_frames,gif_masks,frame_bytes,frame_count,
                  dither_config.palette,dither_config.palette_colors,
                  gif_palette,&gif_palette_colors);
               if(!SLK_gif_write(path,gui_output->width,gui_output->height,gif_palette,gif_palette_colors,gif_frames,frame_count,gif_delays,1,transparent_index))
                  save_ok = 0;
            }

            if(gif_frames!=NULL)
            {
               for(int fidx = 0;fidx<frame_count;fidx++)
                  free(gif_frames[fidx]);
            }
            free(gif_frames);
            if(gif_masks!=NULL)
            {
               for(int fidx = 0;fidx<frame_count;fidx++)
                  free(gif_masks[fidx]);
            }
            free(gif_masks);
            free(gif_delays);
         }
         else
         {
            FILE *fp = HLH_fopen(path, "wb");
            if(fp == NULL)
            {
               save_ok = 0;
            }
            else
            {
               HLH_gui_image_save(fp, gui_output32->data, gui_output32->width, gui_output32->height, cext[0]!='\0'?cext:"png");
               if(ferror(fp))
                  save_ok = 0;
               if(fclose(fp)!=0)
                  save_ok = 0;
            }
         }
         if(!save_ok)
            gui_report_save_error("image",path);
      }
      else if(msg_ctx->ident == 1) // Save preset
      {
         if(msg_ctx->file_list_size != 1)
         {
            return 0;
         }

         HLH_string_delete(&gui_settings.path_preset_output);
         gui_settings.path_preset_output = HLH_string_clone(
            HLH_path_base(HLH_string_from_cstring(msg_ctx->file_list[0])));

         FILE *f = HLH_fopen(msg_ctx->file_list[0], "w");
         if(f==NULL)
         {
            gui_report_save_error("preset",msg_ctx->file_list[0]);
            return 0;
         }

         HLH_json5_root *root = HLH_json_create_root();
         HLH_json_object_add_real(&root->root,HLH_string_lit("blur_amount"),blur_amount);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("sample_mode"),sample_mode);
         HLH_json_object_add_real(&root->root,HLH_string_lit("x_offset"),x_offset);
         HLH_json_object_add_real(&root->root,HLH_string_lit("y_offset"),y_offset);
         HLH_json_object_add_boolean(&root->root,HLH_string_lit("scale_relative"),scale_relative);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("size_relative_x"),size_relative_x);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("size_relative_y"),size_relative_y);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("size_absolute_x"),size_absolute_x);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("size_absolute_y"),size_absolute_y);
         HLH_json_object_add_real(&root->root,HLH_string_lit("sharp_amount"),sharp_amount);
         HLH_json_object_add_real(&root->root,HLH_string_lit("brightness"),brightness);
         HLH_json_object_add_real(&root->root,HLH_string_lit("contrast"),contrast);
         HLH_json_object_add_real(&root->root,HLH_string_lit("saturation"),saturation);
         HLH_json_object_add_real(&root->root,HLH_string_lit("hue"),hue);
         HLH_json_object_add_real(&root->root,HLH_string_lit("gamma"),gamma);
         HLH_json_object_add_boolean(&root->root,HLH_string_lit("kmeanspp"),kmeanspp);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_alpha_threshold"),dither_config.alpha_threshold);
         HLH_json_object_add_real(&root->root,HLH_string_lit("dither_dither_amount"),dither_config.dither_amount);
         HLH_json_object_add_real(&root->root,HLH_string_lit("dither_diffusion_strength"),dither_config.diffusion_strength);
         HLH_json_object_add_real(&root->root,HLH_string_lit("dither_flat_protection"),dither_config.flat_protection);
         HLH_json_object_add_real(&root->root,HLH_string_lit("dither_edge_protection"),dither_config.edge_protection);
         HLH_json_object_add_boolean(&root->root,HLH_string_lit("cleanup_enabled"),cleanup_enabled);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("cleanup_min_region"),cleanup_min_region);
         HLH_json_object_add_real(&root->root,HLH_string_lit("cleanup_strength"),cleanup_strength);
         HLH_json_object_add_boolean(&root->root,HLH_string_lit("cleanup_protect_details"),cleanup_protect_details);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_target_colors"),dither_config.target_colors);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_dither_mode"),dither_config.dither_mode);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_color_dist"),dither_config.color_dist);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("tint_red"),tint_red);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("tint_green"),tint_green);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("tint_blue"),tint_blue);
         HLH_json_object_add_integer(&root->root,HLH_string_lit("dither_palette_colors"),dither_config.palette_colors);
         HLH_json5 array = HLH_json_create_array();
         for(int i = 0;i<256;i++)
            HLH_json_array_add_integer(&array,dither_config.palette[i]);
         HLH_json_object_add_array(&root->root,HLH_string_lit("dither_palette"),array);

         HLH_json_write_file(f,&root->root);
         HLH_json_free(root);

         int save_ok = !ferror(f);
         if(fclose(f)!=0)
            save_ok = 0;
         if(!save_ok)
            gui_report_save_error("preset",msg_ctx->file_list[0]);
      }
      else if(msg_ctx->ident == 2) // Save palette
      {
         if(msg_ctx->file_list_size != 1)
         {
            return 0;
         }

         HLH_string_delete(&gui_settings.path_palette_output);
         gui_settings.path_palette_output = HLH_string_clone(
            HLH_path_base(HLH_string_from_cstring(msg_ctx->file_list[0])));

         char cext[64];
         app_paths_normalize_extension(msg_ctx->file_list[0],cext,sizeof(cext));

         FILE *f = HLH_fopen(msg_ctx->file_list[0], "w");
         if(f==NULL)
         {
            gui_report_save_error("palette",msg_ctx->file_list[0]);
            return 0;
         }
         SLK_palette_save(f,dither_config.palette,dither_config.palette_colors,cext);
         int save_ok = !ferror(f);
         if(fclose(f)!=0)
            save_ok = 0;
         if(!save_ok)
            gui_report_save_error("palette",msg_ctx->file_list[0]);
      }
   }

   return 0;
}

//Lua scripting
//-------------------------------------

//Runs the pipeline on an arbitrary in/out pair, independent of the live preview
static int gui_script_process(const char *path_in, const char *path_out)
{
   if(path_in==NULL||path_out==NULL||path_in[0]=='\0'||path_out[0]=='\0')
      return -1;

   char ext_in[64];
   app_paths_normalize_extension(path_in,ext_in,sizeof(ext_in));
   int in_is_gif = slk_ext_is(ext_in,"gif");

   Image32 **gif_in_frames = NULL;
   int *gif_in_delays_cs = NULL;
   int frame_count = 1;
   Image32 *img = NULL;
   SLK_img8and32 output = {NULL,NULL};
   Image64 *sampled = NULL;
   uint8_t *gif_mask0 = NULL;
   int ok = 1;

   if(in_is_gif)
   {
      if(!gui_gif_read_all_frames(path_in,&gif_in_frames,&frame_count,&gif_in_delays_cs))
         return -1;

      if(frame_count<1||gif_in_frames==NULL||gif_in_frames[0]==NULL)
      {
         ok = 0;
         goto cleanup;
      }
      img = image32_dup(gif_in_frames[0]);
   }
   else
   {
      FILE *f = HLH_fopen(path_in,"rb");
      if(f==NULL)
         return -1;

      int width,height;
      uint32_t *data = HLH_gui_image_load(f,&width,&height);
      fclose(f);
      if(data==NULL||width<=0||height<=0)
      {
         HLH_gui_image_free(data);
         return -1;
      }

      img = malloc(sizeof(*img)+sizeof(*img->data)*(size_t)width*(size_t)height);
      if(img==NULL)
      {
         HLH_gui_image_free(data);
         return -1;
      }
      img->width = width;
      img->height = height;
      memcpy(img->data,data,sizeof(*img->data)*(size_t)width*(size_t)height);
      HLH_gui_image_free(data);
   }

   if(img==NULL||img->width<=0||img->height<=0)
   {
      ok = 0;
      goto cleanup;
   }

   int width,height;
   if(scale_relative)
   {
      width = img->width/HLH_non_zero(size_relative_x);
      height = img->height/HLH_non_zero(size_relative_y);
   }
   else
   {
      width = size_absolute_x;
      height = size_absolute_y;
   }
   if(!slk_image_dimensions_valid(width,height))
   {
      ok = 0;
      goto cleanup;
   }

   char ext_out[64];
   app_paths_normalize_extension(path_out,ext_out,sizeof(ext_out));
   int out_is_gif = slk_ext_is(ext_out,"gif");

   Image64 *img64 = image32to64(img);
   free(img);
   img = NULL;
   if(img64==NULL)
   {
      ok = 0;
      goto cleanup;
   }
   image64_blur(img64,blur_amount);
   sampled = image64_sample(img64,width,height,sample_mode,x_offset,y_offset);
   free(img64);
   if(sampled==NULL)
   {
      ok = 0;
      goto cleanup;
   }
   image64_sharpen(sampled,sharp_amount);
   image64_hscb(sampled,hue,saturation,contrast,brightness);
   image64_gamma(sampled,gamma);
   image64_tint(sampled,tint_red,tint_green,tint_blue);

   Image64 *cleanup_src = (cleanup_enabled&&cleanup_protect_details)?image64_dup(sampled):NULL;
   output = image64_dither(sampled,&dither_config);
   gui_cleanup_output(&output,cleanup_src);
   free(cleanup_src);

   if(output.img8==NULL||output.img32==NULL||
      output.img8->width<=0||output.img8->height<=0||
      output.img32->width<=0||output.img32->height<=0||
      output.img8->width!=width||output.img8->height!=height||
      output.img32->width!=width||output.img32->height!=height)
   {
      free(sampled);
      sampled = NULL;
      ok = 0;
      goto cleanup;
   }

   size_t frame_bytes = (size_t)output.img8->width*(size_t)output.img8->height;
   if(out_is_gif)
   {
      gif_mask0 = malloc(frame_bytes);
      if(gif_mask0==NULL)
      {
         free(sampled);
         sampled = NULL;
         ok = 0;
         goto cleanup;
      }
      gui_fill_transparency_mask_from_image64(sampled,gif_mask0,frame_bytes);
   }
   free(sampled);
   sampled = NULL;

   if(out_is_gif||frame_count>1)
   {
      uint8_t **gif_out_frames = calloc((size_t)frame_count,sizeof(*gif_out_frames));
      int *gif_out_delays = calloc((size_t)frame_count,sizeof(*gif_out_delays));
      uint8_t **gif_out_masks = out_is_gif?calloc((size_t)frame_count,sizeof(*gif_out_masks)):NULL;
      if(gif_out_frames==NULL||gif_out_delays==NULL||(out_is_gif&&gif_out_masks==NULL))
         ok = 0;

      if(ok)
      {
         gif_out_frames[0] = malloc(frame_bytes);
         if(gif_out_masks!=NULL)
         {
            gif_out_masks[0] = gif_mask0;
            gif_mask0 = NULL;
         }
         if(gif_out_frames[0]==NULL||(gif_out_masks!=NULL&&gif_out_masks[0]==NULL))
         {
            ok = 0;
         }
         else
         {
            memcpy(gif_out_frames[0],output.img8->data,frame_bytes);
            gif_out_delays[0] = (frame_count>1&&gif_in_delays_cs!=NULL)?gif_in_delays_cs[0]:10;
         }

         for(int fidx = 1;fidx<frame_count&&ok;fidx++)
         {
            if(gif_in_frames==NULL||gif_in_frames[fidx]==NULL)
            {
               ok = 0;
               break;
            }
            Image64 *fimg64 = image32to64(gif_in_frames[fidx]);
            if(fimg64==NULL)
            {
               ok = 0;
               break;
            }
            image64_blur(fimg64,blur_amount);
            Image64 *fsampled = image64_sample(fimg64,width,height,sample_mode,x_offset,y_offset);
            free(fimg64);
            if(fsampled==NULL)
            {
               ok = 0;
               break;
            }
            image64_sharpen(fsampled,sharp_amount);
            image64_hscb(fsampled,hue,saturation,contrast,brightness);
            image64_gamma(fsampled,gamma);
            image64_tint(fsampled,tint_red,tint_green,tint_blue);

            Image64 *frame_cleanup_src = (cleanup_enabled&&cleanup_protect_details)?image64_dup(fsampled):NULL;
            SLK_img8and32 foutput = image64_dither(fsampled,&dither_config);
            gui_cleanup_output(&foutput,frame_cleanup_src);
            free(frame_cleanup_src);

            if(foutput.img8==NULL||foutput.img32==NULL||
               foutput.img8->width!=(int)output.img8->width||
               foutput.img8->height!=(int)output.img8->height||
               (size_t)foutput.img8->width*(size_t)foutput.img8->height!=frame_bytes)
            {
               free(fsampled);
               free(foutput.img8);
               free(foutput.img32);
               ok = 0;
               break;
            }

            gif_out_frames[fidx] = malloc(frame_bytes);
            if(gif_out_masks!=NULL)
               gif_out_masks[fidx] = malloc(frame_bytes);
            if(gif_out_frames[fidx]==NULL||(gif_out_masks!=NULL&&gif_out_masks[fidx]==NULL))
            {
               free(fsampled);
               free(foutput.img8);
               free(foutput.img32);
               ok = 0;
               break;
            }
            memcpy(gif_out_frames[fidx],foutput.img8->data,frame_bytes);
            if(gif_out_masks!=NULL)
               gui_fill_transparency_mask_from_image64(fsampled,gif_out_masks[fidx],frame_bytes);
            gif_out_delays[fidx] = gif_in_delays_cs!=NULL?gif_in_delays_cs[fidx]:10;

            free(fsampled);
            free(foutput.img8);
            free(foutput.img32);
         }

         if(ok&&out_is_gif)
         {
            uint32_t gif_palette[256];
            int gif_palette_colors = 0;
            int transparent_index = gui_gif_prepare_transparency(
               gif_out_frames,gif_out_masks,frame_bytes,frame_count,
               dither_config.palette,dither_config.palette_colors,
               gif_palette,&gif_palette_colors);
            ok = SLK_gif_write(path_out,width,height,gif_palette,gif_palette_colors,gif_out_frames,frame_count,gif_out_delays,1,transparent_index)?1:0;
         }
      }

      if(gif_out_frames!=NULL)
      {
         for(int fidx = 0;fidx<frame_count;fidx++)
            free(gif_out_frames[fidx]);
      }
      free(gif_out_frames);
      if(gif_out_masks!=NULL)
      {
         for(int fidx = 0;fidx<frame_count;fidx++)
            free(gif_out_masks[fidx]);
      }
      free(gif_out_masks);
      free(gif_out_delays);
   }
   free(gif_mask0);
   gif_mask0 = NULL;

   if(!out_is_gif&&ok)
   {
      if(strcmp(ext_out,"pcx")==0)
      {
         if(image8_save(output.img8,path_out,ext_out)!=0)
            ok = 0;
      }
      else
      {
         FILE *fp = HLH_fopen(path_out,"wb");
         if(fp!=NULL)
         {
            HLH_gui_image_save(fp,output.img32->data,output.img32->width,output.img32->height,ext_out[0]!='\0'?ext_out:"png");
            if(ferror(fp))
               ok = 0;
            if(fclose(fp)!=0)
               ok = 0;
         }
         else
         {
            ok = 0;
         }
      }
   }

cleanup:
   free(img);
   free(sampled);
   free(gif_mask0);
   free(output.img8);
   free(output.img32);
   if(gif_in_frames!=NULL)
   {
      for(int fidx = 0;fidx<frame_count;fidx++)
         free(gif_in_frames[fidx]);
      free(gif_in_frames);
   }
   free(gif_in_delays_cs);

   return ok?0:-1;
}

//Captures a script's print() output for the Script window (no console in the GUI)
static char script_output[8192] = {0};

static void script_output_append(const char *s)
{
   size_t used = strlen(script_output);
   size_t room = sizeof(script_output)-used-1;
   if(room==0)
      return;
   strncat(script_output,s,room);
}

static int lua_img2pixel_process(lua_State *L)
{
   const char *in = luaL_checkstring(L,1);
   const char *out = luaL_checkstring(L,2);
   lua_pushboolean(L,gui_script_process(in,out)==0);
   return 1;
}

static int lua_img2pixel_load_preset(lua_State *L)
{
   const char *path = luaL_checkstring(L,1);
   FILE *f = HLH_fopen(path,"r");
   if(f==NULL)
   {
      lua_pushboolean(L,0);
      return 1;
   }
   gui_load_preset(f);
   fclose(f);
   lua_pushboolean(L,1);
   return 1;
}

static int lua_img2pixel_get_palette_color(lua_State *L)
{
   lua_Integer index = luaL_checkinteger(L,1);
   if(index<0||index>=256)
      return luaL_error(L,"palette index out of range (0-255): %d",(int)index);
   lua_pushinteger(L,(lua_Integer)(dither_config.palette[index]&0xffffff));
   return 1;
}

static int lua_img2pixel_set_palette_color(lua_State *L)
{
   lua_Integer index = luaL_checkinteger(L,1);
   lua_Integer rgb = luaL_checkinteger(L,2);
   if(index<0||index>=256)
      return luaL_error(L,"palette index out of range (0-255): %d",(int)index);
   dither_config.palette[index] = 0xff000000u|((uint32_t)rgb&0xffffff);
   return 0;
}

static int lua_img2pixel_print(lua_State *L)
{
   int n = lua_gettop(L);
   for(int i = 1;i<=n;i++)
   {
      if(i>1)
         script_output_append("\t");
      script_output_append(luaL_tolstring(L,i,NULL));
      lua_pop(L,1);
   }
   script_output_append("\n");
   return 0;
}

typedef enum
{
   LUA_FIELD_FLOAT,
   LUA_FIELD_INT,
   LUA_FIELD_BOOL,
   LUA_FIELD_U8,
}Lua_field_type;

typedef struct
{
   const char *name;
   void *ptr;
   Lua_field_type type;
}Lua_field;

static Lua_field lua_fields[] =
{
   {"blur_amount",&blur_amount,LUA_FIELD_FLOAT},
   {"sample_mode",&sample_mode,LUA_FIELD_INT},
   {"x_offset",&x_offset,LUA_FIELD_FLOAT},
   {"y_offset",&y_offset,LUA_FIELD_FLOAT},
   {"scale_relative",&scale_relative,LUA_FIELD_BOOL},
   {"size_relative_x",&size_relative_x,LUA_FIELD_INT},
   {"size_relative_y",&size_relative_y,LUA_FIELD_INT},
   {"size_absolute_x",&size_absolute_x,LUA_FIELD_INT},
   {"size_absolute_y",&size_absolute_y,LUA_FIELD_INT},
   {"sharp_amount",&sharp_amount,LUA_FIELD_FLOAT},
   {"brightness",&brightness,LUA_FIELD_FLOAT},
   {"contrast",&contrast,LUA_FIELD_FLOAT},
   {"saturation",&saturation,LUA_FIELD_FLOAT},
   {"hue",&hue,LUA_FIELD_FLOAT},
   {"gamma",&gamma,LUA_FIELD_FLOAT},
   {"kmeanspp",&kmeanspp,LUA_FIELD_BOOL},
   {"tint_red",&tint_red,LUA_FIELD_U8},
   {"tint_green",&tint_green,LUA_FIELD_U8},
   {"tint_blue",&tint_blue,LUA_FIELD_U8},
   {"dither_alpha_threshold",&dither_config.alpha_threshold,LUA_FIELD_INT},
   {"dither_amount",&dither_config.dither_amount,LUA_FIELD_FLOAT},
   {"diffusion_strength",&dither_config.diffusion_strength,LUA_FIELD_FLOAT},
   {"flat_protection",&dither_config.flat_protection,LUA_FIELD_FLOAT},
   {"edge_protection",&dither_config.edge_protection,LUA_FIELD_FLOAT},
   {"cleanup_enabled",&cleanup_enabled,LUA_FIELD_BOOL},
   {"cleanup_min_region",&cleanup_min_region,LUA_FIELD_INT},
   {"cleanup_strength",&cleanup_strength,LUA_FIELD_FLOAT},
   {"cleanup_protect_details",&cleanup_protect_details,LUA_FIELD_BOOL},
   {"target_colors",&dither_config.target_colors,LUA_FIELD_INT},
   {"dither_mode",&dither_config.dither_mode,LUA_FIELD_INT},
   {"color_dist",&dither_config.color_dist,LUA_FIELD_INT},
   {"palette_colors",&dither_config.palette_colors,LUA_FIELD_INT},
};
#define LUA_FIELD_COUNT (sizeof(lua_fields)/sizeof(lua_fields[0]))

static Lua_field *lua_field_find(const char *name)
{
   for(size_t i = 0;i<LUA_FIELD_COUNT;i++)
      if(strcmp(lua_fields[i].name,name)==0)
         return &lua_fields[i];
   return NULL;
}

static int lua_img2pixel_index(lua_State *L)
{
   const char *key = luaL_checkstring(L,2);
   Lua_field *field = lua_field_find(key);
   if(field==NULL)
   {
      lua_pushnil(L);
      return 1;
   }

   switch(field->type)
   {
   case LUA_FIELD_FLOAT: lua_pushnumber(L,(double)(*(float *)field->ptr)); break;
   case LUA_FIELD_INT: lua_pushinteger(L,*(int *)field->ptr); break;
   case LUA_FIELD_BOOL: lua_pushboolean(L,*(int *)field->ptr); break;
   case LUA_FIELD_U8: lua_pushinteger(L,*(uint8_t *)field->ptr); break;
   }

   return 1;
}

static int lua_img2pixel_newindex(lua_State *L)
{
   const char *key = luaL_checkstring(L,2);
   Lua_field *field = lua_field_find(key);
   if(field==NULL)
      return luaL_error(L,"img2pixel has no setting named '%s'",key);

   switch(field->type)
   {
   case LUA_FIELD_FLOAT: *(float *)field->ptr = (float)luaL_checknumber(L,3); break;
   case LUA_FIELD_INT:
   {
      lua_Integer value = luaL_checkinteger(L,3);
      if(strcmp(key,"sample_mode")==0)
      {
         if(value<0||value>SLK_SAMPLE_AREA)
            return luaL_error(L,"sample_mode out of range (0-%d): %d",SLK_SAMPLE_AREA,(int)value);
      }
      else if(strcmp(key,"dither_mode")==0)
      {
         if(value<SLK_DITHER_NONE||value>SLK_DITHER_ATKINSON)
            return luaL_error(L,"dither_mode out of range (%d-%d): %d",SLK_DITHER_NONE,SLK_DITHER_ATKINSON,(int)value);
      }
      else if(strcmp(key,"color_dist")==0)
      {
         if(value<SLK_RGB_EUCLIDIAN||value>SLK_CAM16_UCS)
            return luaL_error(L,"color_dist out of range (%d-%d): %d",SLK_RGB_EUCLIDIAN,SLK_CAM16_UCS,(int)value);
      }
      else if(strcmp(key,"palette_colors")==0||strcmp(key,"target_colors")==0)
      {
         if(value<1)
            value = 1;
         if(value>256)
            value = 256;
      }
      *(int *)field->ptr = (int)value;
      break;
   }
   case LUA_FIELD_BOOL: *(int *)field->ptr = lua_toboolean(L,3); break;
   case LUA_FIELD_U8: *(uint8_t *)field->ptr = (uint8_t)luaL_checkinteger(L,3); break;
   }

   return 0;
}

static void lua_push_dither_enum_table(lua_State *L)
{
   lua_newtable(L);
#define ENUMVAL(name,value) lua_pushinteger(L,value); lua_setfield(L,-2,name)
   ENUMVAL("NONE",SLK_DITHER_NONE);
   ENUMVAL("BAYER8X8",SLK_DITHER_BAYER8X8);
   ENUMVAL("BAYER4X4",SLK_DITHER_BAYER4X4);
   ENUMVAL("BAYER2X2",SLK_DITHER_BAYER2X2);
   ENUMVAL("CLUSTER8X8",SLK_DITHER_CLUSTER8X8);
   ENUMVAL("CLUSTER4X4",SLK_DITHER_CLUSTER4X4);
   ENUMVAL("FLOYD",SLK_DITHER_FLOYD);
   ENUMVAL("FLOYD2",SLK_DITHER_FLOYD2);
   ENUMVAL("MEDIAN_CUT",SLK_DITHER_MEDIAN_CUT);
   ENUMVAL("BAYER5X5",SLK_DITHER_BAYER5X5);
   ENUMVAL("BAYER3X3",SLK_DITHER_BAYER3X3);
   ENUMVAL("STUCKI",SLK_DITHER_STUCKI);
   ENUMVAL("BURKES",SLK_DITHER_BURKES);
   ENUMVAL("SIERRA",SLK_DITHER_SIERRA);
   ENUMVAL("SIERRA_TWOROW",SLK_DITHER_SIERRA_TWOROW);
   ENUMVAL("SIERRA_LITE",SLK_DITHER_SIERRA_LITE);
   ENUMVAL("PICOCAD",SLK_DITHER_PICOCAD);
   ENUMVAL("ATKINSON",SLK_DITHER_ATKINSON);
#undef ENUMVAL
}

static void lua_push_colordist_enum_table(lua_State *L)
{
   lua_newtable(L);
#define ENUMVAL(name,value) lua_pushinteger(L,value); lua_setfield(L,-2,name)
   ENUMVAL("RGB_EUCLIDIAN",SLK_RGB_EUCLIDIAN);
   ENUMVAL("RGB_WEIGHTED",SLK_RGB_WEIGHTED);
   ENUMVAL("RGB_REDMEAN",SLK_RGB_REDMEAN);
   ENUMVAL("LAB_CIE76",SLK_LAB_CIE76);
   ENUMVAL("LAB_CIE94",SLK_LAB_CIE94);
   ENUMVAL("LAB_CIEDE2000",SLK_LAB_CIEDE2000);
   ENUMVAL("OKLAB",SLK_OKLAB);
   ENUMVAL("OKLCH",SLK_OKLCH);
   ENUMVAL("CMC",SLK_CMC);
   ENUMVAL("CIE_LCH",SLK_CIE_LCH);
   ENUMVAL("CAM16_UCS",SLK_CAM16_UCS);
#undef ENUMVAL
}

//Runs a script and returns 1 on success, 0 on failure - either way,
//script_output[] holds whatever the script print()ed, plus an error
//message on failure, for the Script window to display.
static int gui_run_script(const char *path)
{
   script_output[0] = '\0';

   lua_State *L = luaL_newstate();
   if(L==NULL)
   {
      script_output_append("Failed to create Lua state (out of memory)\n");
      return 0;
   }
   luaL_openlibs(L);

   lua_newtable(L);

   lua_pushcfunction(L,lua_img2pixel_process);
   lua_setfield(L,-2,"process");
   lua_pushcfunction(L,lua_img2pixel_load_preset);
   lua_setfield(L,-2,"load_preset");
   lua_pushcfunction(L,lua_img2pixel_get_palette_color);
   lua_setfield(L,-2,"get_palette_color");
   lua_pushcfunction(L,lua_img2pixel_set_palette_color);
   lua_setfield(L,-2,"set_palette_color");

   lua_push_dither_enum_table(L);
   lua_setfield(L,-2,"DITHER");
   lua_push_colordist_enum_table(L);
   lua_setfield(L,-2,"COLORDIST");

   lua_newtable(L);
   lua_pushcfunction(L,lua_img2pixel_index);
   lua_setfield(L,-2,"__index");
   lua_pushcfunction(L,lua_img2pixel_newindex);
   lua_setfield(L,-2,"__newindex");
   lua_setmetatable(L,-2);

   lua_setglobal(L,"img2pixel");

   lua_register(L,"print",lua_img2pixel_print);

   int ok = 1;
   if(luaL_dofile(L,path)!=LUA_OK)
   {
      script_output_append("Error: ");
      script_output_append(lua_tostring(L,-1));
      script_output_append("\n");
      ok = 0;
   }

   lua_close(L);

   //Reflect any settings the script changed in the main window's widgets
   block_process = 1;
   gui_refresh_settings_widgets();
   block_process = 0;
   gui_process(0);

   return ok;
}
//-------------------------------------

static void script_output_display(void)
{
   char buf[8192];
   strncpy(buf,script_output,sizeof(buf)-1);
   buf[sizeof(buf)-1] = '\0';

   int line = 0;
   char *saveptr = NULL;
   char *tok = strtok_r(buf,"\n",&saveptr);
   while(tok!=NULL&&line<SCRIPT_OUTPUT_LINES)
   {
      char trimmed[80];
      strncpy(trimmed,tok,sizeof(trimmed)-1);
      trimmed[sizeof(trimmed)-1] = '\0';
      HLH_gui_label_set(script_output_lines[line],trimmed);
      line++;
      tok = strtok_r(NULL,"\n",&saveptr);
   }
   for(;line<SCRIPT_OUTPUT_LINES;line++)
      HLH_gui_label_set(script_output_lines[line],"");
}

static int64_t button_script_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_CLICK)
   {
      //Select script
      if(e->usr==0)
      {
         HLH_gui_file_filter filters[] = {{"Lua script", "lua"}};
         HLH_gui_open_file_dialog(e->window, 0, 1, filters, gui_settings.path_script, false);
         gui.dialog_open = true;
         /*
         const char *path = script_load_select();
         if(path!=NULL)
         {
            strncpy(script_selected_path,path,sizeof(script_selected_path)-1);
            script_selected_path[sizeof(script_selected_path)-1] = '\0';
            HLH_gui_label_set(script_path_label,script_selected_path);
            HLH_gui_element_redraw((HLH_gui_element *)script_path_label);
         }
         */
      }
      //Run
      else if(e->usr==1)
      {
         if(script_selected_path[0]!='\0')
         {
            gui_run_script(script_selected_path);
            script_output_display();
            HLH_gui_element_layout(&e->window->e,e->window->e.bounds);
            HLH_gui_element_redraw(&e->window->e);
         }
      }
       //Exit
       else if(e->usr==2)
       {
          HLH_gui_window_close(e->window);
       }
    }

   return 0;
}

static void ui_construct_script(void)
{
   script_selected_path[0] = '\0';
   script_output[0] = '\0';

   HLH_gui_window *win = HLH_gui_window_create("Run Lua script",560,420,NULL);
   win->e.msg_usr = script_window_msg;
   HLH_gui_window_block(window_root,win);
   HLH_gui_group *group_root = HLH_gui_group_create(&win->e,(HLH_gui_flags){.fill_x = true, .fill_y = true});
   HLH_gui_button *b = NULL;

   {
      HLH_gui_group *group = HLH_gui_group_create(&group_root->e,
                                (HLH_gui_flags){.fill_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL});
      b = HLH_gui_button_create(&group->e,(HLH_gui_flags){},"Select...",NULL);
      b->e.usr = 0;
      b->e.msg_usr = button_script_msg;
      script_path_label = HLH_gui_label_create(&group->e,(HLH_gui_flags){.fill_x = true},"(no script selected)");
   }
   {
      HLH_gui_group *group = HLH_gui_group_create(&group_root->e,
                                (HLH_gui_flags){.fill_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL});
      b = HLH_gui_button_create(&group->e,(HLH_gui_flags){},"Run",NULL);
      b->e.usr = 1;
      b->e.msg_usr = button_script_msg;
      b = HLH_gui_button_create(&group->e,(HLH_gui_flags){},"Exit",NULL);
      b->e.usr = 2;
      b->e.msg_usr = button_script_msg;
   }

   HLH_gui_separator_create(&group_root->e,(HLH_gui_flags){.fill_x = true},0);
   HLH_gui_label_create(&group_root->e,(HLH_gui_flags){},"Output:");
   {
      HLH_gui_group *group = HLH_gui_group_create(&group_root->e,(HLH_gui_flags){.fill_x = true});
      for(int i = 0;i<SCRIPT_OUTPUT_LINES;i++)
         script_output_lines[i] = HLH_gui_label_create(&group->e,(HLH_gui_flags){.fill_x = true},"");
   }
}

static int64_t script_window_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg == HLH_GUI_MSG_OPENFILE)
   {
      HLH_gui_open_file_msg *msg_ctx = dp;
      if(msg_ctx->ident == 0) // Script file
      {
         if(msg_ctx->file_list_size != 1)
         {
            return 0;
         }

         HLH_string_delete(&gui_settings.path_script);
         gui_settings.path_script = HLH_string_clone(
            HLH_path_directory(HLH_string_from_cstring(msg_ctx->file_list[0])));
         strncpy(script_selected_path,msg_ctx->file_list[0],sizeof(script_selected_path)-1);
         script_selected_path[sizeof(script_selected_path)-1] = '\0';
         HLH_gui_label_set(script_path_label,script_selected_path);
         HLH_gui_element_redraw((HLH_gui_element *)script_path_label);
      }
   }

   return 0;
}

static void ui_construct_batch()
{
   batch_type = 0;
   //batch_input[0] = '\0';
   //batch_output[0] = '\0';

   HLH_gui_window *win = HLH_gui_window_create("Batch processing", 500, 100, NULL);
   win->e.msg_usr = batch_window_msg;
   HLH_gui_window_block(window_root, win);
   HLH_gui_group *group_root = HLH_gui_group_create(&win->e,
                                  (HLH_gui_flags){.fill_x  =true, .fill_y = true});
   HLH_gui_group_create(&group_root->e, (HLH_gui_flags){.fill_x  =true, .fill_y = true});
   HLH_gui_button *b = NULL;

   {
      HLH_gui_group *group = HLH_gui_group_create(&group_root->e,(HLH_gui_flags){.fill_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL});

      HLH_gui_group *group_type = HLH_gui_group_create(&group->e.window->e,
                                     (HLH_gui_flags){.no_parent = true, .overlay = true, .style = 1});
      HLH_gui_radiobutton *r = NULL;
      HLH_gui_radiobutton *first = NULL;
      r = HLH_gui_radiobutton_create(&group_type->e,(HLH_gui_flags){.fill_x = true, .style = 1},"png",NULL);
      first = r;
      r->e.usr = 0;
      r->e.msg_usr = radiobutton_batch_msg;
      r = HLH_gui_radiobutton_create(&group_type->e,(HLH_gui_flags){.fill_x = true, .style = 1},"pcx",NULL);
      r->e.usr = 1;
      r->e.msg_usr = radiobutton_batch_msg;
      const char *bar_type[1] = {"png  \x1f"};
      gui_bar_type = HLH_gui_menubar_create(&group->e,(HLH_gui_flags){.layout = HLH_GUI_LAYOUT_HORIZONTAL},
                                            (HLH_gui_flags){.layout = HLH_GUI_LAYOUT_HORIZONTAL},bar_type,(HLH_gui_element **)&group_type,1,NULL);
      HLH_gui_radiobutton_set(first,1,1);

      batch_progress = HLH_gui_label_create(&group->e, (HLH_gui_flags){.fill_x = true, .style = 1}, "Progress    0/   0");
   }
   {
      HLH_gui_group *group = HLH_gui_group_create(&group_root->e,
                                (HLH_gui_flags){.fill_x = true,.layout = HLH_GUI_LAYOUT_HORIZONTAL});
      b = HLH_gui_button_create(&group->e,(HLH_gui_flags){},"Input ",NULL);
      b->e.usr = 0;
      b->e.msg_usr = button_batch_msg;
      char *batch_input = HLH_string_clone_to_cstring(gui_settings.path_batch_input);
      gui.label_batch_input = HLH_gui_label_create(&group->e, (HLH_gui_flags){.fill_x = true, .style = 1}, batch_input);
      free(batch_input);
   }
   {
      HLH_gui_group *group = HLH_gui_group_create(&group_root->e,
                                (HLH_gui_flags){.fill_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL});
      b = HLH_gui_button_create(&group->e,(HLH_gui_flags){},"Output",NULL);
      b->e.usr = 1;
      b->e.msg_usr = button_batch_msg;
      char *batch_output = HLH_string_clone_to_cstring(gui_settings.path_batch_output);
      gui.label_batch_output = HLH_gui_label_create(&group->e, (HLH_gui_flags){.fill_x = true, .style = 1}, batch_output);
      free(batch_output);
   }
   {
      HLH_gui_group *group = HLH_gui_group_create(&group_root->e,(HLH_gui_flags){.center_x = true, .layout = HLH_GUI_LAYOUT_HORIZONTAL});
      b = HLH_gui_button_create(&group->e,(HLH_gui_flags){},"Exit",NULL);
      b->e.usr = 2;
      b->e.msg_usr = button_batch_msg;
      HLH_gui_label_create(&group->e, (HLH_gui_flags){}, "     ");
      b = HLH_gui_button_create(&group->e,(HLH_gui_flags){},"Run ",NULL);
      b->e.usr = 3;
      b->e.msg_usr = button_batch_msg;
   }
}

static int64_t batch_window_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg == HLH_GUI_MSG_OPENFOLDER)
   {
      HLH_gui_open_folder_msg *msg_ctx = dp;
      if(msg_ctx->ident == 0) // Input directory
      {
         if(msg_ctx->folder_list_size != 1)
         {
            return 0;
         }

         HLH_string_delete(&gui_settings.path_batch_input);
         gui_settings.path_batch_input = HLH_string_clone(
            HLH_path_directory(HLH_string_from_cstring(msg_ctx->folder_list[0])));
         char *batch_input = HLH_string_clone_to_cstring(gui_settings.path_batch_input);
         HLH_gui_label_set(gui.label_batch_input, batch_input);
         free(batch_input);
         HLH_gui_element_redraw(&gui.label_batch_input->e);
      }
      else if(msg_ctx->ident == 1) // Output directory
      {
         if(msg_ctx->folder_list_size != 1)
         {
            return 0;
         }

         HLH_string_delete(&gui_settings.path_batch_output);
         gui_settings.path_batch_output = HLH_string_clone(
            HLH_path_directory(HLH_string_from_cstring(msg_ctx->folder_list[0])));
         char *batch_output = HLH_string_clone_to_cstring(gui_settings.path_batch_output);
         HLH_gui_label_set(gui.label_batch_output,batch_output);
         free(batch_output);
         HLH_gui_element_redraw(&gui.label_batch_output->e);
      }
   }

   return 0;
}

static int64_t menu_tools_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_menubutton *m = (HLH_gui_menubutton *)e;

   if(msg==HLH_GUI_MSG_CLICK_MENU)
   {
      //Batch
      if(m->index==0)
      {
         ui_construct_batch();
      }
      //Run script...
      else if(m->index==1)
      {
         ui_construct_script();
      }
   }

   return 0;
}

static int64_t radiobutton_batch_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   HLH_gui_radiobutton *r = (HLH_gui_radiobutton *)e;

   if(msg==HLH_GUI_MSG_CLICK)
   {
      if(di)
      {
         batch_type = r->e.usr;
         char tmp[256];
         snprintf(tmp,256,"%s  \x1f",r->text);
         HLH_gui_menubar_label_set(gui_bar_type,tmp,0);
      }
   }

   return 0;
}

static int64_t button_batch_msg(HLH_gui_element *e, HLH_gui_msg msg, int64_t di, void *dp)
{
   if(msg==HLH_GUI_MSG_CLICK)
   {
      //Input select
      if(e->usr==0)
      {
         HLH_gui_open_folder_dialog(e->window, 0, gui_settings.path_batch_input, false);
      }
      //Output select
      else if(e->usr==1)
      {
         HLH_gui_open_folder_dialog(e->window, 1, gui_settings.path_batch_output, false);
      }
      //Exit
      else if(e->usr==2)
      {
         HLH_gui_window_close(e->window);
      }
      //Run
      else if(e->usr==3)
      {
         char *batch_input = HLH_string_clone_to_cstring(gui_settings.path_batch_input);
         char *batch_output = HLH_string_clone_to_cstring(gui_settings.path_batch_output);
         if(batch_input==NULL||batch_output==NULL||batch_input[0]=='\0'||batch_output[0]=='\0')
         {
            free(batch_input);
            free(batch_output);
            return 0;
         }

         int files = 0;
         cf_dir_t dir;
         if(!cf_dir_open(&dir,batch_input))
         {
            free(batch_input);
            free(batch_output);
            return 0;
         }
         while (dir.has_next)
         {
            cf_file_t file;
            int read = cf_read_file(&dir, &file);

            if(read&&!file.is_dir&&strcmp(file.name,".")!=0&&strcmp(file.name,"..")!=0)
               files++;

            cf_dir_next(&dir);
         }
         cf_dir_close(&dir);

         int current = 0;
         if(cf_dir_open(&dir,batch_input))
         {
            while (dir.has_next)
            {
               cf_file_t file;
               int read = cf_read_file(&dir, &file);

               if(!read||file.is_dir||strcmp(file.name,".")==0||strcmp(file.name,"..")==0)
               {
                  cf_dir_next(&dir);
                  continue;
               }

               Image32 *img = NULL;
               char tmp[1028];
               int tmp_len = snprintf(tmp,sizeof(tmp),"%s/%s",batch_input,file.name);
               if(tmp_len>0&&(size_t)tmp_len<sizeof(tmp))
               {
                  FILE *f = HLH_fopen(tmp,"rb");
                  if(f!=NULL)
                  {
                     int width,height;
                     uint32_t *data = HLH_gui_image_load(f,&width,&height);
                     if(data!=NULL&&width>0&&height>0)
                     {
                        img = malloc(sizeof(*img)+sizeof(*img->data)*(size_t)width*(size_t)height);
                        if(img!=NULL)
                        {
                           img->width = width;
                           img->height = height;
                           memcpy(img->data,data,sizeof(*img->data)*(size_t)width*(size_t)height);
                        }
                     }
                     HLH_gui_image_free(data);
                     fclose(f);
                  }
               }

               if(img!=NULL)
               {
                  Image64 *img64 = image32to64(img);
                  free(img);
                  if(img64!=NULL)
                  {
                     image64_blur(img64,blur_amount);

                     int width = 0;
                     int height = 0;
                     if(scale_relative)
                     {
                        width = img64->width/HLH_non_zero(size_relative_x);
                        height = img64->height/HLH_non_zero(size_relative_y);
                     }
                     else
                     {
                        width = size_absolute_x;
                        height = size_absolute_y;
                     }

                     if(!slk_image_dimensions_valid(width,height))
                     {
                        free(img64);
                     }
                     else
                     {
                        Image64 *sample64 = image64_sample(img64,width,height,sample_mode,x_offset,y_offset);
                        free(img64);

                        if(sample64!=NULL)
                        {
                           image64_sharpen(sample64,sharp_amount);
                           image64_hscb(sample64,hue,saturation,contrast,brightness);
                           image64_gamma(sample64,gamma);
                           image64_tint(sample64,tint_red,tint_green,tint_blue);
                           Image64 *cleanup_src = (cleanup_enabled&&cleanup_protect_details)?image64_dup(sample64):NULL;
                           SLK_img8and32 output = image64_dither(sample64,&dither_config);
                           gui_cleanup_output(&output,cleanup_src);
                           free(cleanup_src);
                           free(sample64);

                           if(output.img8!=NULL&&output.img32!=NULL&&
                              output.img8->width>0&&output.img8->height>0&&
                              output.img32->width>0&&output.img32->height>0)
                           {
                              HLH_string stem = HLH_path_stem(HLH_string_from_cstring(file.name));

                              if(batch_type==0)
                              {
                                 int written = snprintf(tmp,sizeof(tmp),"%s/%.*s.png",batch_output,(int)stem.size, stem.str);
                                 if(written>0&&(size_t)written<sizeof(tmp))
                                 {
                                    FILE *fp = HLH_fopen(tmp, "wb");
                                    if(fp != NULL)
                                    {
                                       HLH_gui_image_save(fp, output.img32->data,output.img32->width, output.img32->height, "png");
                                       fclose(fp);
                                    }
                                 }
                              }
                              else
                              {
                                 int written = snprintf(tmp,sizeof(tmp),"%s/%.*s.pcx",batch_output,(int)stem.size, stem.str);
                                 if(written>0&&(size_t)written<sizeof(tmp))
                                    image8_save(output.img8,tmp,"pcx");
                              }
                           }

                           free(output.img8);
                           free(output.img32);
                        }
                     }
                  }
               }

               if(current%5==0)
               {
                  char label[512];
                  snprintf(label,512,"Progress %4d/%4d",current,files);
                  HLH_gui_label_set(batch_progress,label);
                  HLH_gui_element_redraw_now(&batch_progress->e);
               }
               current++;

               cf_dir_next(&dir);
            }
            cf_dir_close(&dir);
         }

         char label[512];
         snprintf(label,512,"Progress %4d/%4d",current,files);
         HLH_gui_label_set(batch_progress,label);
         HLH_gui_element_redraw_now(&batch_progress->e);

         free(batch_input);
         free(batch_output);
      }
   }

   return 0;
}

void settings_load(const char *path)
{
   if(path!=NULL&&path[0]!='\0')
   {
      strncpy(settings_file_path,path,sizeof(settings_file_path)-1);
      settings_file_path[sizeof(settings_file_path)-1] = '\0';
   }
   path = settings_file_path;

   gui_settings.gui_scale = HLH_gui_get_scale();
   gui_settings.mapart_mask = SLK_MAPART_COMPARE;
   gui_settings.mapart_reference_alpha = 50;
   gui_settings.mapart_grid_origin_x = 0;
   gui_settings.mapart_grid_origin_y = 0;
   slk_viewport_record_clear(&gui_settings.viewport);
   //Startup default theme: Eclipse. Older settings files that do not carry
   //a theme_preset key are also treated as using the new default.
   gui_settings.theme_preset = slk_theme_preset_index("Eclipse");
   slk_theme_apply_preset(gui_settings.theme_preset);

   FILE *f = HLH_fopen(path,"r");
   if(f==NULL)
      return;

   HLH_json5_root *root = HLH_json_parse_file_stream(f);

   gui_settings.path_image_input = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_image_load"),HLH_string_lit("")));
   gui_settings.path_palette_input = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_palette_load"),HLH_string_lit("")));
   gui_settings.path_preset_input = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_preset_load"),HLH_string_lit("")));
   gui_settings.path_image_output = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_image_save"),HLH_string_lit("")));
   gui_settings.path_palette_output = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_palette_save"),HLH_string_lit("")));
   gui_settings.path_preset_output = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_preset_save"),HLH_string_lit("")));
   gui_settings.path_batch_input = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_dir_input"),HLH_string_lit("")));
   gui_settings.path_batch_output = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_dir_output"),HLH_string_lit("")));
   gui_settings.path_script = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_script"),HLH_string_lit("")));
   gui_settings.path_image_dir = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_image_dir"),HLH_string_lit("")));
   gui_settings.path_preset_dir = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_preset_dir"),HLH_string_lit("")));
   gui_settings.path_palette_dir = HLH_string_clone(
      HLH_json_get_object_string(&root->root,HLH_string_lit("path_palette_dir"),HLH_string_lit("")));

   gui_settings.gui_scale = (int)HLH_json_get_object_integer(&root->root,
                                    HLH_string_lit("gui_scale"),gui_settings.gui_scale);
   if(gui_settings.gui_scale<1)
      gui_settings.gui_scale = 1;

   uint32_t mapart_mask = (uint32_t)HLH_json_get_object_integer(&root->root,
                            HLH_string_lit("mapart_mask"),(int64_t)SLK_MAPART_COMPARE);
   //"Block grid" and "Coordinates" were removed from the View tab; drop
   //their legacy bits so old settings files do not re-enable hidden overlays.
   mapart_mask &= SLK_MAPART_GRID_SUBCHUNK|SLK_MAPART_GRID_CHUNK|
                  SLK_MAPART_GRID_MAP|SLK_MAPART_HIGHLIGHT|
                  SLK_MAPART_REFERENCE_ALPHA|SLK_MAPART_COMPARE;
   gui_settings.mapart_mask = mapart_mask;
   gui_settings.mapart_reference_alpha = (int)HLH_json_get_object_integer(&root->root,
                                          HLH_string_lit("mapart_reference_alpha"),50);
   if(gui_settings.mapart_reference_alpha<0)
      gui_settings.mapart_reference_alpha = 0;
   if(gui_settings.mapart_reference_alpha>100)
      gui_settings.mapart_reference_alpha = 100;
   gui_settings.mapart_grid_origin_x = (int)HLH_json_get_object_integer(&root->root,
                                         HLH_string_lit("mapart_grid_origin_x"),0);
   gui_settings.mapart_grid_origin_y = (int)HLH_json_get_object_integer(&root->root,
                                         HLH_string_lit("mapart_grid_origin_y"),0);

   gui_settings.viewport.valid = HLH_json_get_object_boolean(&root->root,
                               HLH_string_lit("viewport_valid"),0)!=0;
   gui_settings.viewport.source_w = (int)HLH_json_get_object_integer(&root->root,
                                     HLH_string_lit("viewport_source_w"),0);
   gui_settings.viewport.source_h = (int)HLH_json_get_object_integer(&root->root,
                                     HLH_string_lit("viewport_source_h"),0);
   gui_settings.viewport.image_w = (int)HLH_json_get_object_integer(&root->root,
                                    HLH_string_lit("viewport_image_w"),0);
   gui_settings.viewport.image_h = (int)HLH_json_get_object_integer(&root->root,
                                    HLH_string_lit("viewport_image_h"),0);
   gui_settings.viewport.cx_norm = HLH_json_get_object_real(&root->root,
                                  HLH_string_lit("viewport_cx_norm"),0.5);
   gui_settings.viewport.cy_norm = HLH_json_get_object_real(&root->root,
                                  HLH_string_lit("viewport_cy_norm"),0.5);
   gui_settings.viewport.zoom_log2 = HLH_json_get_object_real(&root->root,
                                    HLH_string_lit("viewport_zoom_log2"),0.0);
   HLH_string viewport_key = HLH_json_get_object_string(&root->root,
                             HLH_string_lit("viewport_image_key"),HLH_string_lit(""));
   size_t key_len = viewport_key.size;
   if(key_len>=sizeof(gui_settings.viewport.image_key))
      key_len = sizeof(gui_settings.viewport.image_key)-1;
   if(key_len>0)
      memcpy(gui_settings.viewport.image_key,viewport_key.str,key_len);
   gui_settings.viewport.image_key[key_len] = '\0';
   if(!slk_viewport_record_valid(&gui_settings.viewport))
      gui_settings.viewport.valid = false;
   //Backward compatibility: derive the image source directory from the
   //persisted viewport key when an older settings file has no path_image_dir.
   if(gui_settings.path_image_dir.size==0&&key_len>0)
   {
      HLH_string dir = HLH_path_directory(HLH_string_from_cstring(gui_settings.viewport.image_key));
      if(dir.size>0)
         gui_settings.path_image_dir = HLH_string_clone(dir);
   }

   HLH_gui_theme_current.bg = (uint32_t)HLH_json_get_object_integer(&root->root,
                                           HLH_string_lit("theme_bg"),(int64_t)HLH_gui_theme_current.bg);
   HLH_gui_theme_current.border = (uint32_t)HLH_json_get_object_integer(&root->root,
                                             HLH_string_lit("theme_border"),(int64_t)HLH_gui_theme_current.border);
   HLH_gui_theme_current.bevel_dark = (uint32_t)HLH_json_get_object_integer(&root->root,
                                                   HLH_string_lit("theme_bevel_dark"),(int64_t)HLH_gui_theme_current.bevel_dark);
   HLH_gui_theme_current.bevel_light = (uint32_t)HLH_json_get_object_integer(&root->root,
                                                    HLH_string_lit("theme_bevel_light"),(int64_t)HLH_gui_theme_current.bevel_light);
   HLH_gui_theme_current.text = (uint32_t)HLH_json_get_object_integer(&root->root,
                                             HLH_string_lit("theme_text"),(int64_t)HLH_gui_theme_current.text);
   int theme_preset = (int)HLH_json_get_object_integer(&root->root,
                         HLH_string_lit("theme_preset"),(int64_t)gui_settings.theme_preset);
   if(theme_preset<-1)
      theme_preset = -1;
   if(theme_preset>=SLK_THEME_PRESET_COUNT)
      theme_preset = slk_theme_preset_index("Eclipse");
   gui_settings.theme_preset = theme_preset;
   //A valid preset always wins over stale raw colours; -1 means the user
   //manually edited the theme entries and those colours are kept.
   if(theme_preset>=0)
      slk_theme_apply_preset(theme_preset);
   HLH_gui_set_scale(gui_settings.gui_scale);

   HLH_json_free(root);
   fclose(f);
}

void settings_save()
{
   FILE *f = HLH_fopen(settings_file_path,"w");
   if(f==NULL)
   {
      fprintf(stderr,"Failed to open settings file '%s' for writing\n",settings_file_path);
      return;
   }

   HLH_json5_root *root = HLH_json_create_root();
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_image_load"),gui_settings.path_image_input);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_palette_load"),gui_settings.path_palette_input);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_preset_load"),gui_settings.path_preset_input);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_image_save"),gui_settings.path_image_output);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_palette_save"),gui_settings.path_palette_output);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_preset_save"),gui_settings.path_preset_output);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_dir_input"),gui_settings.path_batch_input);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_dir_output"),gui_settings.path_batch_output);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_script"),gui_settings.path_script);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_image_dir"),gui_settings.path_image_dir);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_preset_dir"),gui_settings.path_preset_dir);
   HLH_json_object_add_string(&root->root,HLH_string_lit("path_palette_dir"),gui_settings.path_palette_dir);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("theme_preset"),gui_settings.theme_preset);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("theme_bg"),(int64_t)HLH_gui_theme_current.bg);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("theme_border"),(int64_t)HLH_gui_theme_current.border);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("theme_bevel_dark"),(int64_t)HLH_gui_theme_current.bevel_dark);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("theme_bevel_light"),(int64_t)HLH_gui_theme_current.bevel_light);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("theme_text"),(int64_t)HLH_gui_theme_current.text);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("gui_scale"),gui_settings.gui_scale);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("mapart_mask"),(int64_t)gui_settings.mapart_mask);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("mapart_reference_alpha"),gui_settings.mapart_reference_alpha);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("mapart_grid_origin_x"),gui_settings.mapart_grid_origin_x);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("mapart_grid_origin_y"),gui_settings.mapart_grid_origin_y);
   HLH_json_object_add_boolean(&root->root,HLH_string_lit("viewport_valid"),gui_settings.viewport.valid?1:0);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("viewport_source_w"),gui_settings.viewport.source_w);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("viewport_source_h"),gui_settings.viewport.source_h);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("viewport_image_w"),gui_settings.viewport.image_w);
   HLH_json_object_add_integer(&root->root,HLH_string_lit("viewport_image_h"),gui_settings.viewport.image_h);
   HLH_json_object_add_real(&root->root,HLH_string_lit("viewport_cx_norm"),gui_settings.viewport.cx_norm);
   HLH_json_object_add_real(&root->root,HLH_string_lit("viewport_cy_norm"),gui_settings.viewport.cy_norm);
   HLH_json_object_add_real(&root->root,HLH_string_lit("viewport_zoom_log2"),gui_settings.viewport.zoom_log2);
   HLH_json_object_add_string(&root->root,HLH_string_lit("viewport_image_key"),
                              HLH_string_from_cstring(gui_settings.viewport.image_key));

   HLH_json_write_file(f,&root->root);
   HLH_json_free(root);

   if(ferror(f))
      fprintf(stderr,"Failed to write settings file '%s'\n",settings_file_path);
   if(fclose(f)!=0)
      fprintf(stderr,"Failed to close settings file '%s'\n",settings_file_path);
}
//-------------------------------------
