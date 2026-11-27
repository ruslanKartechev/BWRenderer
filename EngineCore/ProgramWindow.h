#pragma once

#include <windows.h>
#include <cstdint>

#include "vector4.h"

#define GL_VER_MAJOR 3
#define GL_VER_MINOR 3



typedef int (*ResizeCallback)(uint32_t width, uint32_t height);
typedef int (*MoveCallback)(uint32_t width, uint32_t height);
typedef int (*EventCallback)();

class ProgramWindow {
public:
    static constexpr int COLOR_BUFFER_BITS = 32;
    static constexpr int DEPTH_BUFFER_BITS = 24;
    static constexpr int STENCIL_BUFFER_BITS = 8;



    const char* name;
    uint32_t width;
    uint32_t height;

    uint32_t posX;
    uint32_t posY;

    HWND hwnd;
    HINSTANCE hInst;
    HDC dc;
    HGLRC glRc;
    bool close;
    bool noMiniIcon;

    ResizeCallback callbackResize;
    MoveCallback callbackMove;
    EventCallback callbackClose;
    EventCallback callbackDestroy;
    EventCallback callbackFocus;
    EventCallback callbackOutOfFocus;
    EventCallback callbackMinimized;

    bool CreateNativeWindowOpenGL();

    void ProcessEvents();

    void ApplyTitleBarStyle(bool darkMode,
                            vector4Int captionColor,
                            vector4Int textColor,
                            vector4Int borderColor);
};


