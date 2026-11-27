#pragma once
#include <mutex>
#include "GameScene.h"
#include "AssetManager.h"
#include "ProjectSettings.h"
#include "FileWatcher.h"
#include "EditorGUI.h"
#include "Script.h"

class Engine {

public :
// region overrides
    Engine(Engine &other) = delete;
    void operator=(const Engine &) = delete;
//endregion

// core Metrics
    f64 runningTime;
    u64 frameCount;
// endregion

    GameScene scene = {};
    std::shared_ptr<ProgramWindow> mainWin = nullptr;


// region Core Components
    AssetManager assetManager = {};
    FileWatcher fileWatcher = {};
    ProjectSettings projectSettings = {};
    GraphicsSettings graphicsSettings = {};

    EditorGUI gui = {};
    std::vector<Script> scripts = {};
//endregion


// region Singleton
    static Engine* Self();
//endregion


// region Static
    static void FetchProjectPaths();
//endregion

    //region Settings
    void LogProjectSettings(ProjectSettings& settings) const;
    void LogGraphicsSettings(GraphicsSettings& settings) const;

    void SaveProjectSettings() const;
    void SaveGraphicsSettings() const;
    //endregion

    void InitEngine(std::shared_ptr<ProgramWindow> window);

    bool InitialReadAllConfigFiles();
    bool UpdateShadersList(bool forceAll);
    void ReassignShaderHandles();

    bool LoadSkybox(Skybox& skybox, const std::string& textureName, bool setAsDefaultSkybox);
    void LoadDefaultTextures();
    void LoadDefaultMeshes();

    void KickStartMainLoop();




private:
    static Engine* self;
    static std::mutex _mutex;
    bool isInitialized = false;
    bool runningMainLoop = false;

    Engine() = default;
    ~Engine() = default;

//region Scripts
    void AllocateScripts();
    void StartScripts();
    void ScriptsUpdate();
//endregion


//region FrameFlow
    void StartFrame();
    void RunSingleLoop();
    void UpdateSceneTransforms(GameScene& scene);
    void EndFrame();
// endregion

//region Utils
    bool ReloadProjectSettings();
    bool ReloadGraphicsSettings();
    bool ReloadShader(std::string shaderName);
//endregion

//region Other init staff
    void InitCamera();
    void InitLights();
// endregion

};

