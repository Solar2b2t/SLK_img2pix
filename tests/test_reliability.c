#define _GNU_SOURCE
#include <assert.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <errno.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#endif

#include <stdbool.h>

#include "HLH/HLH_base.h"
#include "img2pixel.h"
#include "shared/color.h"
#include "shared/gif.h"
#include "shared/gif_read.h"
#include "shared/png.h"
#include "3rd/rpng.h"

uint32_t *HLH_gui_image_load(FILE *fp, int *width, int *height)
{
   (void)fp;
   if(width!=NULL)
      *width = 0;
   if(height!=NULL)
      *height = 0;
   return NULL;
}

void HLH_gui_image_free(uint32_t *pix)
{
   (void)pix;
}

Image8 *image32to8(const Image32 *img)
{
   if(img==NULL||img->width<=0||img->height<=0)
      return NULL;

   Image8 *out = image8_new(img->width,img->height);
   if(out==NULL)
      return NULL;

   out->color_count = 216;
   for(int i = 0;i<216;i++)
      out->palette[i] = color32((uint8_t)(((i/36)%6)*51),
                                (uint8_t)(((i/6)%6)*51),
                                (uint8_t)((i%6)*51),255);

   for(int i = 0;i<img->width*img->height;i++)
   {
      uint32_t c = img->data[i];
      int r = (int)((color32_r(c)+25u)/51u);
      int g = (int)((color32_g(c)+25u)/51u);
      int b = (int)((color32_b(c)+25u)/51u);
      if(r>5) r = 5;
      if(g>5) g = 5;
      if(b>5) b = 5;
      out->data[i] = (uint8_t)(r*36+g*6+b);
   }

   return out;
}

static void make_temp_path(char *out,size_t out_size,const char *suffix)
{
#ifdef _WIN32
   char dir[MAX_PATH];
   DWORD dir_len = GetTempPathA(MAX_PATH,dir);
   if(dir_len==0||dir_len>=MAX_PATH)
   {
      dir[0]='.';
      dir[1]='\0';
   }
   char base[MAX_PATH];
   if(GetTempFileNameA(dir,"slk",0,base)==0)
      snprintf(base,sizeof(base),"slk%lu",(unsigned long)GetCurrentProcessId());
   else
      remove(base);
   snprintf(out,out_size,"%s%s",base,suffix);
#else
   const char *tmpdir = getenv("TMPDIR");
   if(tmpdir==NULL||tmpdir[0]=='\0')
      tmpdir = "/tmp";
   char tmpl[512];
   snprintf(tmpl,sizeof(tmpl),"%s/slk_XXXXXX",tmpdir);
   int fd = mkstemp(tmpl);
   assert(fd>=0);
   close(fd);
   remove(tmpl);
   snprintf(out,out_size,"%s%s",tmpl,suffix);
#endif
}

#ifdef _WIN32
static int test_mkdir_utf8(const char *path)
{
   int len = MultiByteToWideChar(CP_UTF8,0,path,-1,NULL,0);
   assert(len>0);
   wchar_t *wpath = malloc(sizeof(*wpath)*(size_t)len);
   assert(wpath!=NULL);
   MultiByteToWideChar(CP_UTF8,0,path,-1,wpath,len);
   int result = _wmkdir(wpath);
   int err = errno;
   free(wpath);
   return (result==0||err==EEXIST)?0:-1;
}

static int test_remove_utf8(const char *path)
{
   int len = MultiByteToWideChar(CP_UTF8,0,path,-1,NULL,0);
   assert(len>0);
   wchar_t *wpath = malloc(sizeof(*wpath)*(size_t)len);
   assert(wpath!=NULL);
   MultiByteToWideChar(CP_UTF8,0,path,-1,wpath,len);
   int result = _wremove(wpath);
   free(wpath);
   return result==0?0:-1;
}

static int test_rmdir_utf8(const char *path)
{
   int len = MultiByteToWideChar(CP_UTF8,0,path,-1,NULL,0);
   assert(len>0);
   wchar_t *wpath = malloc(sizeof(*wpath)*(size_t)len);
   assert(wpath!=NULL);
   MultiByteToWideChar(CP_UTF8,0,path,-1,wpath,len);
   int result = _wrmdir(wpath);
   free(wpath);
   return result==0?0:-1;
}
#else
static int test_mkdir_utf8(const char *path)
{
   return (mkdir(path,0700)==0||errno==EEXIST)?0:-1;
}

static int test_remove_utf8(const char *path)
{
   return remove(path)==0?0:-1;
}

