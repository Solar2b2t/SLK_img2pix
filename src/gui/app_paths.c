/*
SLK_img2pixel - runtime path and extension helpers

Public domain (CC0), see project license.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#if defined(_WIN32)
#include <windows.h>
#include <io.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

#include "SDL3/SDL_filesystem.h"
#include "SDL3/SDL_stdinc.h"

#include "app_paths.h"

static char *app_exe_dir = NULL;

static char *app_strdup(const char *src)
{
   if(src==NULL)
      src = "";

   size_t len = strlen(src);
   char *copy = malloc(len+1);
   if(copy!=NULL)
      memcpy(copy,src,len+1);
   return copy;
}

static int app_path_copy(char *out, size_t out_size, const char *src)
{
   if(out==NULL||out_size==0)
      return 0;
   if(src==NULL)
      src = "";

   size_t len = strlen(src);
   if(len>=out_size)
   {
      memcpy(out,src,out_size-1);
      out[out_size-1] = '\0';
      return 0;
   }

   memcpy(out,src,len+1);
   return 1;
}

static int app_path_is_absolute(const char *path)
{
   if(path==NULL||path[0]=='\0')
      return 0;
   if(path[0]=='/'||path[0]=='\\')
      return 1;
   if(isalpha((unsigned char)path[0])&&path[1]==':')
      return 1;
   return 0;
}

static int app_path_is_file(const char *path)
{
   if(path==NULL||path[0]=='\0')
      return 0;

#if defined(_WIN32)
   DWORD attrs = GetFileAttributesA(path);
   return attrs!=INVALID_FILE_ATTRIBUTES&&(attrs&FILE_ATTRIBUTE_DIRECTORY)==0;
#else
   struct stat st;
   if(stat(path,&st)!=0)
      return 0;
   return S_ISREG(st.st_mode)?1:0;
#endif
}

static int app_path_dir_is_writable(const char *path)
{
   if(path==NULL||path[0]=='\0')
      return 0;

#if defined(_WIN32)
   return _access(path,2)==0;
#else
   return access(path,W_OK)==0;
#endif
}

static char *app_path_join_dup(const char *dir, const char *name)
{
   if(name==NULL||name[0]=='\0')
      return NULL;
   if(app_path_is_absolute(name))
      return app_strdup(name);
   if(dir==NULL||dir[0]=='\0')
      return app_strdup(name);

   size_t dir_len = strlen(dir);
   size_t name_len = strlen(name);
   int need_sep = dir[dir_len-1]!='/'&&dir[dir_len-1]!='\\';
   size_t total = dir_len+(need_sep?1:0)+name_len;

   char *out = malloc(total+1);
   if(out==NULL)
      return NULL;
   memcpy(out,dir,dir_len);
   size_t pos = dir_len;
   if(need_sep)
      out[pos++] = '/';
   memcpy(out+pos,name,name_len+1);
   return out;
}

static int app_path_join(char *out, size_t out_size, const char *dir, const char *name)
{
   if(out==NULL||out_size==0||name==NULL||name[0]=='\0')
      return 0;

   if(app_path_is_absolute(name))
      return app_path_copy(out,out_size,name);

   if(dir==NULL||dir[0]=='\0')
      return app_path_copy(out,out_size,name);

   size_t dir_len = strlen(dir);
   int need_sep = dir[dir_len-1]!='/'&&dir[dir_len-1]!='\\';
   int written = snprintf(out,out_size,"%s%s%s",dir,need_sep?"/":"",name);
   if(written<0||(size_t)written>=out_size)
   {
      if(out_size>0)
         out[out_size-1] = '\0';
      return 0;
   }
   return 1;
}

static void app_set_exe_dir_from_path(const char *path)
{
   if(path==NULL||path[0]=='\0')
      return;

   char *full = NULL;
#if defined(_WIN32)
   full = app_strdup(path);
#else
   char *resolved = realpath(path,NULL);
   full = app_strdup(resolved!=NULL?resolved:path);
   free(resolved);
#endif
   if(full==NULL)
      return;

   char *slash = strrchr(full,'/');
   char *backslash = strrchr(full,'\\');
   if(backslash!=NULL&&(slash==NULL||backslash>slash))
      slash = backslash;

   if(slash==NULL)
   {
      free(full);
      free(app_exe_dir);
      app_exe_dir = app_strdup(".");
      return;
   }

   if(slash==full||(slash==full+2&&full[1]==':'))
      slash[1] = '\0';
   else
      *slash = '\0';

   free(app_exe_dir);
   app_exe_dir = full;
}

void app_paths_init(const char *argv0)
{
   free(app_exe_dir);
   app_exe_dir = NULL;

#if defined(_WIN32)
   DWORD size = MAX_PATH;
   for(;;)
   {
      char *buffer = malloc((size_t)size);
      if(buffer==NULL)
         break;

      DWORD len = GetModuleFileNameA(NULL,buffer,size);
      if(len==0)
      {
         free(buffer);
         break;
      }
      if(len<size-1)
      {
         buffer[len] = '\0';
         app_set_exe_dir_from_path(buffer);
         free(buffer);
         break;
      }

      free(buffer);
      if(size>32768)
         break;
      size *= 2;
   }
#elif defined(__APPLE__)
   uint32_t size = 1024;
   for(;;)
   {
      char *buffer = malloc((size_t)size);
      if(buffer==NULL)
         break;

      uint32_t required = size;
      if(_NSGetExecutablePath(buffer,&required)==0)
      {
         buffer[size-1] = '\0';
         app_set_exe_dir_from_path(buffer);
         free(buffer);
         break;
      }

      free(buffer);
      if(required==0||required>1024*1024)
         break;
      size = required+1;
   }
#else
   size_t size = 256;
   for(;;)
   {
      char *buffer = malloc(size);
      if(buffer==NULL)
         break;

      ssize_t len = readlink("/proc/self/exe",buffer,size-1);
      if(len<0)
      {
         free(buffer);
         break;
      }
      if((size_t)len<size-1)
      {
         buffer[len] = '\0';
         app_set_exe_dir_from_path(buffer);
         free(buffer);
         break;
      }

      free(buffer);
      if(size>1024*1024)
         break;
      size *= 2;
   }
#endif

   if((app_exe_dir==NULL||app_exe_dir[0]=='\0')&&argv0!=NULL&&argv0[0]!='\0')
      app_set_exe_dir_from_path(argv0);

   if(app_exe_dir==NULL||app_exe_dir[0]=='\0')
   {
      free(app_exe_dir);
      app_exe_dir = app_strdup(".");
   }
}

const char *app_paths_executable_dir(void)
{
   if(app_exe_dir==NULL||app_exe_dir[0]=='\0')
      return ".";
   return app_exe_dir;
}

static int app_path_find_in_executable(const char *name, char *out, size_t out_size)
{
   static const char *const subdirs[] =
   {
      "",
      "resources",
      "Resources",
      "assets",
      "share/SLK_img2pixel",
      "share/slk_img2pixel",
      "../share/SLK_img2pixel",
      "../share/slk_img2pixel",
      "../Resources",
      "Contents/Resources",
      "../Contents/Resources",
   };

   const char *exe_dir = app_paths_executable_dir();
   if(exe_dir==NULL||exe_dir[0]=='\0')
      return 0;

   for(size_t i = 0;i<sizeof(subdirs)/sizeof(subdirs[0]);i++)
   {
      char *dir = subdirs[i][0]=='\0'?app_strdup(exe_dir):app_path_join_dup(exe_dir,subdirs[i]);
      if(dir==NULL)
         continue;

      char *candidate = app_path_join_dup(dir,name);
      free(dir);
      if(candidate==NULL)
         continue;

      if(app_path_is_file(candidate))
      {
         int result = app_path_copy(out,out_size,candidate);
         free(candidate);
         return result;
      }
      free(candidate);
   }

   return 0;
}

int app_paths_find_existing(const char *name, char *out, size_t out_size)
{
   if(name==NULL||name[0]=='\0'||out==NULL||out_size==0)
      return 0;

   if(app_path_is_file(name))
      return app_path_copy(out,out_size,name);

   if(app_path_is_absolute(name))
      return 0;

   return app_path_find_in_executable(name,out,out_size);
}

int app_paths_resolve_resource(const char *name, char *out, size_t out_size)
{
   return app_paths_find_existing(name,out,out_size);
}

int app_paths_settings_path(char *out, size_t out_size)
{
   if(out==NULL||out_size==0)
      return 0;

   //Preserve a settings file in the current working directory (portable/local
   //development use) exactly as before.
   if(app_path_is_file("settings.json"))
      return app_path_copy(out,out_size,"settings.json");

   const char *exe_dir = app_paths_executable_dir();
   int exe_writable = strcmp(exe_dir,".")!=0&&app_path_dir_is_writable(exe_dir);

   //Keep an existing writable portable settings file next to the executable.
   char *exe_settings = (strcmp(exe_dir,".")!=0)?app_path_join_dup(exe_dir,"settings.json"):NULL;
   if(exe_settings!=NULL)
   {
      if(exe_writable&&app_path_is_file(exe_settings))
      {
         int result = app_path_copy(out,out_size,exe_settings);
         free(exe_settings);
         return result;
      }
      free(exe_settings);
   }

   //Prefer the per-user SDL preference directory for new settings so installed
   //read-only executable directories are never written to.
   char *pref_dir = SDL_GetPrefPath("Captain4LK","SLK_img2pixel");
   if(pref_dir!=NULL)
   {
      char *pref_settings = app_path_join_dup(pref_dir,"settings.json");
      SDL_free(pref_dir);
      if(pref_settings!=NULL)
      {
         int result = app_path_copy(out,out_size,pref_settings);
         free(pref_settings);
         if(result)
            return 1;
      }
   }

   //Fallback for environments without a usable preference directory: only use
   //the executable directory when it is writable, otherwise use the CWD.
   if(exe_writable)
   {
      char *fallback = app_path_join_dup(exe_dir,"settings.json");
      if(fallback!=NULL)
      {
         int result = app_path_copy(out,out_size,fallback);
         free(fallback);
         if(result)
            return 1;
      }
   }

   return app_path_copy(out,out_size,"settings.json");
}

int app_paths_default_preset_path(char *out, size_t out_size)
{
   return app_paths_find_existing("default.json",out,out_size);
}

void app_paths_normalize_extension(const char *path, char *out, size_t out_size)
{
   if(out==NULL||out_size==0)
      return;

   out[0] = '\0';
   if(path==NULL)
      return;

   const char *base = path;
   for(const char *p = path;*p!='\0';p++)
   {
      if(*p=='/'||*p=='\\')
         base = p+1;
   }

   const char *dot = strrchr(base,'.');
   if(dot==NULL||dot[1]=='\0')
      return;

   size_t pos = 0;
   for(const char *p = dot+1;*p!='\0'&&pos+1<out_size;p++)
      out[pos++] = (char)tolower((unsigned char)*p);
   out[pos] = '\0';
}
