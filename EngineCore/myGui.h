#pragma once
#include "ProgramWindow.h"

class MyGui {
public:

    void InitForWindow(std::shared_ptr<ProgramWindow> window);

    void StartFrame();
    void EndFrame();

    void RenderFrame();

    void UpdateInputs();

private:
    bool initialized = false;
    std::shared_ptr<ProgramWindow> mainWin = nullptr;

};