static int test_rmdir_utf8(const char *path)
{
   return rmdir(path)==0?0:-1;
}
#endif

static void test_palette_clamp(void)
{
   uint32_t colors[300];
   for(int i = 0;i<300;i++)
      colors[i] = color32((uint8_t)i,(uint8_t)(i*3),(uint8_t)(i*7),255);

   FILE *f = tmpfile();
   assert(f!=NULL);
   SLK_palette_save(f,colors,-5,"pal");
   rewind(f);
   char line[256];
   assert(fgets(line,sizeof(line),f)!=NULL&&strcmp(line,"JASC-PAL\n")==0);
   assert(fgets(line,sizeof(line),f)!=NULL&&strcmp(line,"0100\n")==0);
   assert(fgets(line,sizeof(line),f)!=NULL&&strcmp(line,"0\n")==0);
   assert(fgets(line,sizeof(line),f)==NULL);
   fclose(f);

   f = tmpfile();
   assert(f!=NULL);
   SLK_palette_save(f,colors,300,"pal");
   rewind(f);
   assert(fgets(line,sizeof(line),f)!=NULL);
   assert(fgets(line,sizeof(line),f)!=NULL);
   assert(fgets(line,sizeof(line),f)!=NULL);
   assert(atoi(line)==256);
   int color_lines = 0;
   while(fgets(line,sizeof(line),f)!=NULL)
      color_lines++;
   assert(color_lines==256);
   fclose(f);

   f = tmpfile();
   assert(f!=NULL);
   fprintf(f,"JASC-PAL\n0100\n300\n");
   for(int i = 0;i<300;i++)
      fprintf(f,"%d %d %d\n",i%256,(i*3)%256,(i*7)%256);
   rewind(f);
   uint32_t loaded[256];
   int count = -17;
   SLK_palette_load(f,loaded,&count,".pal");
   assert(count==256);
   fclose(f);

   f = tmpfile();
   assert(f!=NULL);
   fprintf(f,"JASC-PAL\n0100\n2\n10 20 30\n40 50 60\n");
   rewind(f);
   count = 999;
   SLK_palette_load(f,loaded,&count,".pal");
   assert(count==2);
   assert((loaded[0]&0xffffffu)==(10u|(20u<<8)|(30u<<16)));
   fclose(f);
}

static void test_palette_extension_roundtrips(void)
{
   uint32_t colors[3] =
   {
      color32(255,0,0,255),
      color32(0,255,0,255),
      color32(0,0,255,255),
   };
   uint32_t loaded[256];

   const char *gpl_exts[] = {"gpl",".gpl",".GPL",".GpL"};
   for(size_t i = 0;i<sizeof(gpl_exts)/sizeof(gpl_exts[0]);i++)
   {
      FILE *f = tmpfile();
      assert(f!=NULL);
      SLK_palette_save(f,colors,3,gpl_exts[i]);
      rewind(f);
      char line[128];
      assert(fgets(line,sizeof(line),f)!=NULL&&strcmp(line,"GIMP Palette\n")==0);
      rewind(f);
      int count = -1;
      SLK_palette_load(f,loaded,&count,gpl_exts[(i+1)%4]);
      assert(count==3);
      for(int c = 0;c<3;c++)
         assert((loaded[c]&0xffffffu)==(colors[c]&0xffffffu));
      fclose(f);
   }

   const char *hex_exts[] = {"hex",".hex",".HEX",".HeX"};
   for(size_t i = 0;i<sizeof(hex_exts)/sizeof(hex_exts[0]);i++)
   {
      FILE *f = tmpfile();
      assert(f!=NULL);
      SLK_palette_save(f,colors,3,hex_exts[i]);
      rewind(f);
      int count = -1;
      SLK_palette_load(f,loaded,&count,hex_exts[(i+2)%4]);
      assert(count==3);
      for(int c = 0;c<3;c++)
         assert((loaded[c]&0xffffffu)==(colors[c]&0xffffffu));
      fclose(f);
   }

   const char *pal_exts[] = {"pal",".pal",".PAL",".PaL"};
   for(size_t i = 0;i<sizeof(pal_exts)/sizeof(pal_exts[0]);i++)
   {
      FILE *f = tmpfile();
      assert(f!=NULL);
      SLK_palette_save(f,colors,3,pal_exts[i]);
      rewind(f);
      char line[128];
      assert(fgets(line,sizeof(line),f)!=NULL&&strcmp(line,"JASC-PAL\n")==0);
      rewind(f);
      int count = -1;
      SLK_palette_load(f,loaded,&count,pal_exts[(i+3)%4]);
      assert(count==3);
      for(int c = 0;c<3;c++)
         assert((loaded[c]&0xffffffu)==(colors[c]&0xffffffu));
      fclose(f);
   }
}

