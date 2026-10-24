#include "Engine.h"
#include "FileParser.h"
#include "GraphicsGL.h"
#include "Utils.h"
#include <iostream>
#include "Uniforms.h"

Engine* Engine::self = nullptr;
std::mutex Engine::_mutex = {};

Engine* Engine::Self() {
    std::lock_guard lock(_mutex);
    if (self == nullptr)
    {
        self = new Engine();
    }
    return self;
}



bool Engine::UpdateSettings() {
    FileParser parser {};
    bool did = parser.ParseFileKeyValue(AssetManager::GetProjectSettingsPath());
    if (!did) {
        std::cerr << "Failed to parse the config file ((" << std::endl;
        return false;
    }
    parser.ParseSettings(Engine::Self()->settings);
    std::cout << "[Engine] Parsed project settings file!" << std::endl;
    return true;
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
    else {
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

