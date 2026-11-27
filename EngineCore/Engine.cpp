#include "Engine.h"
#include "FileParser.h"
#include "GraphicsGL.h"
#include "Utils.h"
#include <iostream>

#include "GameTime.h"
#include "InputSystem.h"
#include "ScriptCameraControls.h"
#include "ScriptTerrain.h"
#include "Uniforms.h"

Engine* Engine::self = nullptr;

std::mutex Engine::_mutex = {};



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



Engine* Engine::Self() {
    std::lock_guard lock(_mutex);
    if (self == nullptr)
    {
        self = new Engine();
    }
    return self;
}


void Engine::FetchProjectPaths() {
    char buffer[1024];
    GetModuleFileNameA(NULL, buffer, sizeof(buffer)); // WIN 32 API for current .exe
    // std::string fullPath = buffer;
    std::filesystem::path fullPath = buffer;
    std::filesystem::path _exePath = fullPath.parent_path();
    std::filesystem::path _resourcesPat = _exePath.parent_path();
    ProjectSettings::RootAbsPath = _exePath.string();
    ProjectSettings::ResourcesAbsPath = (_resourcesPat / "Resources").string();
}


void Engine::InitEngine(std::shared_ptr<ProgramWindow> window) {
    {
        std::lock_guard lock(_mutex);
        if (isInitialized == true) {
            return;
        }
        mainWin = window;
        isInitialized = true;
        Time_Init();
        Time_SetTargetFrameRate(60);
    }
    {
        std::cout << "[Engine][Init] Loading settings" << std::endl;
        InitialReadAllConfigFiles();

        std::cout << "[Engine][Init] Loading All Shaders" << std::endl;
        UpdateShadersList(true);
    }
    {
        std::lock_guard lock(_mutex);
        std::cout << "[Engine][Init] Initializing GUI" << std::endl;
        gui.InitForSystemWindow(mainWin);
    }
    {
        std::cout << "[Engine][Init] Loading  Default Assets" << std::endl;
        std::lock_guard lock(_mutex);
        LoadDefaultMeshes();
        LoadDefaultTextures();
        InitCamera();
        InitLights();
    }
    {
        std::cout << "[Engine][Init] GL Building Render Targets" << std::endl;
        GL_BuildRenderTargets(mainWin->width, mainWin->height);
        GL_InitDefaultMaterials(assetManager);
    }
}



bool Engine::InitialReadAllConfigFiles() {
    bool errors = false;
    errors |= !ReloadProjectSettings();
    errors |= !ReloadGraphicsSettings();
    fileWatcher.SetGlobalShaderReloadCallback([](std::string name)->void {
            auto* engine = Engine::Self();
            if (engine != nullptr)
                engine->ReloadShader(name);
        });

    fileWatcher.WatchConfigFile(AssetManager::GetGlobalPath("ProjectSettings.toml"), [](std::string)-> void{
        auto* engine = Engine::Self();
        if (engine != nullptr)
            engine->ReloadProjectSettings();
    });
    fileWatcher.WatchConfigFile(AssetManager::GetGlobalPath("GraphicsSettings.toml"), [](std::string)-> void{
        auto* engine = Engine::Self();
        if (engine != nullptr)
            engine->ReloadGraphicsSettings();
    });

    // for (int i =0; i < 10; i++)
    //     std::cout << std::endl;
    // LogProjectSettings(projectSettings);

    for (int i =0; i < 10; i++)
        std::cout << std::endl;
    LogGraphicsSettings(graphicsSettings);

    // for (int i =0; i < 10; i++)
    //     std::cout << std::endl;


    return !errors;
}



bool Engine::ReloadProjectSettings() {
    std::string content;
    FileParser::ReadFileContent(AssetManager::GetGlobalPath("ProjectSettings.toml"), content);
    bool did = FileParser::ParseSettings(content, this->projectSettings);
    if (!did) {
        std::cerr << "[Engine] Failed to parse projectSettings" << std::endl;
    }
    else {
        std::cout << "[Engine] Loaded projectSettings" << std::endl;
    }
    return did;
}


bool Engine::ReloadGraphicsSettings() {
    std::string content;
    FileParser::ReadFileContent(AssetManager::GetGlobalPath("GraphicsSettings.toml"), content);
    bool did = FileParser::ParseGraphicsSettings(content, this->graphicsSettings);
    if (!did) {
        std::cerr << "[Engine] Failed to parse graphicsSettings" << std::endl;
    }
    else {
        std::cout << "[Engine] Loaded graphicsSettings" << std::endl;
    }
    return did;
}


bool Engine::ReloadShader(std::string shaderName) {
    auto shaderHandle = assetManager.FindShaderByName(shaderName.c_str());
    if (shaderHandle.IsEmpty()) {
        return false;
    }
    auto& shader = assetManager.GetShader(shaderHandle);
    i32 code = shader.Recompile();
    return code == 0;
}


void Engine::SaveProjectSettings() const {
    std::cout << "SaveProjectSettings" << std::endl;

}