static void test_palette_load_hardening(void)
{
   uint32_t loaded[256];

   FILE *f = tmpfile();
   assert(f!=NULL);
   fprintf(f,"# full-line comment\n   # indented comment\n\nfff\n12345\n  ff0000\n00ff00\n");
   rewind(f);
   int count = -1;
   SLK_palette_load(f,loaded,&count,".hex");
   assert(count==2);
   assert((loaded[0]&0xffffffu)==(0xffu|(0x00u<<8)|(0x00u<<16)));
   assert((loaded[1]&0xffffffu)==(0x00u|(0xffu<<8)|(0x00u<<16)));
   fclose(f);

   f = tmpfile();
   assert(f!=NULL);
   fprintf(f,"JASC-PAL\n0100\n0\n");
   rewind(f);
   count = 0;
   SLK_palette_load(f,loaded,&count,"pal");
   assert(count==1);
   assert(loaded[0]==0xff000000u);
   fclose(f);

   //Unknown/image path must still clamp an empty palette to one valid entry.
   f = tmpfile();
   assert(f!=NULL);
   rewind(f);
   count = 0;
   SLK_palette_load(f,loaded,&count,".png");
   assert(count==1);
   assert(loaded[0]==0xff000000u);
   fclose(f);
}

static void test_hscb_hardening(void)
{
   Image64 *img = image64_new(2,1);
   assert(img!=NULL);

   img->data[0] = color32_to_64(color32(120,60,200,128));
   img->data[1] = color32_to_64(color32(0,0,0,255));
   image64_hscb(img,NAN,NAN,NAN,NAN);
   uint32_t c0 = color64_to_32(img->data[0]);
   uint32_t c1 = color64_to_32(img->data[1]);
   assert(color32_r(c0)==120&&color32_g(c0)==60&&color32_b(c0)==200&&color32_a(c0)==128);
   assert(color32_r(c1)==0&&color32_g(c1)==0&&color32_b(c1)==0&&color32_a(c1)==255);

   img->data[0] = color32_to_64(color32(0,0,0,255));
   image64_hscb(img,180.f,1.f,1.f,0.f);
   c0 = color64_to_32(img->data[0]);
   assert(color32_r(c0)==0&&color32_g(c0)==0&&color32_b(c0)==0&&color32_a(c0)==255);

   img->data[0] = color32_to_64(color32(200,100,50,77));
   image64_hscb(img,1e30f,1.f,1.f,0.f);
   c0 = color64_to_32(img->data[0]);
   assert(color32_a(c0)==77);

   image64_hscb(NULL,10.f,1.f,1.f,0.f);
   free(img);
}

static void test_sharp_hardening(void)
{
   Image64 *img = image64_new(2,2);
   assert(img!=NULL);
   for(int i = 0;i<4;i++)
      img->data[i] = color32_to_64(color32((uint8_t)(i*60),(uint8_t)(255-i*40),(uint8_t)(i*30),200));

   image64_sharpen(img,FLT_MAX);
   for(int i = 0;i<4;i++)
   {
      assert(color64_r(img->data[i])<=0x7fff);
      assert(color64_g(img->data[i])<=0x7fff);
      assert(color64_b(img->data[i])<=0x7fff);
      assert(color64_a(img->data[i])==(200u<<7));
   }

   uint64_t before = img->data[0];
   image64_sharpen(img,INFINITY);
   image64_sharpen(img,NAN);
   image64_sharpen(NULL,1.f);
   assert(img->data[0]==before);
   free(img);
}

static void test_gamma_hardening(void)
{
   Image64 *img = image64_new(2,1);
   assert(img!=NULL);
   img->data[0] = color32_to_64(color32(64,128,192,200));
   img->data[1] = color32_to_64(color32(0,0,0,255));

   image64_gamma(NULL,2.2f);
   uint64_t before = img->data[0];
   image64_gamma(img,NAN);
   assert(img->data[0]==before);
   image64_gamma(img,0.f);
   assert(img->data[0]==before);
   image64_gamma(img,1.f);
   assert(abs((int)color64_r(img->data[0])-(int)color64_r(before))<=1);
   assert(abs((int)color64_g(img->data[0])-(int)color64_g(before))<=1);
   assert(abs((int)color64_b(img->data[0])-(int)color64_b(before))<=1);
   assert(color64_a(img->data[0])==color64_a(before));

   image64_gamma(img,-1000.f);
   for(int i = 0;i<2;i++)
   {
      assert(color64_r(img->data[i])<=0x7fff);
      assert(color64_g(img->data[i])<=0x7fff);
      assert(color64_b(img->data[i])<=0x7fff);
   }
   assert(color64_a(img->data[0])==(200u<<7));
   assert(color64_a(img->data[1])==(255u<<7));
   free(img);
}

