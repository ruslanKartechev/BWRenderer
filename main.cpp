#include <iostream>
#include <vector>
#include <filesystem>
#include "InputSystem.h"
#include "Shader.h"
#include "Texture.h"
#include "GameTime.h"
#include "Transform.h"
#include "GameScene.h"
#include "Camera.h"
#include "cglm/cglm.h"
#include "cglm/clipspace/persp_lh_no.h"
#include "AssetManager.h"
#include "SlotsMap.h"
#include "GraphicsGL.h"
#include "Uniforms.h"
#include "Engine.h"
#include "FileWatcher.h"
#include "ProgramWindow.h"
#include "myGui.h"
#include <windows.h>

#include "FileParser.h"
#include "Scripts/ScriptTerrain.h"
#include "Scripts/ScriptCameraControls.h"


#define LOG(str) do {printf("%s\n", str);} while(false);
#define LOG2(str1, str2) do {printf("%s1 %s2\n", str1, str2); } while(false);
#define LOG3(str1, str2, str3) do {printf("%s1 %s2 %s3\n", str1, str2, str3); } while(false);

#define STR_VEC2(vec) "[" << vec[0]<< ", " << vec[1] << "]";
#define STR_VEC3(vec) "[" << vec[0]<< ", " << vec[1] << ", " << vec[2] << "]";
#define STR_VEC4(vec) "[" << vec[0]<< ", " << vec[1] << ", " << vec[2] << ", " << vec[3] << "]";

#define SCRIPT_ALLOCATE(engine, name) { \
                                            name* obj = new name();  \
                                            Script& script = engine.scripts.emplace_back();  \
                                            script.objectPtr = (void*)obj;  \
                                            script.Create = &MethodStartWrapper<name, &name::Create>;  \
                                            script.Start = &MethodStartWrapper<name, &name::Start>;  \
                                            script.Quit = &MethodStartWrapper<name, &name::Quit>;  \
                                            script.GamePause = &MethodStartWrapper<name, &name::GamePause>;  \
                                            script.GameResume = &MethodStartWrapper<name, &name::GameResume>;  \
                                            script.Update = &MethodUpdateWrapper<name, &name::Update>;  \
                                            script.GuiUpdate = &MethodUpdateWrapper<name, &name::GUIUpdate>;  \
                                            }



// region Static Data
static ProgramWindow mainWin = {};

static Engine* EnginePtr = nullptr;



void LoadDefaultTextures() {
    AssetManager& assets = EnginePtr->assetManager;
    assets.CreateDefaultWhiteTexture();
    assets.CreateDefaultNormalMap();
}

void LoadDefaultMeshes() {
    auto& assets = EnginePtr->assetManager;
    {
        Mesh& mesh = assets.meshes.GetNewObjectAndHandle(assets.meshCube);
        Mesh_DefaultCube(mesh);
        mesh.name = MESH_CUBE;
    }
    {
        Mesh& mesh = assets.meshes.GetNewObjectAndHandle(assets.meshSphere);
        Mesh_DefaultSphere(mesh);
        mesh.name = MESH_SPHERE;
    }
    {
        Mesh& mesh = assets.meshes.GetNewObjectAndHandle(assets.meshCapsule);
        Mesh_DefaultCapsule(mesh);
        mesh.name = MESH_CAPSULE;
    }
    {
        Mesh& mesh = assets.meshes.GetNewObjectAndHandle(assets.meshDonut);
        Mesh_DefaultDonut(mesh);
        mesh.name = MESH_DONUT;
    }
    {
        Mesh& mesh = assets.meshes.GetNewObjectAndHandle(assets.meshPlane);
        Mesh_DefaultPlane(mesh);
        mesh.name = MESH_PLANE;
    }
    {
        Mesh& mesh = assets.meshes.GetNewObjectAndHandle(assets.meshQuad);
        Mesh_DefaultQuad(mesh);
        mesh.name = MESH_QUAD;
    }
    {
        Mesh& mesh = assets.meshes.GetNewObjectAndHandle(assets.meshPyramid);
        Mesh_DefaultPyramid(mesh);
        mesh.name = MESH_PYRAMID;
    }
    {
        Mesh& mesh = assets.meshes.GetNewObjectAndHandle(assets.meshCutCone);
        Mesh_DefaultCutCone(mesh);
        mesh.name = MESH_CUT_CONE;
    }
}

