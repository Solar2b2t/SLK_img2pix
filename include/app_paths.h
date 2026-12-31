/*
SLK_img2pixel - runtime path and extension helpers

Public domain (CC0), see project license.
*/

#ifndef _APP_PATHS_H_

#define _APP_PATHS_H_

#include <stddef.h>

//Initializes the executable directory used for fallback resolution.
//argv0 may be NULL; platform-specific executable lookup is preferred.
void app_paths_init(const char *argv0);

//Directory containing the running executable ("" if unknown, "." fallback).
const char *app_paths_executable_dir(void);

//Finds an existing file by checking the current working directory first
//(preserving local development behavior), then next to the executable and
//in standard bundled resource subdirectories. Returns 1 and writes the
//resolved path to out on success.
int app_paths_find_existing(const char *name, char *out, size_t out_size);

//Alias for app_paths_find_existing intended for bundled read-only resources.
int app_paths_resolve_resource(const char *name, char *out, size_t out_size);

//Resolves the settings file path. Existing settings.json in the current
//working directory wins (local development); then an existing writable
//portable settings file next to the executable; otherwise SDL_GetPrefPath()
//is preferred for a new user config file. Read-only executable directories
//are not selected for new settings. Falls back to the CWD if no usable
//preference directory exists.
int app_paths_settings_path(char *out, size_t out_size);

//Resolves an existing default.json (CWD, executable directory, resources).
int app_paths_default_preset_path(char *out, size_t out_size);

//Extracts a path's extension without the leading dot, lowercased.
void app_paths_normalize_extension(const char *path, char *out, size_t out_size);

#endif