static void test_png_alpha(void)
{
   char path[512];
   make_temp_path(path,sizeof(path),".png");

   uint8_t rgba[8] = {255,0,0,255, 0,255,0,128};
   assert(rpng_save_image(path,(const char *)rgba,2,1,4,8)==0);
   Image8 *img = png_load(path);
   assert(img!=NULL);
   assert(img->width==2&&img->height==1);
   uint32_t c0 = img->palette[img->data[0]];
   uint32_t c1 = img->palette[img->data[1]];
   assert(color32_r(c0)==255&&color32_g(c0)==0&&color32_b(c0)==0&&color32_a(c0)==255);
   assert(color32_r(c1)==0&&color32_g(c1)==255&&color32_b(c1)==0&&color32_a(c1)==128);
   free(img);
   remove(path);

   char path2[512];
   make_temp_path(path2,sizeof(path2),".png");
   uint8_t gray_alpha[4] = {80,128, 200,255};
   assert(rpng_save_image(path2,(const char *)gray_alpha,2,1,2,8)==0);
   img = png_load(path2);
   assert(img!=NULL);
   assert(img->width==2&&img->height==1);
   c0 = img->palette[img->data[0]];
   c1 = img->palette[img->data[1]];
   assert(color32_r(c0)==80&&color32_g(c0)==80&&color32_b(c0)==80&&color32_a(c0)==128);
   assert(color32_r(c1)==200&&color32_g(c1)==200&&color32_b(c1)==200&&color32_a(c1)==255);
   free(img);
   remove(path2);
}

static void test_gif_transparency(void)
{
   uint32_t palette[2] = {color32(255,0,0,255),color32(0,0,255,255)};
   char path[512];
   make_temp_path(path,sizeof(path),".gif");

   uint8_t pixels[2] = {0,1};
   uint8_t *frames[1] = {pixels};
   Image32 **decoded = NULL;
   int frame_count = 0;
   int *delays = NULL;

   //No transparency: index 0 must remain opaque.
   assert(SLK_gif_write(path,2,1,palette,2,frames,1,NULL,1,-1)==1);
   assert(SLK_gif_read_all_frames(path,&decoded,&frame_count,&delays)==1);
   assert(frame_count==1&&decoded!=NULL&&decoded[0]!=NULL);
   assert(decoded[0]->width==2&&decoded[0]->height==1);
   uint32_t c0 = decoded[0]->data[0];
   uint32_t c1 = decoded[0]->data[1];
   assert(color32_a(c0)==255&&color32_r(c0)==255&&color32_g(c0)==0&&color32_b(c0)==0);
   assert(color32_a(c1)==255&&color32_r(c1)==0&&color32_g(c1)==0&&color32_b(c1)==255);
   free(decoded[0]);
   free(decoded);
   free(delays);

   //Only the requested transparent index becomes transparent.
   decoded = NULL;
   frame_count = 0;
   delays = NULL;
   assert(SLK_gif_write(path,2,1,palette,2,frames,1,NULL,1,1)==1);
   assert(SLK_gif_read_all_frames(path,&decoded,&frame_count,&delays)==1);
   assert(frame_count==1&&decoded!=NULL&&decoded[0]!=NULL);
   c0 = decoded[0]->data[0];
   c1 = decoded[0]->data[1];
   assert(color32_a(c0)==255&&color32_r(c0)==255&&color32_b(c0)==0);
   assert(color32_a(c1)==0);
   free(decoded[0]);
   free(decoded);
   free(delays);

   //Transparent index 0 keeps index 1 opaque.
   decoded = NULL;
   frame_count = 0;
   delays = NULL;
   assert(SLK_gif_write(path,2,1,palette,2,frames,1,NULL,1,0)==1);
   assert(SLK_gif_read_all_frames(path,&decoded,&frame_count,&delays)==1);
   assert(frame_count==1&&decoded!=NULL&&decoded[0]!=NULL);
   c0 = decoded[0]->data[0];
   c1 = decoded[0]->data[1];
   assert(color32_a(c0)==0);
   assert(color32_a(c1)==255&&color32_r(c1)==0&&color32_b(c1)==255);
   free(decoded[0]);
   free(decoded);
   free(delays);

   //An out-of-range transparent index is treated as no transparency.
   decoded = NULL;
   frame_count = 0;
   delays = NULL;
   assert(SLK_gif_write(path,2,1,palette,2,frames,1,NULL,1,2)==1);
   assert(SLK_gif_read_all_frames(path,&decoded,&frame_count,&delays)==1);
   assert(frame_count==1&&decoded!=NULL&&decoded[0]!=NULL);
   c0 = decoded[0]->data[0];
   c1 = decoded[0]->data[1];
   assert(color32_a(c0)==255&&color32_r(c0)==255&&color32_b(c0)==0);
   assert(color32_a(c1)==255&&color32_r(c1)==0&&color32_b(c1)==255);
   free(decoded[0]);
   free(decoded);
   free(delays);
   remove(path);
}

