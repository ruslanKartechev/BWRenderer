#include <iostream>
#include "EditorGUI.h"

#include "GameTime.h"
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "GraphicsGL.h"
#include "InputSystem.h"
#include "ProgramWindow.h"



void EditorGUI::DrawDebugMenuBar() {

    if (ImGui::BeginMainMenuBar()) {
        for (auto& entry: debugMenuEntries) {

            if (ImGui::MenuItem(entry.name.c_str(), nullptr, entry.isOpen)) {
                entry.isOpen = !entry.isOpen;
            }
        }
        ImGui::EndMainMenuBar();

        for (auto& entry: debugMenuEntries) {
            if (entry.isOpen == false) {
                continue;
            }
            if (entry.GUIUpdate != nullptr) {
                entry.GUIUpdate(&entry.isOpen);
            }
        }

    }
}



void EditorGUI::AddMenuEntry(const MenuEntry entry) {
    debugMenuEntries.push_back(entry);
}


void EditorGUI::RemoveMenuEntry(const MenuEntry entry) {
    debugMenuEntries.push_back(entry);
}


void EditorGUI::DrawProjectSettings(bool* isOpen) {
    auto& engine = *Engine::Self();
    auto& settings = engine.projectSettings;
    ImGui::Begin("Project Settings", isOpen);
    ImGui::SliderFloat("Move Speed", &settings.EditorCamera_Move_Speed, 1.0f, 100.0f);
    ImGui::SliderFloat("Rot Speed", &settings.EditorCamera_Rotation_Speed, 1.0f, 50.0f);
    ImGui::SliderInt("Camera FOV", &settings.EditorCamera_FOV, 1, 180);

    ImGui::Checkbox("Start FullScreen", &settings.Window_Fullscreen);
    ImGui::SliderInt("Start Width", &settings.Window_StartWidth, 124, 2048);
    ImGui::SliderInt("Start Height", &settings.Window_StartHeight, 124, 2048);

    if (ImGui::Button("Save", ImVec2(110, 35))) {
        engine.SaveProjectSettings();
    }
    ImGui::End();
}


static bool showMain = true;
static bool showPP = false;
static bool showShadow = true;
static bool showRenderMode = true;

void EditorGUI::DrawGraphicsSettings(bool* isOpen) {
    auto& engine = *Engine::Self();
    auto& settings = engine.graphicsSettings;
    auto& viewMode = engine.renderViewMode;

    ImGui::Begin("Graphics Settings", isOpen);

    ImGui::Checkbox("--Main",  &showMain);

    if (showMain) {

        ImGui::Checkbox("Skybox", &settings.SkyboxOn);
        ImGui::Checkbox("GammaCorrection", &settings.GammaCorrectionOn);
        ImGui::SliderFloat("GammaValue", &settings.GammaValue, 0.5f, 3.0f);
        ImGui::Checkbox("ForceSceneColorOverride", &settings.ForceSceneColorOverride);
        ImGui::SliderFloat("Direct_Light_Intensity", &settings.Direct_Light_Color.w, 0.0f, 5.0f);

    }
    ImGui::Checkbox("--Post Processing",  &showPP);
    if (showPP) {
         ImGui::Checkbox("Post-Process", &settings.PostProcess_On);
         ImGui::Checkbox("SSR", &settings.PostProcess_SSR);
         ImGui::Checkbox("Bloom", &settings.PostProcess_Bloom);
         ImGui::Checkbox("DOF", &settings.PostProcess_DOF);
         ImGui::Checkbox("SSAO", &settings.PostProcess_SSAO);
         ImGui::Checkbox("ToneMapping", &settings.PostProcess_ToneMapping);
         ImGui::Checkbox("BW", &settings.PostProcess_BW);
    }
    ImGui::Checkbox("--Shadow",  &showShadow);
    if (showShadow) {
        ImGui::Checkbox("ShadowsOn", &settings.ShadowsOn);
    }

    if (ImGui::Button("Save", ImVec2(110, 35))) {
        engine.SaveGraphicsSettings();
    }
    // Render mode

    ImGui::Checkbox("--RenderModes",  &showRenderMode);
    if (showRenderMode)
    {
        bool on = false;
        on = (viewMode.shadingMode == RendererViewMode::Full_Lighting); ImGui::Checkbox("Full_Lighting", &on); if (on) viewMode.shadingMode = RendererViewMode::Full_Lighting;
        on = (viewMode.shadingMode == RendererViewMode::Debug_Albedo); ImGui::Checkbox("Debug_Albedo", &on); if (on) viewMode.shadingMode = RendererViewMode::Debug_Albedo;
        on = (viewMode.shadingMode == RendererViewMode::Debug_UV); ImGui::Checkbox("Debug_UV", &on); if (on) viewMode.shadingMode = RendererViewMode::Debug_UV;
        on = (viewMode.shadingMode == RendererViewMode::Debug_Normals); ImGui::Checkbox("Debug_Normals", &on); if (on) viewMode.shadingMode = RendererViewMode::Debug_Normals;
        on = (viewMode.shadingMode == RendererViewMode::Debug_AO); ImGui::Checkbox("Debug_AO", &on); if (on) viewMode.shadingMode = RendererViewMode::Debug_AO;
        on = (viewMode.shadingMode == RendererViewMode::Debug_Roughness); ImGui::Checkbox("Debug_Roughness", &on); if (on) viewMode.shadingMode = RendererViewMode::Debug_Roughness;
        on = (viewMode.shadingMode == RendererViewMode::Debug_Metallic); ImGui::Checkbox("Debug_Metallic", &on); if (on) viewMode.shadingMode = RendererViewMode::Debug_Metallic;
        on = (viewMode.shadingMode == RendererViewMode::Direct_Light_Only); ImGui::Checkbox("Direct_Light_Only", &on); if (on) viewMode.shadingMode = RendererViewMode::Direct_Light_Only;
    }
    ImGui::End();
}


