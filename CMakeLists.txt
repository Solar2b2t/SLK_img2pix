cmake_minimum_required(VERSION 3.16)
project(SLK_img2pixel VERSION 1.6 LANGUAGES C)

option(SLK_USE_SYSTEM_SDL3 "Use an installed SDL3 package instead of third_party/sdl3" OFF)
option(SLK_BUILD_TESTS "Build C regression tests" ON)
option(SLK_BUILD_EXTENSIONS "Build color-distance extension overlay (Linux/GNU ld)" ON)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(SLK_SOFTLK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/softlk" CACHE PATH "Vendored SoftLK root")
set(SLK_SDL3_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/third_party/sdl3" CACHE PATH "Vendored SDL3 prefix")

find_package(OpenMP)
find_package(Threads REQUIRED)

if(SLK_USE_SYSTEM_SDL3)
   find_package(SDL3 CONFIG QUIET)
   if(NOT SDL3_FOUND)
      find_path(SLK_SDL3_INCLUDE_DIR NAMES SDL3/SDL.h PATH_SUFFIXES SDL3 include)
      find_library(SLK_SDL3_LIBRARY NAMES SDL3 SDL3-static)
      if(NOT SLK_SDL3_INCLUDE_DIR OR NOT SLK_SDL3_LIBRARY)
         message(FATAL_ERROR "System SDL3 was requested but could not be found")
      endif()
      add_library(SLK_SDL3::SDL3 UNKNOWN IMPORTED)
      set_target_properties(SLK_SDL3::SDL3 PROPERTIES
         IMPORTED_LOCATION "${SLK_SDL3_LIBRARY}"
         INTERFACE_INCLUDE_DIRECTORIES "${SLK_SDL3_INCLUDE_DIR}")
      if(WIN32 AND NOT TARGET SDL3::SDL3main)
         find_library(SLK_SDL3MAIN_LIBRARY NAMES SDL3main SDL3_main)
         if(SLK_SDL3MAIN_LIBRARY)
            add_library(SLK_SDL3main::SDL3main UNKNOWN IMPORTED)
            set_target_properties(SLK_SDL3main::SDL3main PROPERTIES
               IMPORTED_LOCATION "${SLK_SDL3MAIN_LIBRARY}")
         endif()
      endif()
   endif()
   set(SLK_SDL3_TARGET SDL3::SDL3)
else()
   find_path(SLK_SDL3_INCLUDE_DIR NAMES SDL3/SDL.h
      PATHS "${SLK_SDL3_PREFIX}/include" NO_DEFAULT_PATH)
   if(NOT SLK_SDL3_INCLUDE_DIR)
      message(FATAL_ERROR "Vendored SDL3 headers not found under ${SLK_SDL3_PREFIX}/include")
   endif()

   find_library(SLK_SDL3_LIBRARY NAMES SDL3
      PATHS
         "${SLK_SDL3_PREFIX}/lib/${CMAKE_LIBRARY_ARCHITECTURE}"
         "${SLK_SDL3_PREFIX}/lib/x86_64-linux-gnu"
         "${SLK_SDL3_PREFIX}/lib"
      NO_DEFAULT_PATH)
   if(NOT SLK_SDL3_LIBRARY)
      message(FATAL_ERROR "Vendored SDL3 library not found under ${SLK_SDL3_PREFIX}/lib")
   endif()
   get_filename_component(SLK_SDL3_LIB_DIR "${SLK_SDL3_LIBRARY}" DIRECTORY)
   get_filename_component(SLK_SDL3_LIBRARY_REAL "${SLK_SDL3_LIBRARY}" REALPATH)

   add_library(SLK_SDL3::SDL3 SHARED IMPORTED)
   set_target_properties(SLK_SDL3::SDL3 PROPERTIES
      IMPORTED_LOCATION "${SLK_SDL3_LIBRARY}"
      INTERFACE_INCLUDE_DIRECTORIES "${SLK_SDL3_INCLUDE_DIR}")
   set(SLK_SDL3_TARGET SLK_SDL3::SDL3)
endif()

file(GLOB SLK_PROJECT_SOURCES CONFIGURE_DEPENDS
   "${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.c"
   "${CMAKE_CURRENT_SOURCE_DIR}/src/gui/*.c")
list(REMOVE_ITEM SLK_PROJECT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/gui/main.c")
file(GLOB SLK_SOFTLK_SHARED_SOURCES CONFIGURE_DEPENDS "${SLK_SOFTLK_ROOT}/shared/*.c")
file(GLOB SLK_LUA_SOURCES CONFIGURE_DEPENDS "${SLK_SOFTLK_ROOT}/external/lua/*.c")
list(APPEND SLK_SOFTLK_SOURCES
   "${SLK_SOFTLK_ROOT}/HLH_gui/HLH_gui_all.c"
   "${SLK_SOFTLK_ROOT}/HLH/HLH_base_all.c")

set(SLK_COMMON_SOURCES
   ${SLK_PROJECT_SOURCES}
   ${SLK_SOFTLK_SHARED_SOURCES}
   ${SLK_LUA_SOURCES}
   ${SLK_SOFTLK_SOURCES})

add_library(slk_core STATIC ${SLK_COMMON_SOURCES})
target_include_directories(slk_core PUBLIC
   "${CMAKE_CURRENT_SOURCE_DIR}/include"
   "${CMAKE_CURRENT_SOURCE_DIR}"
   "${SLK_SOFTLK_ROOT}"
   "${SLK_SOFTLK_ROOT}/HLH_gui"
   "${SLK_SOFTLK_ROOT}/3rd"
   "${SLK_SOFTLK_ROOT}/external"
   "${SLK_SDL3_INCLUDE_DIR}")

target_compile_definitions(slk_core PUBLIC
   $<$<PLATFORM_ID:Linux>:LUA_USE_POSIX>
   $<$<PLATFORM_ID:Darwin>:LUA_USE_POSIX>
   $<$<PLATFORM_ID:Windows>:LUA_USE_WINDOWS>)

target_link_libraries(slk_core PUBLIC ${SLK_SDL3_TARGET} Threads::Threads)
if(OpenMP_C_FOUND)
   target_link_libraries(slk_core PUBLIC OpenMP::OpenMP_C)
else()
   message(WARNING "OpenMP not found; building without OpenMP support")
endif()
if(UNIX)
   target_link_libraries(slk_core PUBLIC m ${CMAKE_DL_LIBS})
endif()
if(TARGET SDL3::SDL3main)
   target_link_libraries(slk_core PUBLIC SDL3::SDL3main)
elseif(TARGET SLK_SDL3main::SDL3main)
   target_link_libraries(slk_core PUBLIC SLK_SDL3main::SDL3main)
elseif(WIN32)
   message(FATAL_ERROR "Windows SDL3 builds require the SDL3main library (SDL3::SDL3main)")
endif()

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
   target_compile_options(slk_core PRIVATE
      -Wall -Wextra -Wno-unused -Wno-sign-compare
      -Wno-conversion -Wno-sign-conversion -Wno-unused-parameter)
endif()

if(WIN32 OR APPLE)
   if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
      set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../bin")
   endif()
   foreach(SLK_CONFIG DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
      set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${SLK_CONFIG} "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
   endforeach()
endif()

add_executable(SLK_img2pix src/gui/main.c)
target_link_libraries(SLK_img2pix PRIVATE slk_core)
add_executable(SLK_img2pix_cmd src/cli/main_cmd.c)
target_link_libraries(SLK_img2pix_cmd PRIVATE slk_core)

if(WIN32)
   set_target_properties(SLK_img2pix PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

if(APPLE)
   target_sources(SLK_img2pix PRIVATE src/platform/macos/sdl_env.c)
endif()

set(SLK_EXECUTABLES SLK_img2pix SLK_img2pix_cmd)
if(UNIX AND NOT APPLE)
   set_target_properties(${SLK_EXECUTABLES} PROPERTIES INSTALL_RPATH "$ORIGIN/../lib")
endif()

if(SLK_BUILD_TESTS)
   enable_testing()

   set(SLK_TEST_LIBRARIES ${SLK_SDL3_TARGET} Threads::Threads)
   if(OpenMP_C_FOUND)
      list(APPEND SLK_TEST_LIBRARIES OpenMP::OpenMP_C)
   endif()
   if(UNIX)
      list(APPEND SLK_TEST_LIBRARIES m ${CMAKE_DL_LIBS})
   endif()

   function(slk_add_test target)
      add_executable(${target} ${ARGN})
      target_include_directories(${target} PRIVATE
         "${CMAKE_CURRENT_SOURCE_DIR}/include"
         "${CMAKE_CURRENT_SOURCE_DIR}"
         "${SLK_SOFTLK_ROOT}"
         "${SLK_SOFTLK_ROOT}/HLH_gui"
         "${SLK_SOFTLK_ROOT}/3rd"
         "${SLK_SOFTLK_ROOT}/external"
         "${SLK_SDL3_INCLUDE_DIR}")
      target_link_libraries(${target} PRIVATE ${SLK_TEST_LIBRARIES})
      if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
         target_compile_options(${target} PRIVATE -UNDEBUG)
      endif()
      add_test(NAME ${target} COMMAND ${target}
         WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
   endfunction()

   set(SLK_COLOR_C "${SLK_SOFTLK_ROOT}/shared/color.c")

   slk_add_test(test_dither_baseline
      tests/test_dither_baseline.c tests/test_support.c
      src/core/dither.c src/core/dither_adaptive.c ${SLK_COLOR_C} src/core/oklab.c)
   slk_add_test(test_dither_adaptive
      tests/test_dither_adaptive.c tests/test_support.c
      src/core/dither.c src/core/dither_adaptive.c ${SLK_COLOR_C} src/core/oklab.c)
   slk_add_test(test_major_features
      tests/test_major_features.c tests/test_support.c
      src/core/sample.c src/core/kmeans.c src/core/dither.c src/core/dither_adaptive.c src/core/cleanup.c
      src/core/palette_builtin.c src/core/slk_limits.c ${SLK_COLOR_C} src/core/oklab.c)
   slk_add_test(test_large_image
      tests/test_large_image.c tests/test_support.c
      src/core/sample.c src/core/kmeans.c src/core/dither.c src/core/dither_adaptive.c src/core/slk_limits.c
      ${SLK_COLOR_C} src/core/oklab.c)
   slk_add_test(test_camera src/gui/slk_camera.c tests/test_camera.c)
   slk_add_test(test_mapart src/gui/slk_mapart.c src/gui/slk_camera.c tests/test_mapart.c)

   if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_reliability.c")
      slk_add_test(test_reliability
         tests/test_reliability.c tests/test_support.c
         src/core/hscb.c src/core/sharp.c src/core/blur.c src/core/gamma.c src/core/palette.c
         "${SLK_SOFTLK_ROOT}/shared/png.c"
         "${SLK_SOFTLK_ROOT}/shared/gif.c"
         "${SLK_SOFTLK_ROOT}/shared/gif_read.c"
         ${SLK_COLOR_C})
   endif()

   if(TARGET slk_core)
      add_executable(test_canvas tests/test_canvas.c)
      target_link_libraries(test_canvas PRIVATE slk_core)
      if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
         target_compile_options(test_canvas PRIVATE -UNDEBUG)
      endif()
      add_test(NAME test_canvas COMMAND test_canvas
         WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
      set_tests_properties(test_canvas PROPERTIES ENVIRONMENT "SDL_VIDEODRIVER=dummy")
   endif()
endif()

if(SLK_BUILD_EXTENSIONS AND UNIX AND NOT APPLE)
   set(SLK_EXT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/extensions/color_metrics")
   set(SLK_EXT_SOURCES
      "${SLK_EXT_DIR}/plugin_registry.c"
      "${SLK_EXT_DIR}/metric_oklch.c"
      "${SLK_EXT_DIR}/metric_cielch.c"
      "${SLK_EXT_DIR}/metric_cmc.c"
      "${SLK_EXT_DIR}/metric_cam16ucs.c"
      "${SLK_EXT_DIR}/shared_lab.c"
      "${SLK_EXT_DIR}/extension_engine.c")

   function(slk_add_extension target main_source)
      add_executable(${target} ${main_source} ${SLK_EXT_SOURCES} "${SLK_EXT_DIR}/shim.c")
      target_include_directories(${target} PRIVATE "${SLK_EXT_DIR}")
      target_link_libraries(${target} PRIVATE slk_core)
      target_link_options(${target} PRIVATE "-Wl,--wrap=image64_dither")
   endfunction()

   slk_add_extension(SLK_img2pix_ext src/gui/main.c)
   slk_add_extension(SLK_img2pix_cmd_ext src/cli/main_cmd.c)

   if(SLK_BUILD_TESTS)
      add_executable(test_metrics
         "${SLK_EXT_DIR}/tests/test_metrics.c"
         ${SLK_EXT_SOURCES}
         src/core/oklab.c tests/test_support.c src/core/dither.c src/core/dither_adaptive.c
         "${SLK_SOFTLK_ROOT}/shared/color.c")
      target_include_directories(test_metrics PRIVATE
         "${CMAKE_CURRENT_SOURCE_DIR}/include"
         "${CMAKE_CURRENT_SOURCE_DIR}"
         "${SLK_EXT_DIR}"
         "${SLK_SOFTLK_ROOT}"
         "${SLK_SOFTLK_ROOT}/HLH_gui"
         "${SLK_SOFTLK_ROOT}/3rd"
         "${SLK_SOFTLK_ROOT}/external"
         "${SLK_SDL3_INCLUDE_DIR}")
      target_link_libraries(test_metrics PRIVATE ${SLK_TEST_LIBRARIES})
      if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
         target_compile_options(test_metrics PRIVATE -UNDEBUG)
      endif()
      add_test(NAME test_metrics COMMAND test_metrics
         WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
   endif()
elseif(SLK_BUILD_EXTENSIONS)
   message(STATUS "Color-distance extension targets are only enabled on Linux (GNU ld --wrap)")
endif()

install(TARGETS SLK_img2pix SLK_img2pix_cmd RUNTIME DESTINATION bin)
if(UNIX AND NOT APPLE AND NOT SLK_USE_SYSTEM_SDL3)
   install(FILES "${SLK_SDL3_LIBRARY_REAL}" DESTINATION lib RENAME "libSDL3.so.0")
endif()
install(FILES
   LICENSE THIRD_PARTY_NOTICES.md README.md MANUAL.md LUA_SCRIPTING.md
   DESTINATION share/doc/SLK_img2pixel OPTIONAL)
install(DIRECTORY resources/palettes/ DESTINATION share/SLK_img2pixel/palettes OPTIONAL)
