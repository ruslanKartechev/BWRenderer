#pragma once
#include "ProgramWindow.h"
#include <vector>

class EditorGUI {

public:
    struct MenuEntry {
        std::string name = "";
        bool isOpen = false;
        void (*GUIUpdate)(bool* openState);
    };


    void InitForSystemWindow(std::shared_ptr<ProgramWindow> window);

    void StartFrame();
    void EndFrame();
    void RenderFrame();
    void UpdateInputs();
    // 'MenuEntry' is copied
    void AddMenuEntry(const MenuEntry entry);
    void RemoveMenuEntry(const MenuEntry entry);

private:
    bool initialized = false;
    std::shared_ptr<ProgramWindow> mainWin = nullptr;
    std::vector<MenuEntry> debugMenuEntries {};

    void DrawDebugMenuBar();

    static void DrawProjectSettings(bool* isOpen);

    static void DrawGraphicsSettings(bool* isOpen);
    
    void Close(bool* isOpen);


};

