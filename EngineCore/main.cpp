#include <iostream>
#include <filesystem>
#include "cglm/cglm.h"
#include "cglm/clipspace/persp_lh_no.h"
#include "AssetManager.h"
#include "GraphicsGL.h"
#include "Engine.h"
#include "FileWatcher.h"
#include "ProgramWindow.h"
#include <windows.h>
#include "FileParser.h"

// region Static Data
static ProgramWindow mainWin = {};

static Engine* EnginePtr = nullptr;




// region WinProc callbacks and Inputs
int Win_CloseWindow() {
    mainWin.close = true;
    PostQuitMessage(0);
    return 0;
}

int Win_Move(uint32_t newWidth, uint32_t newHeight) {
    mainWin.posX = newWidth;
    mainWin.posY = newHeight;
    return 0;
}

int Win_Resize(uint32_t newWidth, uint32_t newHeight) {
    bool didChange = false;
    if (mainWin.width != newWidth) {
        mainWin.width = newWidth;
        didChange = true;
    }
    if (mainWin.height != newHeight) {
        mainWin.height = newHeight;
        didChange = true;
    }
    if (didChange) {
        GL_ResizeRenderTarget(newWidth, newHeight);
    }
    return 0;
}
// endregion



void AttachNativeConsole() {
    if (AllocConsole()) {
        FILE* fpOut;
        freopen_s(&fpOut, "CONOUT$", "w", stdout);
        FILE* fpErr;
        freopen_s(&fpErr, "CONOUT$", "w", stderr);
        std::ios::sync_with_stdio(true);
        SetConsoleTitle(TEXT("Renderer Console"));
    }
    else {
        printf("Failed to allocate console");
    }
}

#include "toml.hpp"

bool CreateMainWindow(ProgramWindow& window, HINSTANCE hInstance) {

    window.name = "Nice Vegetation :)";
    window.width = 1200;
    window.height = 900;
    window.posX = 700;
    window.posY = 100;
    window.noMiniIcon = true;
    window.hInst = hInstance;
    window.callbackClose = Win_CloseWindow;
    window.callbackResize = Win_Resize;
    window.callbackMove = Win_Move;
    window.callbackResize = Win_Resize;

    bool didInit = window.CreateNativeWindowOpenGL();
    if (didInit == false) {
        std::cerr << "FAILED TO LOAD WIN AND GL\n";
        return false;
    }
    return true;
}

using namespace std::string_view_literals;

static constexpr std::string_view some_toml = R"(
        [library]
        name = "toml++"
        authors = ["Mark Gillard <mark.gillard@outlook.com.au>"]
        cpp = 17
    )"sv;



int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE prevInstance, LPSTR lpCmdLine, int nShowCmd) {
    AttachNativeConsole();
    bool didCreate = CreateMainWindow(mainWin, hInstance);
    if (!didCreate) {
        return -1;
    }
    EnginePtr = Engine::Self();
    auto& engine = *EnginePtr;
    engine.FetchProjectPaths();
    engine.InitEngine(std::shared_ptr<ProgramWindow>(&mainWin));
    engine.KickStartMainLoop();


    return 0;
}