void Engine::SaveGraphicsSettings() const{
    std::cout << "SaveGraphicsSettings" << std::endl;

}


void Engine::ReassignShaderHandles() {
    assetManager.shaderDefault3D = assetManager.FindShaderByName("Deferred_G_3D");
    assetManager.shaderDefault3DLight = assetManager.FindShaderByName("Deferred_L_3D");
    assetManager.shaderDefault2D = assetManager.FindShaderByName("Default2D");
    assetManager.shaderDefaultSkybox = assetManager.FindShaderByName("DefaultSkybox");
    assetManager.shaderScreenRenderTexture = assetManager.FindShaderByName("ScreenRenderTexture");
    assetManager.shaderTerrain = assetManager.FindShaderByName("Terrain_G");
    assetManager.shaderUIQuad = assetManager.FindShaderByName("UIQuad");

    assetManager.shaderSSR = assetManager.FindShaderByName("SSR");
    assetManager.shaderBloomDownsampleFirst = assetManager.FindShaderByName("BloomDownsampleFirstPass");
    assetManager.shaderBloomDownsample = assetManager.FindShaderByName("BloomDownsample");
    assetManager.shaderBloomUpSample = assetManager.FindShaderByName("BloomUpsample");
    assetManager.shaderBloomComposite = assetManager.FindShaderByName("BloomComposite");
}



bool Engine::UpdateShadersList(bool forceAll) {
    FileParser parser {};
    std::vector<FileEntry> filesList{};
    filesList.reserve(100);

    bool did = parser.ParseFileList(filesList, AssetManager::GetShadersListPath());
    if (!did) {
        std::cerr << "Failed to parse the config file ((" << std::endl;
        return false;
    }

    std::cout << "[Engine] Parsed shaders list: " << filesList.size() << std::endl;
    if (forceAll) {

        std::cout << "Force recompiling all shaders!" << std::endl;
        assetManager.shaders.ClearAll();
        for (auto& entry : filesList) {
            std::cout << "Parsing: '" << entry.name << "' Path: " << entry.path << std::endl;

            Handle h;
            Shader& shader = assetManager.shaders.GetNewObjectAndHandle(h);
            shader.SetNameAndPath(entry.name.c_str(), entry.path.c_str());
            i32 code = shader.CompileCustomShader();
            fileWatcher.WatchShader(shader);
            // std::cout << "Compiled ? " << code <<  " Name: " << shader.GetName() << " ShaderID:  " << shader.GetShaderId()<< std::endl;
        }
        ReassignShaderHandles();
    }
    else
    {
        i32 count = 0;
        for (auto& entry : filesList) {
            Handle h = assetManager.FindShaderByName(entry.name.c_str());
            if (h.IsEmpty()) {
                count++;
                Handle h;
                Shader& shader = assetManager.shaders.GetNewObjectAndHandle(h);
                shader.SetNameAndPath(entry.name.c_str(), entry.path.c_str());
                shader.CompileCustomShader();
                fileWatcher.WatchShader(shader);
            }
            else {
                std::cout << "Skipping " << entry.name << std::endl;
            }
        }
        if (count > 0) {
            ReassignShaderHandles();
        }
    }
    return true;
}


bool Engine::LoadSkybox(Skybox& skybox, const std::string& textureName, bool setAsDefaultSkybox) {
    Texture& texture = assetManager.GetNewTextureObject(skybox.textureHandle);
    bool didLoad = AssetManager::LoadCubemapSeparateAs6Texture(texture, textureName, 0);
    if (didLoad == false) {
        PRINT_ERROR("[ERROR] FAILED TO LOAD");
        assetManager.textures.FreeHandle(skybox.textureHandle);
        return false;
    }
    texture.name = textureName;
    texture.pixelFormat = Texture::TEX_FORMAT_CUBEMAP;

    Material& material = assetManager.materials.GetNewObjectAndHandle(skybox.renderData.hMaterial);
    material.texturesDefinitions.clear();
    material.SetTextureDefinition(ID_SKYBOX_CUBEMAP, skybox.textureHandle, 0);
    material.shaderName = ID_SKYBOX_SHADER_NAME;
    material.shaderHandle = assetManager.shaderDefaultSkybox;
    material.SetFloatDefinition(ID_SKYBOX_BRIGHTNESS, 1.0);
    if (setAsDefaultSkybox) {
        assetManager.skyboxTexture = skybox.textureHandle;
    }
    GL_AllocateGraphicsSkybox(skybox.renderData);
    GL_InitMaterialProperties(material, assetManager);
    return true;
}



void Engine::LoadDefaultTextures() {
    AssetManager& assets = assetManager;
    assets.CreateDefaultWhiteTexture();
    assets.CreateDefaultNormalMap();
}

