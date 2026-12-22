#include "ProgramWindow.h"
#include "glad/glad.h"
#include "InputSystem.h"
#include <iostream>
#include <dwmapi.h>

bool CreateFirstWindowAndInitGL(ProgramWindow* params);

void Win32WindowUpdate(const ProgramWindow& params);



#define WGL_CONTEXT_MAJOR_VERSION_ARB     0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB     0x2092
#define WGL_CONTEXT_FLAGS_ARB             0x2094
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB  0x00000001
#define WGL_CONTEXT_PROFILE_MASK_ARB      0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB  0x00000001
#define K2Int(v) static_cast<int>(GameInputKey::v)


#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_TEXT_COLOR
#define DWMWA_TEXT_COLOR 36
#endif

typedef HGLRC (WINAPI* ContextBuildFunc)(HDC, HGLRC, const int*);

static int s_win32KeyMap[KEYS_BUFFER_SIZE] = {};




void Window_InitializeKeyMap() {
    // K2K(Letters)
    s_win32KeyMap[0] = static_cast<int>(GameInputKey::KEY_UNKNOWN);
    s_win32KeyMap['A'] = K2Int(KEY_A);
    s_win32KeyMap['B'] = K2Int(KEY_B);
    s_win32KeyMap['C'] = K2Int(KEY_C);
    s_win32KeyMap['D'] = K2Int(KEY_D);
    s_win32KeyMap['E'] = K2Int(KEY_E);
    s_win32KeyMap['F'] = K2Int(KEY_F);
    s_win32KeyMap['G'] = K2Int(KEY_G);
    s_win32KeyMap['H'] = K2Int(KEY_H);
    s_win32KeyMap['I'] = K2Int(KEY_I);
    s_win32KeyMap['J'] = K2Int(KEY_J);
    s_win32KeyMap['K'] = K2Int(KEY_K);
    s_win32KeyMap['L'] = K2Int(KEY_L);
    s_win32KeyMap['M'] = K2Int(KEY_M);
    s_win32KeyMap['N'] = K2Int(KEY_N);
    s_win32KeyMap['O'] = K2Int(KEY_O);
    s_win32KeyMap['P'] = K2Int(KEY_P);
    s_win32KeyMap['Q'] = K2Int(KEY_Q);
    s_win32KeyMap['R'] = K2Int(KEY_R);
    s_win32KeyMap['S'] = K2Int(KEY_S);
    s_win32KeyMap['T'] = K2Int(KEY_T);
    s_win32KeyMap['U'] = K2Int(KEY_U);
    s_win32KeyMap['V'] = K2Int(KEY_V);
    s_win32KeyMap['W'] = K2Int(KEY_W);
    s_win32KeyMap['X'] = K2Int(KEY_X);
    s_win32KeyMap['Y'] = K2Int(KEY_Y);
    s_win32KeyMap['Z'] = K2Int(KEY_Z);

    // Numbers
    s_win32KeyMap['0'] = K2Int(KEY_0);
    s_win32KeyMap['1'] = K2Int(KEY_1);
    s_win32KeyMap['2'] = K2Int(KEY_2);
    s_win32KeyMap['3'] = K2Int(KEY_3);
    s_win32KeyMap['4'] = K2Int(KEY_4);
    s_win32KeyMap['5'] = K2Int(KEY_5);
    s_win32KeyMap['6'] = K2Int(KEY_6);
    s_win32KeyMap['7'] = K2Int(KEY_7);
    s_win32KeyMap['8'] = K2Int(KEY_8);
    s_win32KeyMap['9'] = K2Int(KEY_9);
    // Controls
    s_win32KeyMap[VK_ESCAPE]   = K2Int(KEY_ESCAPE);
    s_win32KeyMap[VK_SPACE]    = K2Int(KEY_SPACE);
    s_win32KeyMap[VK_RETURN]   = K2Int(KEY_ENTER);
    s_win32KeyMap[VK_TAB]      = K2Int(KEY_TAB);
    s_win32KeyMap[VK_BACK]     = K2Int(KEY_BACKSPACE);
    s_win32KeyMap[VK_LSHIFT]   = K2Int(KEY_LSHIFT);
    s_win32KeyMap[VK_RSHIFT]   = K2Int(KEY_RSHIFT);
    s_win32KeyMap[VK_LCONTROL] = K2Int(KEY_LCTRL);
    s_win32KeyMap[VK_RCONTROL] = K2Int(KEY_RCTRL);
    s_win32KeyMap[VK_LMENU]    = K2Int(KEY_LALT);
    s_win32KeyMap[VK_RMENU]    = K2Int(KEY_RALT);
    // Arrows
    s_win32KeyMap[VK_LEFT]  = K2Int(KEY_LEFT);
    s_win32KeyMap[VK_UP]    = K2Int(KEY_UP);
    s_win32KeyMap[VK_RIGHT] = K2Int(KEY_RIGHT);
    s_win32KeyMap[VK_DOWN]  = K2Int(KEY_DOWN);
}


