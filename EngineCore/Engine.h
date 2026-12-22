#pragma once
#include <mutex>
#include "GameScene.h"
#include "AssetManager.h"
#include "ProjectSettings.h"
#include "FileWatcher.h"
#include "EditorGUI.h"
#include "Script.h"
#include <filesystem>
#include "GraphicsSettings.h"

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
    AssetManager assets {};
    FileWatcher fileWatcher {};
    ProjectSettings projectSettings {};
    GraphicsSettings graphicsSettings {};
    RendererViewMode renderViewMode {};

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



//region Parsing
    bool ReadAndParseTerrainConfig(const std::string& path);
    bool ReadAndParseWindConfig(const std::string& path);
//endregion


//region Materials
    void TrackMaterial(Material& material);
    void TrackMaterialHandle(MaterialHandle material);
    void TrackMaterialName(std::string materialName);

    Handle LoadAndTrackMaterial(const char* matName);

    void ReloadMaterial(Material& material);
    void ReloadMaterial(MaterialHandle handle);
    void ReloadMaterial(std::string materialName);
//endregion


    void InitEngine(std::shared_ptr<ProgramWindow> window);

    bool InitialReadAllConfigFiles();
    bool UpdateShadersList(bool forceAll);
    void ReassignShaderHandles();

    bool LoadSkybox(Skybox& skybox, const std::string& materialName, bool setAsDefaultSkybox);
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
    bool OnShaderReloaded(std::string name);
    void OnMaterialReloaded(const std::string& fullPath);
//endregion

//region Other init staff
    void InitCamera();
    void InitLights();
// endregion

    //region Defaults
    void CreateDefaultNormalMap();
    void CreateDefaultWhiteTexture();
    void CreateDefaultORM();

    void VerifyLightingModelMandatoryProperties(Material& material) const;
    TextureHandle GetDefaultTextureHandle(const std::string& str) const;
    Handle CreateORMTexture();
    //endregion

};

