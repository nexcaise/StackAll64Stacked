cmake_minimum_required(VERSION 3.22.1)

# ---- why exceptions are off ---------------------------------------------------------------------
# Every function with a destructor gets a landing pad ending in a call to _Unwind_Resume. The NDK links
# that import against libc.so as _Unwind_Resume@LIBC_R, which libc.so only exports from Android 11. On
# Android 10 and older the launcher then refuses to load the mod:
#   dlopen failed: cannot locate symbol "_Unwind_Resume" referenced by ".../libStackAll64Stacked.so"
# Bionic resolves every import while loading, so mod code cannot repair this later with dlopen().
# This mod never throws or catches, so it is built with -fno-exceptions: no _Unwind_*, __cxa_* or
# __gxx_personality_v0 imports at all (checked after every build by cmake/CheckUnwind.cmake).
option(SA_NO_EXCEPTIONS "Build with -fno-exceptions (needed to load on Android 10 and older)" ON)
# c++_shared like libpreloader.so (std types cross the library boundary).
if(NOT DEFINED ANDROID_STL)
  set(ANDROID_STL c++_shared)
endif()

project(StackAll64Stacked C CXX)

if(ANDROID_STL STREQUAL "c++_static")
  message(FATAL_ERROR "ANDROID_STL=c++_static produces a mod that cannot load on Android 10 and older. Use c++_shared.")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ---- preloader ---------------------------------------------------------------------------------
# pl/Logger.hpp needs fmt; fmt 11.2.0 uses malloc() without <cstdlib>.
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include cstdlib>")
# Built only to link against: LeviLaunchroid provides libpreloader.so at runtime.
add_subdirectory(preloader-android EXCLUDE_FROM_ALL)
# The mod links fmt statically, so fmt must be built without exceptions too (see CheckUnwind).
if(SA_NO_EXCEPTIONS)
  target_compile_options(fmt PRIVATE -fno-exceptions)
endif()

file(GLOB_RECURSE SA_SOURCES "${CMAKE_SOURCE_DIR}/src/*.cpp")
add_library(StackAll64Stacked SHARED ${SA_SOURCES})

target_include_directories(StackAll64Stacked PRIVATE src)
target_link_libraries(StackAll64Stacked PRIVATE preloader log android)

if(SA_NO_EXCEPTIONS)
  target_compile_options(StackAll64Stacked PRIVATE -fno-exceptions)
endif()

target_compile_options(StackAll64Stacked PRIVATE
  -Os -flto -fvisibility=hidden -fvisibility-inlines-hidden -ffunction-sections -fdata-sections
  -fmerge-all-constants)

target_link_options(StackAll64Stacked PRIVATE
  -Wl,-z,max-page-size=16384 -Wl,--gc-sections -Wl,--as-needed -Wl,-z,relro -Wl,-z,now
  -Wl,--exclude-libs,ALL -Wl,--icf=all -Wl,--build-id=none -Wl,--strip-all -flto)

# Fail the build if the result would not load on Android 10 (see the comment at the top).
if(CMAKE_NM AND SA_NO_EXCEPTIONS)
  add_custom_command(TARGET StackAll64Stacked POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -DNM=${CMAKE_NM} -DLIB=$<TARGET_FILE:StackAll64Stacked> -P "${CMAKE_SOURCE_DIR}/cmake/CheckUnwind.cmake"
    VERBATIM)
endif()
