#include "opengl_lite.h"
#include <iostream>

// Define the function pointers
#define X(type, name) type name = nullptr;
GL_FUNCTIONS
#undef X

PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT = nullptr;

bool init_opengl_extensions() {
    #define X(type, name) \
        name = (type)wglGetProcAddress(#name); \
        if (!name) { \
            std::cerr << "Failed to load OpenGL function: " << #name << std::endl; \
            return false; \
        }
    GL_FUNCTIONS
    #undef X

    wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
    return true;
}