void InitCamera() {
    Camera& camera = EnginePtr->scene.camera;
    Transform& cameraTransform = EnginePtr->scene.transforms.GetNewObjectAndHandle(camera.transformHandle);
    Transform_Init(cameraTransform);
}



// region Loops
void StartFrame() {
    Camera& camera = EnginePtr->scene.camera;
    camera.UpdateAspectRationWidthHeight(static_cast<float>(mainWin.width), static_cast<float>(mainWin.height));
    Transform& cameraTransform = EnginePtr->scene.transforms.GetItemRef(camera.transformHandle);
    camera.UpdateMatrices(cameraTransform);
    EnginePtr->gui.StartFrame();

}

void EndFrame() {
    SwapBuffers(mainWin.dc);
    EnginePtr->fileWatcher.ProcessReloads();
    EnginePtr->gui.EndFrame();
    EnginePtr->runningTime += Time_Dt();
}


void UpdateSceneTransforms(GameScene& scene) {
    std::vector<Transform>& allTransforms = scene.transforms.GetVector();
    for (Transform& temp : allTransforms) {
        Transform_UpdateMatrices(temp);
    }
}


// endregion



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



void FetchProjectPath(std::string &exePath, std::string &resourcesPat) {
    char buffer[1024];
    GetModuleFileNameA(NULL, buffer, sizeof(buffer)); // WIN 32 API for current .exe
    // std::string fullPath = buffer;
    std::filesystem::path fullPath = buffer;
    std::filesystem::path _exePath = fullPath.parent_path();
    std::filesystem::path _resourcesPat = _exePath.parent_path();
    exePath = _exePath.string();
    resourcesPat = (_resourcesPat / "Resources").string();
}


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


bool CreateMainWindow(ProgramWindow& window, HINSTANCE hInstance) {
    FetchProjectPath(ProjectSettings::RootPath, ProjectSettings::ResourcesPath);

    window.name = "Renderer Window";
    window.width = 1100;
    window.height = 800;
    window.posX = 612;
    window.posY = 100;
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


void CreateEngine() {
    EnginePtr = Engine::Self();
    auto& engine = *EnginePtr;

    Time_Init();
    Time_SetTargetFrameRate(60);

    GL_InitGraphics(mainWin.width, mainWin.height);
    engine.UpdateSettings();
    engine.UpdateShadersList(true);
    engine.fileWatcher.WatchSettingsFile();
    engine.gui.InitForWindow(&mainWin);

    LoadDefaultMeshes();
    LoadDefaultTextures();
    GL_InitDefaultMaterials(engine.assetManager);
    InitCamera();


}



void AllocateScripts() {
    auto& engine = *EnginePtr;
    SCRIPT_ALLOCATE(engine, ScriptCameraControls);
    SCRIPT_ALLOCATE(engine, ScriptTerrain);
}



void StartScripts() {
    for (auto& script : EnginePtr->scripts) {
        script.Create(script.objectPtr);
    }

    for (auto& script : EnginePtr->scripts) {
        script.Start(script.objectPtr);
    }
}

void ScriptsUpdate() {
    f32 dt = Time_Dt();
    for (auto& script : EnginePtr->scripts) {
        script.Update(script.objectPtr, dt);
    }
    for (auto& script : EnginePtr->scripts) {
        script.GuiUpdate(script.objectPtr, dt);
    }
}



void RunSingleLoop() {
    // printf("Frame %d, Delta: %f \n", Time_GetFrameCountInt(), Time_GetDelta());
    Engine& eng = *EnginePtr;
    Time_Update();
    eng.frameCount++;
    mainWin.ProcessEvents();
    eng.gui.UpdateInputs();

    StartFrame();

    ScriptsUpdate();
    UpdateSceneTransforms(eng.scene);
    GL_RenderScene(eng);

    EndFrame();
    Input_Update();
}


void MainLoop() {
    AllocateScripts();
    StartScripts();

    while (!mainWin.close)
    {
        try {
            RunSingleLoop();
        }
        catch (std::exception& e) {
            std::cerr << e.what() << std::endl;
        }
    }
}




int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE prevInstance, LPSTR lpCmdLine, int nShowCmd) {
    AttachNativeConsole();
    // TestShaderCompile();

    bool didCreate = CreateMainWindow(mainWin, hInstance);
    if (!didCreate) {
        return -1;
    }
    CreateEngine();
    MainLoop();

    return 0;
}

