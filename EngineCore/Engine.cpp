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
static const char* MAT_FILE_EXT = ".toml";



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
        GL_InitDefaultMaterials(assets);
    }
}



bool Engine::InitialReadAllConfigFiles() {
    bool errors = false;
    errors |= !ReloadProjectSettings();
    errors |= !ReloadGraphicsSettings();
    fileWatcher.SetGlobalShaderReloadCallback([](std::string name)->void {
            auto* engine = Engine::Self();
            if (engine != nullptr)
                engine->OnShaderReloaded(name);
        });

    fileWatcher.WatchFile(AssetManager::GetGlobalPath("ProjectSettings.toml"), [](std::string)-> void{
        auto* engine = Engine::Self();
        if (engine != nullptr)
            engine->ReloadProjectSettings();
    });
    fileWatcher.WatchFile(AssetManager::GetGlobalPath("GraphicsSettings.toml"), [](std::string)-> void{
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


bool Engine::OnShaderReloaded(std::string shaderName) {
    auto shaderHandle = assets.FindShaderByName(shaderName.c_str());
    if (shaderHandle.IsEmpty()) {
        return false;
    }
    auto& shader = assets.GetShader(shaderHandle);
    if (assets.shaders.IsNullItem(shader)) {
        return false;
    }
    i32 code = shader.Recompile();
    return code == 0;
}


void Engine::OnMaterialReloaded(const std::string& fullPath) {
    std::cout << "[Engine] Material Reloaded: " << fullPath << std::endl;

    std::filesystem::path configPath = std::filesystem::path(fullPath);
    const std::string name = configPath.filename().replace_extension().string();
    auto handle = assets.FindMaterialByName(name.c_str());
    if (handle.IsEmpty()) {
        std::cout << "Failed to find material: " << fullPath << std::endl;
        return;
    }
    Material& material = assets.materials.GetItemRef(handle);
    if (assets.materials.IsNullItem(material)) {
        std::cout << "404 material ref" << std::endl;
        return;
    }
    // std::cout << "[Engine] Updating material properties" << std::endl;
    std::string content{};
    FileParser::ReadFileContent(configPath.string(), content);
    FileParser::ParseMaterial(content, material);
    GL_InitMaterialProperties(material,assets);

}


void Engine::SaveProjectSettings() const {
    std::cout << "SaveProjectSettings" << std::endl;

}

void Engine::SaveGraphicsSettings() const{
    std::cout << "SaveGraphicsSettings" << std::endl;

}


void Engine::ReassignShaderHandles() {
    assets.shaderDefault3D = assets.FindShaderByName("Deferred_G_3D");
    assets.shaderLightingModel = assets.FindShaderByName("Deferred_L_3D");
    assets.shaderDefault2D = assets.FindShaderByName("Default2D");
    assets.shaderScreenRenderTexture = assets.FindShaderByName("ScreenRenderTexture");
    assets.shaderTerrain = assets.FindShaderByName("Terrain_G");
    assets.shaderUIQuad = assets.FindShaderByName("UIQuad");

    assets.shaderDebug_Albedo = assets.FindShaderByName("Debug_Albedo");
    assets.shaderDebug_UV = assets.FindShaderByName("Debug_UV");
    assets.shaderDebug_Normals = assets.FindShaderByName("Debug_Normals");
    assets.shaderDebug_AO = assets.FindShaderByName("Debug_AO");
    assets.shaderDebug_Roughness = assets.FindShaderByName("Debug_Roughness");
    assets.shaderDebug_Metallic = assets.FindShaderByName("Debug_Metallic");
    assets.shaderDirect_Light_Only = assets.FindShaderByName("Direct_Light_Only");
    assets.shaderAdditional_Lights_Only = assets.FindShaderByName("Additional_Lights_Only");

    assets.shaderSSR = assets.FindShaderByName("SSR");
    assets.shaderBloomDownsampleFirst = assets.FindShaderByName("BloomDownsampleFirstPass");
    assets.shaderBloomDownsample = assets.FindShaderByName("BloomDownsample");
    assets.shaderBloomUpSample = assets.FindShaderByName("BloomUpsample");
    assets.shaderBloomComposite = assets.FindShaderByName("BloomComposite");
}



bool Engine::UpdateShadersList(bool forceAll) {
    std::vector<ShaderEntry> filesList{};
    filesList.reserve(100);

    std::string fileContent {};
    fileContent.reserve(1000);
    FileParser::ReadFileContent(AssetManager::GetShadersListPath(), fileContent);
    bool did = FileParser::ParseShaderCompileList(fileContent, filesList);
    if (!did) {
        std::cerr << "Failed to parse the config file ((" << std::endl;
        return false;
    }

    std::cout << "[Engine] Parsed shaders list: " << filesList.size() << std::endl;
    if (forceAll) {

        std::cout << "Force recompiling all shaders!" << std::endl;
        for (auto& item : filesList) {
            std::cout << item.name << std::endl;
        }
        assets.shaders.ClearAll();
        for (auto& entry : filesList) {
            Handle h;
            Shader& shader = assets.shaders.GetNewObjectAndHandle(h);
            shader.SetDefines(entry.defines);
            shader.SetNameAndPath(entry.name.c_str(), entry.path.c_str());
            shader.CompileCustomShader();
            fileWatcher.WatchShader(shader);
        }
        ReassignShaderHandles();
    }
    else
    {
        i32 count = 0;
        for (auto& entry : filesList) {
            Handle h = assets.FindShaderByName(entry.name.c_str());
            if (h.IsEmpty()) { // this is a new shader
                count++;
                Handle h;
                Shader& shader = assets.shaders.GetNewObjectAndHandle(h);
                shader.SetDefines(entry.defines);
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


bool Engine::LoadSkybox(Skybox& skybox, const std::string& materialName, bool setAsDefaultSkybox) {

    GL_AllocateGraphicsSkybox(skybox.mesh);
    skybox.mesh.hMaterial = LoadAndTrackMaterial(materialName.c_str());

    // Texture& texture = assets.GetNewTextureObject(skybox.hTexture);
    // bool didLoad = AssetManager::LoadCubemapSeparateAs6Texture(texture, materialName, 0);
    // if (didLoad == false) {
    //     PRINT_ERROR("[ERROR] FAILED TO LOAD");
    //     assets.textures.FreeHandle(skybox.hTexture);
    //     return false;
    // }
    // texture.name = materialName;
    // texture.pixelFormat = Texture::TEX_FORMAT_CUBEMAP_RGB8;

    // Material& material = assets.materials.GetNewObjectAndHandle(skybox.mesh.hMaterial);
    // material.textureHandleDefinition.clear();
    // material.SetTextureDefinitionHandle(ID_SKYBOX_CUBEMAP, skybox.hTexture, 0);
    // material.shaderName = Shader_Skybox;
    // material.shaderHandle = assets.shaderDefaultSkybox;
    // material.SetFloatDefinition(ID_SKYBOX_BRIGHTNESS, 1.0);
    // GL_InitMaterialProperties(material, assets);
    return true;
}



void Engine::LoadDefaultTextures() {
    CreateDefaultWhiteTexture();
    CreateDefaultNormalMap();
    CreateDefaultORM();
}


void Engine::LoadDefaultMeshes() {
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

    if (scene.sunLights.empty()) {
        scene.sunLights.emplace_back(SunLight());
    }
    scene.sunLights[0].light.colorIntensity = vector4(1.0,1.0,1.0,1.0);

    const f32 ambient = 0.01;
    SET_VEC4(scene.ambientLightColor, ambient,ambient,ambient,ambient);
}

void Engine::InitCamera() {
    Camera& camera = scene.camera;
    Transform& cameraTransform = scene.transforms.GetNewObjectAndHandle(camera.transformHandle);
    Transform_Init(cameraTransform);
}




//region Material
void Engine::TrackMaterial(Material& material) {
    if (material.name.empty()) {
        std::cout << "can't Track material with empty name" << std::endl;
        return;
    }
    fileWatcher.WatchFile(AssetManager::GetGlobalPathMaterial(material.name + MAT_FILE_EXT), [](std::string path)->void{
        auto engine = Engine::Self();
        if (engine == nullptr) {
            return;
        }
        engine->OnMaterialReloaded(path);
    });
}


void Engine::TrackMaterialHandle(MaterialHandle handle) {
    auto& mat = assets.materials.GetItemRef(handle);
    if (assets.materials.IsNullItem(mat)) {
        return;
    }
    TrackMaterial(mat);
}


void Engine::TrackMaterialName(std::string materialName) {
    Handle handle = assets.FindMaterialByName(materialName.c_str());
    auto& mat = assets.materials.GetItemRef(handle);
    if (assets.materials.IsNullItem(mat)) {
        return;
    }
    TrackMaterial(mat);
}



Handle Engine::LoadAndTrackMaterial(const char* matName) {
    Handle h{};
    Material& mat = assets.materials.GetNewObjectAndHandle(h);
    if (assets.materials.IsNullItem(mat)) {
        return {0,0};
    }
    mat.name = matName;
    ReloadMaterial(mat);
    TrackMaterial(mat);
    return h;
}


TextureHandle Engine::GetDefaultTextureHandle(const std::string& str) const {
    if (iequals(str, ID_ORM_MAP)) {
        return assets.defaultORMTexture;
    }
    if (iequals(str, ID_NORMAL_MAP)) {
        return assets.defaultNormalTexture;
    }
    return assets.defaultWhiteTexture;
}




void Engine::VerifyLightingModelMandatoryProperties(Material& material) const {
    if (material.shaderHandle.IsEmpty()) {
        std::cout << "[Engine] VerifyLightingModelMandatoryProperties shader is empty!" <<std::endl;
        return;
    }
    if (material.shaderHandle == assets.shaderDefault3D) {
        // std::cout << "[Engine] -- Settings default value for maps!!" << std::endl;
        material.AddTextureDefinitionIfNone(ID_BASE_MAP, assets.defaultWhiteTexture, 0);
        material.AddTextureDefinitionIfNone(ID_NORMAL_MAP, assets.defaultNormalTexture, 1);
        material.AddTextureDefinitionIfNone(ID_ORM_MAP, assets.defaultORMTexture, 2);
    }
}

Handle Engine::CreateORMTexture() {
    Handle h {};
    auto& tex = assets.textures.GetNewObjectAndHandle(h);
    tex.pixelFormat = Texture::TEX_FORMAT_LINEAR_RGB8;
    tex.name = ID_ORM_MAP;
    return h;
}

void Engine::ReloadMaterial(Material& material) {
    if (material.name.empty()) {
        std::cerr << "Can't reload material with empty name!" << std::endl;
        return;
    }

    std::filesystem::path sp = std::filesystem::path(AssetManager::GetGlobalPathMaterial(material.name + MAT_FILE_EXT));
    std::string content{};
    bool didRead = FileParser::ReadFileContent(sp.string(), content);
    if (!didRead) {
        std::cerr << "Failed to read material" << std::endl;
        return;
    }
    bool didParse = FileParser::ParseMaterial(content, material);
    if (!didParse) {
        std::cerr << "Failed to parse the material" << std::endl;
        return;
    }
    std::cout << "\n\n\n[Engine]Reloading material " << material.name << std::endl;
    if (material.shaderHandle.IsEmpty()) {
        material.shaderHandle = assets.FindShaderByName(material.shaderName.c_str());
    }

//region Trying to load missing textures
    for (auto& texDef : material.textureRawDefinitions) {
        // Texture Array 2D
        if (!texDef.arrayPaths.empty())
        {
            auto foundHandle = assets.FindTextureByName(texDef.propertyName.c_str());
            if (!foundHandle.IsEmpty()) {
                continue;
            }
            Handle newHandle{};
            Texture& texture = assets.textures.GetNewObjectAndHandle(newHandle);
            if (assets.textures.IsNullItem(texture)) {
                break;
            }
            texture.name = texDef.propertyName;
            AssetManager::LoadTextureArray(texture, texDef.arrayPaths, texDef.format, 8.0f, true);
        }
        // Plane 2D Texture
        else if (!texDef.path.empty())
        {
            auto path = std::filesystem::path(texDef.path);
            auto name = path.filename().replace_extension().string();
            TextureHandle foundHandle = assets.FindTextureByName(name.c_str());
            if (!foundHandle.IsEmpty()) // texture found
                continue;
            if (!path.has_extension())
                continue;

            TextureHandle newHandle {};
            Texture& texture = assets.textures.GetNewObjectAndHandle(newHandle);
            if (assets.textures.IsNullItem(texture)) {
                break;
            }
            texture.name = name;
            AssetManager::LoadTextureOfFormatAtPath(texture, path, texDef.format, false);
        }
        // Empty path or name
        else
        {
        }
    }
//endregion


//region Copying Raw definitions to Handle definitions
    for (auto i = 0; i < material.textureRawDefinitions.size(); i++)
    {
        const auto& deff = material.textureRawDefinitions[i];
        TextureHandle tHandle {0,0};
        if (!deff.arrayPaths.empty()) {
            tHandle = assets.FindTextureByName(deff.propertyName.c_str());
        }
        else {
            if (!deff.path.empty()) {
                tHandle = assets.FindTextureByName(deff.path.filename().replace_extension().string().c_str());
            }
        }
        if (tHandle.IsEmpty()) {
            // std::cout<<"\t\t Empty ((: "<<deff.propertyName<<std::endl;
            tHandle.Copy(GetDefaultTextureHandle(deff.propertyName));
        }
        else {
            // std::cout<<"\t\t Found Texture: "<<deff.propertyName<<" ("<<tHandle.index<<", "<<tHandle.generation<<")"<<std::endl;
        }
        material.AddTextureDefinitionIfNone(deff.propertyName, tHandle, deff.binding);
        material.textures.emplace_back(deff.binding, HandleBindingPair(tHandle, deff.binding));
    }
//endregion


//region Combine 3-AO,Rough,Metallic into a single ORM texture if needed
    bool hasORMTexture = material.ContainsTextureDefinition(ID_ORM_MAP);
    if (!hasORMTexture) {
        bool createdORM = false;
        Handle texOrm {};
        for (auto& deff : material.textureHandleDefinition) {
            if (deff.first == ID_AO_MAP) {
                if (!createdORM) {
                    createdORM = true;
                    texOrm = CreateORMTexture();
                }
                Texture& srcTexture = assets.textures.GetItemRef(deff.second.assetHandle);
                Texture& ormTexture = assets.textures.GetItemRef(texOrm);
                ormTexture.SetAOChannel(srcTexture);
            }
            else if (deff.first == ID_ROUGHNESS_MAP) {
                if (!createdORM) {
                    createdORM = true;
                    texOrm = CreateORMTexture();
                }
                Texture& srcTexture = assets.textures.GetItemRef(deff.second.assetHandle);
                Texture& ormTexture = assets.textures.GetItemRef(texOrm);
                ormTexture.SetRoughnessChannel(srcTexture);
            }
            else if (deff.first == ID_METALLIC_MAP) {
                if (!createdORM) {
                    createdORM = true;
                    texOrm = CreateORMTexture();
                }
                Texture& srcTexture = assets.textures.GetItemRef(deff.second.assetHandle);
                Texture& ormTexture = assets.textures.GetItemRef(texOrm);
                ormTexture.SetMetallicChannel(srcTexture);
            }
        }
        if (createdORM) {
            material.AddTextureDefinitionIfNone(ID_ORM_MAP, texOrm, BINDING_ORM_TEXTURE);
            material.textures.emplace_back(BINDING_ORM_TEXTURE, HandleBindingPair(texOrm, BINDING_ORM_TEXTURE));
        }

    }
    //endregion


    for (auto& texHandles : material.textureHandleDefinition) {
        if (texHandles.second.assetHandle.IsEmpty()) {
            continue;
        }
        auto& texture = assets.textures.GetItemRef(texHandles.second.assetHandle);
        if (!texture.isUploaded) {
            std::cout<<"+ uploading + " << texture.name <<std::endl;
            texture.ReuploadTextureToGL(true);
        }
    }

    material.textureRawDefinitions.clear();
    VerifyLightingModelMandatoryProperties(material);
    GL_InitMaterialProperties(material, assets);
}


void Engine::ReloadMaterial(MaterialHandle handle) {
    if (handle.IsEmpty()) {
        return;
    }
    auto& mat = assets.materials.GetItemRef(handle);
    if (assets.materials.IsNullItem(mat)) {
        std::cerr << "Failed to find material" << std::endl;
        return;
    }
    ReloadMaterial(mat);
}


void Engine::ReloadMaterial(std::string materialName) {
    auto handle = assets.FindMaterialByName(materialName.c_str());
    if (handle.IsEmpty()) {
        std::cerr << "Failed to find material" << std::endl;
        return;
    }
    auto& mat = assets.materials.GetItemRef(handle);
    if (assets.materials.IsNullItem(mat)) {
        return;
    }
    ReloadMaterial(mat);
}

//endregion



//region Defaults
void Engine::CreateDefaultNormalMap() {
    constexpr i32 dimensions = 4;
    Texture& texture = assets.GetNewTextureObject(assets.defaultNormalTexture);
    texture.GenerateDefaultNormalTexture(dimensions, 3, true);
    texture.name = TEX_NAME_DEFAULT_NORMAL;
}

void Engine::CreateDefaultWhiteTexture() {
    constexpr i32 dimensions = 4;
    Texture& texture = assets.GetNewTextureObject(assets.defaultWhiteTexture);
    texture.GenerateDefaultWhiteTexture(dimensions, true);
    texture.name = TEX_NAME_DEFAULT_WHITE;
}
void Engine::CreateDefaultORM() {
    constexpr i32 dimensions = 4;
    Texture& texture = assets.GetNewTextureObject(assets.defaultORMTexture);
    texture.GenerateDefaultORMTexture(dimensions, true);
    texture.name = TEX_NAME_DEFAULT_ORM;
}
//endregion



//region Parsing
bool Engine::ReadAndParseTerrainConfig(const std::string& path) {
    std::string content {};
    bool didRead = FileParser::ReadFileContent(path, content);
    if (!didRead) {
        return false;
    }
    auto& config = scene.terrain.config;
    bool didParse = FileParser::ParseTerrainConfig(content, config);
    if (!didParse) {
        return false;
    }
    return true;
}


bool Engine::ReadAndParseWindConfig(const std::string& path) {
    std::string content {};
    bool didRead = FileParser::ReadFileContent(path, content);
    if (!didRead) {
        return false;
    }
    WindSettings& config = scene.windSettings;
    bool didParse = FileParser::ParseWindConfig(content, config);
    if (!didParse) {
        return false;
    }
    return true;
}


//endregion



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
    if (graphicsSettings.ForceSceneColorOverride)
    {
        CopyVector4IntoGLM4(graphicsSettings.Ambient_Light_Color, scene.ambientLightColor);
        if (!scene.sunLights.empty()) {
            scene.sunLights[0].light.colorIntensity = graphicsSettings.Direct_Light_Color;
        }
    }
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
    os << "Ambient_Light_Brightness: " << settings.Ambient_Light_Color.w << std::endl;
    os << "Direct_Light_Intensity: " << settings.Direct_Light_Color.w << std::endl;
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