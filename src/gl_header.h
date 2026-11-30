#pragma once

#if defined(__APPLE__)
#include <TargetConditionals.h>

#if TARGET_OS_MAC
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <EGL/egl.h>

#define GLSL_VERSION "#version 300 es"

#include <SDL.h>
#else
#error "This hello-world currently targets macOS."
#endif
#else
#error "This hello-world currently targets macOS."
#endif