void EditorGUI::Close(bool* isOpen) {
}




void EditorGUI::InitForSystemWindow(std::shared_ptr<ProgramWindow> window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    mainWin = window;

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.BackendPlatformName = "Custom_Engine_Backend";
    io.ConfigDpiScaleFonts = true;
    io.DisplaySize = ImVec2(mainWin->width, mainWin->height);
    ImGui::StyleColorsDark();

    bool result = ImGui_ImplOpenGL3_Init("#version 450 core");
    if (result) {
        initialized = true;
        std::cout << "---- INITIALIZED IM GUI CORRECT" << std::endl;
    }
    else {
        std::cerr << "FAILED TO INIT IMGUI" << std::endl;
    }
    if (initialized) {
        AddMenuEntry({
                    std::string("Project Settings"),
                    false,
                    [](bool* open){(*Engine::Self()).gui.DrawProjectSettings(open);}
                });
        AddMenuEntry({
                    std::string("Graphics Settings"),
                    false,
                    [](bool* open){(*Engine::Self()).gui.DrawGraphicsSettings(open);}
                });
        AddMenuEntry({
                    std::string("Close"),
                    false,
                    [](bool* open){(*Engine::Self()).gui.Close(open);}
                });


    }
}


void EditorGUI::StartFrame() {

    if (!initialized) {
        return;
    }
    // std::cout << "GUI --- StartFrame" << std::endl;
    ImGuiIO& io = ImGui::GetIO();
    io.DeltaTime = static_cast<f32>(Time_Dt());
    io.DisplaySize = ImVec2(static_cast<f32>(mainWin->width), static_cast<f32>(mainWin->height));

    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();
}



void EditorGUI::RenderFrame() {
    if (!initialized) {
        return;
    }
    DrawDebugMenuBar();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}



void EditorGUI::EndFrame() {
    if (!initialized) {
        return;
    }
    // std::cout << "GUI --- EndFrame" << std::endl;
    ImGui::EndFrame();
}





void EditorGUI::UpdateInputs() {
    ImGuiIO& io = ImGui::GetIO();
    {
        vec2 mousePos;
        Input_GetMousePosition(mousePos);
        f32 yPos = (f32)(mainWin->height) - mousePos[1];
        io.AddMousePosEvent(mousePos[0], yPos);
    }
    auto MapKey = [&](GameInputKey myKey, ImGuiKey imguiKey) {
        io.AddKeyEvent(imguiKey, Input_IsKeyDown(myKey));
    };

    bool mouseLeft = Input_IsMouseButtonHeld(GameInputKey::MOUSE_BUTTON_LEFT);
    bool mouseMid = Input_IsMouseButtonHeld(GameInputKey::MOUSE_BUTTON_MIDDLE);
    bool mouseRight = Input_IsMouseButtonHeld(GameInputKey::MOUSE_BUTTON_RIGHT);
    io.AddMouseButtonEvent(0, mouseLeft);
    io.AddMouseButtonEvent(2, mouseMid);
    io.AddMouseButtonEvent(1, mouseRight);

    MapKey(GameInputKey::KEY_LEFT,  ImGuiKey_LeftArrow);
    MapKey(GameInputKey::KEY_RIGHT, ImGuiKey_RightArrow);
    MapKey(GameInputKey::KEY_UP,    ImGuiKey_UpArrow);
    MapKey(GameInputKey::KEY_DOWN,  ImGuiKey_DownArrow);
    MapKey(GameInputKey::KEY_ENTER,     ImGuiKey_Enter);
    MapKey(GameInputKey::KEY_ESCAPE,    ImGuiKey_Escape);
    MapKey(GameInputKey::KEY_BACKSPACE, ImGuiKey_Backspace);
    MapKey(GameInputKey::KEY_TAB,       ImGuiKey_Tab);

    MapKey(GameInputKey::KEY_A, ImGuiKey_A);
    MapKey(GameInputKey::KEY_C, ImGuiKey_C);
    MapKey(GameInputKey::KEY_V, ImGuiKey_V);
    MapKey(GameInputKey::KEY_X, ImGuiKey_X);
    MapKey(GameInputKey::KEY_Y, ImGuiKey_Y);
    MapKey(GameInputKey::KEY_Z, ImGuiKey_Z);

}

