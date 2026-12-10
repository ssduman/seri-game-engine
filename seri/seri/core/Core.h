#pragma once

#if defined _WIN32

#define SERI_WINDOWS
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#elif defined __linux__

#define SERI_LINUX

#endif

#if defined _MSC_VER && !defined __clang__ && _MSC_VER < 1951
#error "MSVC 14.51 or newer is required"
#endif

#if defined __GNUC__ && !defined __clang__ && __GNUC__ < 15
#error "GCC 15 or newer is required"
#endif

#if defined __clang__ && __clang_major__ < 21
#error "Clang 21 or newer is required"
#endif

#define SERI_USE_WINDOW_GLFW
//#define SERI_USE_WINDOW_SDL3

#define SERI_USE_RENDERING_OPENGL
//#define SERI_USE_RENDERING_D3D11
//#define SERI_USE_RENDERING_D3D12
//#define SERI_USE_RENDERING_VULKAN
//#define SERI_USE_RENDERING_NULL

#if defined SERI_USE_WINDOW_SDL3
#define SDL_MAIN_HANDLED
#define SDL_MAIN_USE_CALLBACKS 1
#endif
