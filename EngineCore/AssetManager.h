#pragma once
#include <string>
#include "Material.h"
#include "Texture.h"
#include "Handle.h"
#include "GameScene.h"
#include "assimp/scene.h"
#include "Shader.h"
#include "Mesh.h"

class AssetManager {
public:

    // Default Shaders
    ShaderHandle shaderDefault3D;
    ShaderHandle shaderLightingModel;

    ShaderHandle shaderDefault2D;
    ShaderHandle shaderFallback;
    ShaderHandle shaderLightDebug;
    ShaderHandle shaderScreenRenderTexture;
    ShaderHandle shaderTerrain;
    ShaderHandle shaderUIQuad;

    // Dev
    ShaderHandle shaderDebug_Albedo;
    ShaderHandle shaderDebug_UV;
    ShaderHandle shaderDebug_Normals;
    ShaderHandle shaderDebug_AO;
    ShaderHandle shaderDebug_Roughness;
    ShaderHandle shaderDebug_Metallic;
    ShaderHandle shaderDirect_Light_Only;
    ShaderHandle shaderAdditional_Lights_Only;

    // Post Process Shaders
    ShaderHandle shaderSSR;
    ShaderHandle shaderBloomDownsampleFirst;
    ShaderHandle shaderBloomDownsample;
    ShaderHandle shaderBloomUpSample;
    ShaderHandle shaderBloomComposite;
    ShaderHandle shaderBlur;
    ShaderHandle shaderColorCorrection;
    
    // Default Materials
    MaterialHandle materialDebug;
    MaterialHandle materialUIQuad;
    MaterialHandle materialUIQuadSingleChannel;
    MaterialHandle materialDefault3d;
    MaterialHandle materialBiom;


    // Default meshes
    MeshHandle meshCube;
    MeshHandle meshSphere;
    MeshHandle meshCapsule;
    MeshHandle meshPlane;
    MeshHandle meshQuad;
    MeshHandle meshPyramid;
    MeshHandle meshDonut;
    MeshHandle meshCutCone;

    // Default Textures
    TextureHandle defaultWhiteTexture = {};
    TextureHandle defaultNormalTexture = {};
    TextureHandle defaultORMTexture = {};

    // Per-type data storage
    SlotMap<Shader> shaders = {};
    SlotMap<Material> materials = {};
    SlotMap<Texture> textures = {};
    SlotMap<Mesh> meshes = {};

    static std::string GetGlobalPath(const std::filesystem::path& path);

    static std::string GetShadersListPath();

    static std::string GetGlobalPathTextures(const std::filesystem::path& path);

    static std::string GetGlobalPathShader(const std::filesystem::path& path);

    static std::string GetGlobalPathMaterial(const std::filesystem::path& path);

    static std::string GetGlobalPathModel(const std::filesystem::path& path);

    static bool ReadStringContent(std::string& content, const std::filesystem::path& path);

    int LoadObjectDefinitions(const std::filesystem::path path, std::vector<ObjectDefinition>& newMeshHandles);

    /**
     * @param texture reference to a pre-allocated texture Object
     * @param relativePath Path to file relative in Resources Folder
     * @param uploadToGPU Upload immediately to GPU memory (GL) and free CPU resources ?
     * @return true if successfully read the file, false otherwise
     */
    static bool LoadTextureAtPath(Texture& texture, const std::filesystem::path& path, bool uploadToGPU);
    static bool LoadTextureOfFormatAtPath(Texture& texture, const std::filesystem::path& path, i32 format, bool uploadToGPU);

    /**
  * @param texture reference to a pre-allocated texture Object
  * Example: "Textures/Skybox" + nx/ny/nz/px/py/pz .(format type)
  * Format: 0-png, 1-jpg, 2-tga
  * @return true if successfully read the file, false otherwise
  */
    static bool LoadCubemapSeparateAs6Texture(Texture& texture, const std::filesystem::path& basePath, const char* formatEnding);

    static bool LoadTextureCubeMap6Face(Texture& texture, const std::vector<std::filesystem::path>& facePaths);

    static bool LoadTextureArray(Texture& textureArray, const std::vector<std::filesystem::path>& relativePaths, i32 format, f32 anisoLevel, bool generateMipmaps);

    Texture& GetNewTextureObject(Handle& outHandle);


    Shader& GetDefault3D();
    Shader& GetDefault2D();
    Shader& GetFallback();
    Shader& GetScreenRenderTextureShader();
    Shader& GetShader(Handle h);
    Shader& GetShaderSSR();
    Shader& GetShaderBloom();

    TextureHandle FindTextureByName(const char* name);
    ShaderHandle FindShaderByName(const char* name);
    MeshHandle FindMeshByName(const char* name);
    MaterialHandle FindMaterialByName(const char* name);


private:
    Handle ParseIntoRenderObject(const aiNode* node, const aiScene& aiScene, GameScene& gameScene);
    bool ParseSceneRecursive(const aiNode* node, const aiScene& aiScene, GameScene& gameScene, std::vector<Handle>& newHandles);

    bool ParseIntoObjectDefinition(const aiNode* node, const aiScene& aiScene, ObjectDefinition& definition);
    bool ParseDefinitionsRecursive(aiNode* node, const aiScene& aiScene, std::vector<ObjectDefinition>& definitions);
};