static void test_unicode_fopen_and_png_paths(void)
{
   uint8_t rgba[8] = {255,0,0,255, 0,255,0,128};
   int png_size = 0;
   char *png_bytes = rpng_save_image_to_memory((const char *)rgba,2,1,4,8,&png_size);
   assert(png_bytes!=NULL&&png_size>0);

   char root[512];
   make_temp_path(root,sizeof(root),"");
   assert(test_mkdir_utf8(root)==0);

   char chinese_dir[768];
   snprintf(chinese_dir,sizeof(chinese_dir),"%s/中文目录",root);
   assert(test_mkdir_utf8(chinese_dir)==0);

   char accent_dir[768];
   snprintf(accent_dir,sizeof(accent_dir),"%s/café_naïve",root);
   assert(test_mkdir_utf8(accent_dir)==0);

   char chinese_path[1024];
   snprintf(chinese_path,sizeof(chinese_path),"%s/测试图像.png",chinese_dir);
   char accented_path[1024];
   snprintf(accented_path,sizeof(accented_path),"%s/résumé.png",accent_dir);
   char ascii_path[768];
   snprintf(ascii_path,sizeof(ascii_path),"%s/ascii.png",root);
   char invalid_path[1024];
   snprintf(invalid_path,sizeof(invalid_path),"%s/不存在目录/missing.png",root);

   const char *paths[] = {chinese_path,accented_path,ascii_path};
   for(size_t i = 0;i<sizeof(paths)/sizeof(paths[0]);i++)
   {
      FILE *f = HLH_fopen(paths[i],"wb");
      assert(f!=NULL);
      assert(fwrite(png_bytes,1,(size_t)png_size,f)==(size_t)png_size);
      assert(fclose(f)==0);

      f = HLH_fopen(paths[i],"rb");
      assert(f!=NULL);
      assert(fseek(f,0,SEEK_END)==0);
      long file_size = ftell(f);
      assert(file_size==png_size);
      assert(fseek(f,0,SEEK_SET)==0);

      char *read_back = malloc((size_t)file_size+1);
      assert(read_back!=NULL);
      assert(fread(read_back,1,(size_t)file_size,f)==(size_t)file_size);
      assert(fclose(f)==0);
      read_back[file_size] = '\0';
      assert(memcmp(read_back,png_bytes,(size_t)file_size)==0);

      int width = 0,height = 0,channels = 0,bit_depth = 0;
      char *decoded = rpng_load_image_from_memory(read_back,&width,&height,&channels,&bit_depth);
      assert(decoded!=NULL);
      assert(width==2&&height==1&&channels==4&&bit_depth==8);
      assert(memcmp(decoded,rgba,sizeof(rgba))==0);
      free(decoded);
      free(read_back);
   }

   assert(HLH_fopen(invalid_path,"rb")==NULL);
   assert(HLH_fopen(invalid_path,"wb")==NULL);

   for(size_t i = 0;i<sizeof(paths)/sizeof(paths[0]);i++)
      assert(test_remove_utf8(paths[i])==0);
   assert(test_rmdir_utf8(accent_dir)==0);
   assert(test_rmdir_utf8(chinese_dir)==0);
   assert(test_rmdir_utf8(root)==0);
   free(png_bytes);
}

int main(void)
{
   test_palette_clamp();
   test_palette_extension_roundtrips();
   test_palette_load_hardening();
   test_hscb_hardening();
   test_sharp_hardening();
   test_gamma_hardening();
   test_png_alpha();
   test_gif_transparency();
   test_unicode_fopen_and_png_paths();
   puts("reliability tests passed");
   return 0;
}