LRESULT CALLBACK WinProcFunc(HWND hwnd,
                    UINT msg,
                    WPARAM wParam,
                    LPARAM lParam)
{
    ProgramWindow* window = nullptr;

    if (msg == WM_NCCREATE) {
        CREATESTRUCT* pCreate = (CREATESTRUCT*)lParam;
        window = static_cast<ProgramWindow*>(pCreate->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)window);
        return 1;
    } else {
        window = (ProgramWindow*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    }

    if (window == nullptr) {
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }

    switch (msg) {
        case WM_CREATE:
            break;
        case WM_CLOSE:
            if (window->callbackClose != nullptr)
                window->callbackClose();
            break;
        case WM_SIZE:
            if (window->callbackResize != nullptr)
                window->callbackResize(LOWORD(lParam), HIWORD(lParam));
            break;
        case WM_MOVE:
            if (window->callbackMove != nullptr)
                window->callbackMove(LOWORD(lParam), HIWORD(lParam));
            break;

        case WM_DESTROY:
            if (window->callbackDestroy != nullptr)
                window->callbackDestroy();
            break;
        case WM_KEYDOWN: {
            if (wParam < KEYS_BUFFER_SIZE) {
                int key = s_win32KeyMap[wParam];
                Input_SetKeyState(key, true);
            }
            break;
        }
        case WM_KEYUP: {
            if (wParam < KEYS_BUFFER_SIZE) {
                int key = s_win32KeyMap[wParam];
                Input_SetKeyState(key, false);
            }
            break;
        }
        case WM_LBUTTONDOWN:
            Input_SetKeyState(K2Int(MOUSE_BUTTON_LEFT), true);
            break;
        case WM_LBUTTONUP:
            Input_SetKeyState(K2Int(MOUSE_BUTTON_LEFT), false);
            break;
        case WM_RBUTTONDOWN:
            Input_SetKeyState(K2Int(MOUSE_BUTTON_RIGHT), true);
            break;
        case WM_RBUTTONUP:
            Input_SetKeyState(K2Int(MOUSE_BUTTON_RIGHT), false);
            break;
        case WM_MBUTTONDOWN:
            Input_SetKeyState(K2Int(MOUSE_BUTTON_MIDDLE), true);
            break;
        case WM_MBUTTONUP:
            Input_SetKeyState(K2Int(MOUSE_BUTTON_MIDDLE), false);
            break;
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return (LRESULT)0;
}



void* GetAnyGLFuncAddress(const char *name) {
    void *p = (void *)wglGetProcAddress(name);
    if (p == nullptr || (p == (void*)0x1) || (p == (void*)0x2) || (p == (void*)0x3) || (p == (void*)-1))
    {
        HMODULE module = GetModuleHandleA("opengl32.dll");
        p = (void *)GetProcAddress(module, name);
    }
    return p;
}





void ProgramWindow::ProcessEvents()
{
    POINT win32MousePoint;

    if (GetCursorPos(&win32MousePoint)) {
        Input_SetAbsolutePosition(win32MousePoint.x, win32MousePoint.y);
        ScreenToClient(hwnd, &win32MousePoint);
        win32MousePoint.y = -(win32MousePoint.y - height);
        if (win32MousePoint.x < 0)
            win32MousePoint.x = 0;
        if (win32MousePoint.y < 0)
            win32MousePoint.y = 0;
        Input_SetMousePosition(win32MousePoint.x, win32MousePoint.y);
    }

    MSG msg;
    while (PeekMessage(&msg, hwnd, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

}



bool ProgramWindow::CreateNativeWindowOpenGL(){
    Window_InitializeKeyMap();
    const char* mainWinClass = "mainWin";
    const char* dummyclassName = "dummyclass";
    WNDCLASSEX dummyWC = {
        sizeof(WNDCLASSEX),
        CS_OWNDC, DefWindowProc,
        0, 0,
        GetModuleHandle(nullptr),
        nullptr, nullptr, nullptr, nullptr,
        dummyclassName, nullptr
    };
    RegisterClassEx(&dummyWC);

    HWND dummyWnd = CreateWindowEx(0, dummyclassName, "no_name", 0,1,1,
        16, 16,
        nullptr, nullptr,
        hInst, nullptr);
    HDC dummyDc = GetDC(dummyWnd);

    PIXELFORMATDESCRIPTOR formatDescriptorDummy =
    {
        sizeof(PIXELFORMATDESCRIPTOR),
        1,
        PFD_SUPPORT_OPENGL, // Flags
        PFD_TYPE_RGBA,  // The kind of framebuffer
        COLOR_BUFFER_BITS,  // Colordepth of the framebuffer.
        0, 0, 0, 0, 0, 0,
        0,
        0,
        0,
        0, 0, 0, 0,
        0,  // Number of bits for the depth-buffer
        0,   // Number of bits for the stencil-buffer
        0,   // Number of Aux buffers in the framebuffer.
        PFD_MAIN_PLANE,
        0,
        0, 0, 0
    };

    // Pixel format struct to connect openGL context with win32.window
    PIXELFORMATDESCRIPTOR formatDescriptor =
    {
        sizeof(PIXELFORMATDESCRIPTOR),
        1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, // Flags
        PFD_TYPE_RGBA,  // The kind of framebuffer
        COLOR_BUFFER_BITS,  // Colordepth of the framebuffer.
        0, 0, 0, 0, 0, 0,
        0,
        0,
        0,
        0, 0, 0, 0,
        DEPTH_BUFFER_BITS,  // Number of bits for the depth-buffer
        STENCIL_BUFFER_BITS,   // Number of bits for the stencil-buffer
        0,   // Number of Aux buffers in the framebuffer.
        PFD_MAIN_PLANE,
        0,
        0, 0, 0
    };

    int dummyWindowFormat = ChoosePixelFormat(dummyDc, &formatDescriptorDummy);
    SetPixelFormat(dummyDc, dummyWindowFormat, &formatDescriptorDummy);

    HGLRC dummyRC = wglCreateContext(dummyDc);
    wglMakeCurrent(dummyDc, dummyRC);

    // Modern context creation Function
    auto contextBuilderFunc = (ContextBuildFunc)wglGetProcAddress("wglCreateContextAttribsARB");

    // Destroying temporary dummy window
    wglMakeCurrent(dummyDc, nullptr);
    wglDeleteContext(dummyRC);
    ReleaseDC(dummyWnd, dummyDc);
    DestroyWindow(dummyWnd);
    UnregisterClass(dummyclassName, hInst);

    if (contextBuilderFunc == nullptr) {
        std::cerr << "FAILED TO AQUIRE 'contextBuilderFunc'\n";
        return false;
    }

    // --- REAL MAIN WINDOW ---
    WNDCLASSEX wc = {
        sizeof(WNDCLASSEX),
        CS_OWNDC, WinProcFunc,
        0, 0,
        hInst,
        nullptr, // icon
        LoadCursor(nullptr, IDC_ARROW), // cursor icon
        nullptr,
        nullptr,
        mainWinClass,
        nullptr
    };

    DWORD windowStyle = WS_OVERLAPPEDWINDOW
                        | WS_CLIPSIBLINGS
                        | WS_CLIPCHILDREN
                        | WS_MAXIMIZEBOX
                        | WS_MINIMIZEBOX
                        | WS_SIZEBOX;

    RegisterClassEx(&wc);
    int modalFrame = 0;
    if (noMiniIcon) {
        modalFrame = WS_EX_DLGMODALFRAME;
    }
    HWND mainHwnd = CreateWindowEx(
            modalFrame, mainWinClass, name, windowStyle,
            posX, posY,
            width, height,
            nullptr,
            nullptr,
            hInst,
            this);

    if (mainHwnd == nullptr) {
        std::cerr << "FAILED HWND 'mainHwnd'\n";
        return false;
    }
    HDC mainDc = GetDC(mainHwnd);
    if (mainDc == nullptr) {
        std::cerr << "FAILED DC 'mainDC'\n";
        return false;
    }

    int pixelFormatMainWin = ChoosePixelFormat(mainDc, &formatDescriptor);
    SetPixelFormat(mainDc, pixelFormatMainWin, &formatDescriptor);

    // Define OpenGL version as a [OPENGL_VERSION_MAJ, OPENGL_VERSION_MIN]
    int contextAttribs[] = {
        WGL_CONTEXT_MAJOR_VERSION_ARB, GL_VER_MAJOR,
        WGL_CONTEXT_MINOR_VERSION_ARB, GL_VER_MINOR,
        WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
        0
    };
    HGLRC mainRC = contextBuilderFunc(mainDc, NULL, contextAttribs);
    wglMakeCurrent(mainDc, mainRC);

    if (gladLoadGLLoader((GLADloadproc)GetAnyGLFuncAddress) == 0) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return false;
    }
    dc = mainDc;
    glRc = mainRC;
    hwnd = mainHwnd;

    if (name != nullptr) {
        SetWindowTextA(mainHwnd, name);
    }

    auto captionColor = vector4Int(24, 30, 24);
    auto textColor    = vector4Int(240, 210, 140);
    auto borderColor  = vector4Int(0,0,0);
    ApplyTitleBarStyle(true, captionColor, textColor, borderColor);

    ShowWindow(mainHwnd, SW_SHOW);
    return true;
}

void ProgramWindow::ApplyTitleBarStyle(bool darkMode,
    vector4Int captionColor,
    vector4Int textColor,
    vector4Int borderColor)
{
    BOOL useDark = darkMode ? TRUE : FALSE;
    if (FAILED(DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &useDark, sizeof(useDark)))) {
        DwmSetWindowAttribute(hwnd, 19, &useDark, sizeof(useDark));
    }

    // THIS MAY NOT WORK ON OLDER WINDOWS 10
    COLORREF wcaptionColor = RGB(captionColor.x, captionColor.y, captionColor.z);
    COLORREF wtextColor = RGB(textColor.x, textColor.y, textColor.z);
    COLORREF wborderColor = RGB(borderColor.x, borderColor.y, borderColor.z);
    DwmSetWindowAttribute(hwnd, DWMWA_CAPTION_COLOR, &wcaptionColor, sizeof(wcaptionColor));
    DwmSetWindowAttribute(hwnd, DWMWA_TEXT_COLOR,    &wtextColor,    sizeof(wtextColor));
    DwmSetWindowAttribute(hwnd, DWMWA_BORDER_COLOR,  &wborderColor,  sizeof(wborderColor));
}