void Engine::LoadDefaultMeshes() {
    auto& assets = assetManager;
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


void Engine::InitLights() {
    SET_VEC3(scene.ambientLightColor, 0.025, 0.025, 0.025);
    SET_VEC3(scene.mainLight.color, 1.0, 1.0, 1.0);
    scene.mainLight.intensity = 1.0;
    scene.mainLight.lightType = ELightType::Directional;
}

void Engine::InitCamera() {
    Camera& camera = scene.camera;
    Transform& cameraTransform = scene.transforms.GetNewObjectAndHandle(camera.transformHandle);
    Transform_Init(cameraTransform);
}



// region Scripts
void Engine::AllocateScripts() {
    SCRIPT_ALLOCATE((*this), ScriptCameraControls);
    SCRIPT_ALLOCATE((*this), ScriptTerrain);
}


void Engine::StartScripts() {
    for (auto& script : scripts) {
        script.Create(script.objectPtr);
    }

    for (auto& script : scripts) {
        script.Start(script.objectPtr);
    }
}

void Engine::ScriptsUpdate() {
    f32 dt = Time_Dt();
    for (auto& script : scripts) {
        script.Update(script.objectPtr, dt);
    }
    for (auto& script : scripts) {
        script.GuiUpdate(script.objectPtr, dt);
    }
}
//endregion




//region Main Loop

void Engine::KickStartMainLoop() {
    if (runningMainLoop) {
        return;
    }
    runningMainLoop = true;
    AllocateScripts();

    StartScripts();

    while (!(mainWin->close))
    {
        try {
            RunSingleLoop();
        }
        catch (std::exception& e) {
            std::cerr << e.what() << std::endl;
        }
    }
}


void Engine::StartFrame() {
    // Camera
    Camera& camera = scene.camera;
    camera.UpdateAspectRationWidthHeight(static_cast<f32>(mainWin->width), static_cast<f32>(mainWin->height));
    if (!camera.transformHandle.IsEmpty())
        camera.UpdateMatrices(scene.transforms.GetItemRef(camera.transformHandle));
    // GUI
    gui.StartFrame();
}

void Engine::EndFrame() {
    GL_Windows_EndFrame(*this);
    fileWatcher.CheckUpdates();
    gui.EndFrame();
    runningTime += Time_Dt();
}


void Engine::UpdateSceneTransforms(GameScene& scene) {
    std::vector<Transform>& allTransforms = scene.transforms.GetVector();
    for (Transform& temp : allTransforms) {
        Transform_UpdateMatrices(temp);
    }
}


void Engine::RunSingleLoop() {
    // printf("Frame %d, Delta: %f \n", Time_GetFrameCountInt(), Time_GetDelta());
    Time_Update();
    frameCount++;
    mainWin->ProcessEvents();
    gui.UpdateInputs();

    StartFrame();

    ScriptsUpdate();
    UpdateSceneTransforms(scene);
    GL_RenderScene(*this);

    EndFrame();
    Input_Update();
}
//endregion




//region Utils

void Engine::LogProjectSettings(ProjectSettings& settings) const{

    std::stringstream os;
    os << "EditorCamera_Move_Speed: " << settings.EditorCamera_Move_Speed  << std::endl;
    os << "EditorCamera_Rotation_Speed: " << settings.EditorCamera_Rotation_Speed  << std::endl;
    os << "EditorCamera_FOV: " << settings.EditorCamera_FOV  << std::endl;
    os << "Window_Fullscreen: " << settings.Window_Fullscreen  << std::endl;
    os << "Window_StartHeight: " << settings.Window_StartHeight  << std::endl;
    os << "Window_StartWidth: " << settings.Window_StartWidth  << std::endl;
    os << std::endl;
    std::cout << os.str();
}


void Engine::LogGraphicsSettings(GraphicsSettings& settings) const{

    std::stringstream os;
    os << "Ambient_Light_Brightness: " << settings.Ambient_Light_Brightness << std::endl;
    os << "Direct_Light_Intensity: " << settings.Direct_Light_Intensity << std::endl;
    os << "GammaValue: " << settings.GammaValue << std::endl;
    os << "ShadowsOn: " << settings.ShadowsOn << std::endl;
    os << "SkyboxOn: " << settings.SkyboxOn << std::endl;
    os << "PostProcess_On: " << settings.PostProcess_On << std::endl;
    os << "PostProcess_SSR: " << settings.PostProcess_SSR << std::endl;
    os << "PostProcess_Bloom: " << settings.PostProcess_Bloom << std::endl;
    os << "PostProcess_DOF: " << settings.PostProcess_DOF << std::endl;
    os << "PostProcess_SSAO: " << settings.PostProcess_SSAO << std::endl;
    os << "PostProcess_ToneMapping: " << settings.PostProcess_ToneMapping << std::endl;
    os << "PostProcess_BW: " << settings.PostProcess_BW << std::endl;
    os << "BloomExposure: " << settings.BloomExposure << std::endl;
    os << "BloomThreshold: " << settings.BloomThreshold << std::endl;
    os << "Ambient_Light_Color: " << settings.Ambient_Light_Color << std::endl;
    os << "Direct_Light_Color: " << settings.Direct_Light_Color << std::endl;

    os << std::endl;

    os << std::endl;
    std::cout << os.str();
}
//endregion