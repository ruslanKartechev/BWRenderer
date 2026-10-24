#include <filesystem>
#include <fstream>
#include <iostream>

#include "MyTypes.h"
#include "assimp/assimp/Importer.hpp"
#include "assimp/assimp/postprocess.h"
#include "AssetManager.h"

#include "ProjectSettings.h"
#include "RenderMesh.h"
#include "stb_image.h"
#include "Uniforms.h"
#include "Utils.h"


static const int MAX_STRCMP_ITERATIONS = 256;


std::string AssetManager::GetProjectSettingsPath() {
    auto p = std::filesystem::path("Settings.ini");
    return GetGlobalPath(p);
}


std::string AssetManager::GetShadersListPath() {
    auto p = std::filesystem::path("ShadersList.ini");
    return GetGlobalPath(p);
}
std::string AssetManager::GetGraphicsSettingsPath() {
    auto p = std::filesystem::path("GraphicsSettings.ini");
    return GetGlobalPath(p);
}
std::string AssetManager::GetWorldSettingsPath() {
    auto p = std::filesystem::path("WorldSettings.ini");
    return GetGlobalPath(p);
}

std::string AssetManager::GetGlobalPath(const std::filesystem::path& path)
{
    std::filesystem::path fullPath = (ProjectSettings::ResourcesPath);
    fullPath = fullPath / path;
    fullPath.make_preferred();
    return fullPath.string();
}

std::string AssetManager::GetGlobalPathTextures(const std::filesystem::path& path)
{
    std::filesystem::path fullPath = (ProjectSettings::ResourcesPath);
    fullPath = fullPath / "Textures" / path;
    fullPath.make_preferred();
    return fullPath.string();
}

std::string AssetManager::GetGlobalPathShader(const std::filesystem::path& path)
{
    std::filesystem::path fullPath = (ProjectSettings::ResourcesPath);
    fullPath = fullPath / "Shaders" / path;
    fullPath.make_preferred();
    return fullPath.string();
}

std::string AssetManager::GetGlobalPathModel(const std::filesystem::path& path)
{
    std::filesystem::path fullPath = (ProjectSettings::ResourcesPath);
    fullPath = fullPath / "Models" / path;
    fullPath.make_preferred();
    return fullPath.string();
}


bool AssetManager::ReadStringContent(std::string &content, const std::filesystem::path& path) {
    std::filesystem::path fullPath = (ProjectSettings::ResourcesPath);
    fullPath = fullPath / path;
    fullPath.make_preferred(); // convert slash to backslash (or vice versa)

    std::ifstream file(fullPath.string(), std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        fprintf(stderr, "Failed to load content at path: %s\n", fullPath.string().c_str());
        return false;
    }
    size_t fileSize = file.tellg();
    content.resize(fileSize);
    file.seekg(0);
    file.read(content.data(), fileSize);
    file.close();
    return true;
}



void ParseAssimpMesh(const aiMesh& ai_mesh, Mesh& out_mesh) {
    int stride = 3;
    out_mesh.startIndexVertex = 0;
    out_mesh.startIndexUV = -1;
    out_mesh.startIndexNormals = -1;
    out_mesh.startIndexColor = -1;
    out_mesh.startIndexTangent = -1;
    if(ai_mesh.HasTextureCoords(0)) {
        out_mesh.startIndexUV = stride;
        stride += 2;
    }
    if(ai_mesh.HasNormals()) {
        out_mesh.startIndexNormals = stride;
        stride += 3;
    }
    if(ai_mesh.HasVertexColors(0)) {
        out_mesh.startIndexColor = stride;
        stride += 4;
    }
    if(ai_mesh.HasTangentsAndBitangents()) {
        out_mesh.startIndexTangent = stride;
        stride += 3;
    }
    out_mesh.stride = stride;
    out_mesh.vertexDataCount = static_cast<i32>(ai_mesh.mNumVertices) * stride;
    out_mesh.vertexData = new float[out_mesh.vertexDataCount];
    int offset = 0;
    for(unsigned int i = 0; i < ai_mesh.mNumVertices; i++) {
        out_mesh.vertexData[offset++] = ai_mesh.mVertices[i].x;
        out_mesh.vertexData[offset++] = ai_mesh.mVertices[i].y;
        out_mesh.vertexData[offset++] = ai_mesh.mVertices[i].z;
        if(out_mesh.startIndexUV != -1) {
            out_mesh.vertexData[offset++] = ai_mesh.mTextureCoords[0][i].x;
            out_mesh.vertexData[offset++] = ai_mesh.mTextureCoords[0][i].y;
        }
        if(out_mesh.startIndexNormals != -1) {
            out_mesh.vertexData[offset++] = ai_mesh.mNormals[i].x;
            out_mesh.vertexData[offset++] = ai_mesh.mNormals[i].y;
            out_mesh.vertexData[offset++] = ai_mesh.mNormals[i].z;
        }
        if(out_mesh.startIndexColor != -1) {
            out_mesh.vertexData[offset++] = ai_mesh.mColors[0][i].r;
            out_mesh.vertexData[offset++] = ai_mesh.mColors[0][i].g;
            out_mesh.vertexData[offset++] = ai_mesh.mColors[0][i].b;
            out_mesh.vertexData[offset++] = ai_mesh.mColors[0][i].a;
        }
        if (out_mesh.startIndexTangent != -1) {
            out_mesh.vertexData[offset++] = ai_mesh.mTangents[i].x;
            out_mesh.vertexData[offset++] = ai_mesh.mTangents[i].y;
            out_mesh.vertexData[offset++] = ai_mesh.mTangents[i].z;
        }
    }
    out_mesh.indexCount = static_cast<i32>(ai_mesh.mNumFaces * 3);
    out_mesh.indexData = new int[out_mesh.indexCount];
    int idxOffset = 0;

    for(u32 i = 0; i < ai_mesh.mNumFaces; i++) {

        const aiFace& face = ai_mesh.mFaces[i];
        for(u32 j = 0; j < face.mNumIndices; j++) {
            out_mesh.indexData[idxOffset++] = face.mIndices[j];
        }
    }
}


Handle AssetManager::ParseIntoRenderObject(const aiNode* node, const aiScene& aiScene, GameScene& gameScene) {
    Handle objHandle {0,0};
    RenderObject& renderObject = gameScene.renderObjects.GetNewObjectAndHandle(objHandle);
    Transform& objTransform = gameScene.transforms.GetNewObjectAndHandle(renderObject.hTransform);
    Transform_Init(objTransform);

    renderObject.renderMeshes.resize(node->mNumMeshes);
    renderObject.name = std::string(node->mName.C_Str());

    size_t renderMeshCount = 0;
    for (size_t i = 0; i < node->mNumMeshes; i++) {
        u32* nodeMeshes = node->mMeshes;
        u32 idx = nodeMeshes[i];
        if (aiScene.mMeshes[idx] == nullptr) {
            continue;
        }
        aiMesh& aiMesh = *aiScene.mMeshes[idx];

        Handle hMesh = {0,0};
        Mesh& gameMesh = meshes.GetNewObjectAndHandle(hMesh);
        gameMesh.name = std::string(aiMesh.mName.C_Str());
        ParseAssimpMesh(aiMesh, gameMesh);

        renderMeshCount++;
        if (renderObject.renderMeshes.size() < renderMeshCount) {
            renderObject.renderMeshes.resize(renderMeshCount);
        }
        RenderMesh& renderData = renderObject.renderMeshes[renderMeshCount-1];
        renderData.hMesh = hMesh;
    }
    return objHandle;
}

bool AssetManager::ParseSceneRecursive(const aiNode* node, const aiScene& aiScene, GameScene& gameScene, std::vector<Handle>& newHandles) {
    if(node->mNumMeshes > 0) {
        Handle newObjHandle = ParseIntoRenderObject(node, aiScene, gameScene);
        newHandles.push_back(newObjHandle);
    }
    for (size_t i = 0; i < node->mNumChildren; i++) {
        ParseSceneRecursive(node->mChildren[i], aiScene, gameScene, newHandles);
    }
    return true;
}


bool AssetManager::ParseIntoObjectDefinition(const aiNode* node, const aiScene& aiScene, ObjectDefinition& definition) {

    size_t renderMeshCount = 0;
    definition.name = std::string(node->mName.C_Str());
    for (size_t i = 0; i < node->mNumMeshes; i++) {
        u32* nodeMeshes = node->mMeshes;
        u32 idx = nodeMeshes[i];
        if (aiScene.mMeshes[idx] == nullptr) {
            continue;
        }
        aiMesh& aiMesh = *aiScene.mMeshes[idx];

        Handle hMesh = {0,0};
        Mesh& gameMesh = meshes.GetNewObjectAndHandle(hMesh);
        gameMesh.name = std::string(aiMesh.mName.C_Str());
        ParseAssimpMesh(aiMesh, gameMesh);
        definition.Meshes.push_back(hMesh);
        renderMeshCount++;
    }
    return true;
}

/// Parses the first non-empty mesh only
bool AssetManager::ParseDefinitionsRecursive(aiNode* node, const aiScene& aiScene,
                    std::vector<ObjectDefinition>& definitions) {

    if(node->mNumMeshes > 0) {
        definitions.emplace_back();
        auto& newObj = definitions[definitions.size()-1];
        ParseIntoObjectDefinition(node, aiScene, newObj);
    }
    for (size_t i = 0; i < node->mNumChildren; i++) {
        ParseDefinitionsRecursive(node->mChildren[i], aiScene, definitions);
    }
    return true;
}


int AssetManager::LoadObjectDefinitions(const std::filesystem::path path, std::vector<ObjectDefinition>& definitions){

    auto filePath = GetGlobalPathModel(path);
    Assimp::Importer importer;
    const aiScene* scene = importer.ReadFile(filePath, aiProcess_Triangulate
        | aiProcess_FlipUVs
        | aiProcess_GenSmoothNormals
        | aiProcess_CalcTangentSpace);

    if (scene == nullptr) {
        std::cerr << "FAILED TO LOAD SCENE" << std::endl;
        return 1;
    }
    if (scene->mRootNode == nullptr) {
        std::cerr << "The root node is null!" << std::endl;
        return 2;
    }
    ParseDefinitionsRecursive(scene->mRootNode, *scene, definitions);
    return 0;
}



Shader& AssetManager::GetDefault3D() {
    // printf("[SR]  Shader RETURNING %d, %d\n", default3D.index, default3D.generation);
    return shaders.GetItemRef(shaderDefault3D);
}

Shader& AssetManager::GetDefault2D() {
    // printf("[SR] Shader RETURNING %d, %d\n", default2D.index, default2D.generation);
    return shaders.GetItemRef(shaderDefault2D);
}
Shader& AssetManager::GetSkyboxDefault() {
    return shaders.GetItemRef(shaderDefaultSkybox);
}
Shader& AssetManager::GetFallback() {
    return shaders.GetItemRef(shaderFallback);
}
Shader& AssetManager::GetScreenRenderTextureShader() {
    return shaders.GetItemRef(shaderScreenRenderTexture);
}
Shader& AssetManager::GetShader(Handle h) {
    return shaders.GetItemRef(h);
}
Shader& AssetManager::GetShaderSSR() {
    return shaders.GetItemRef(shaderSSR);
}


// region Textures

Texture& AssetManager::GetNewTextureObject(Handle& outHandle) {
    auto& texture = textures.GetNewObjectAndHandle(outHandle);
    texture.isLoaded = false;
    return texture;
}



bool AssetManager::LoadTextureAtPath(Texture &texture, const std::filesystem::path& path, bool uploadToGPU) {
    int sizeX = 0;
    int sizeY = 0;
    int nrChannels = 0;
    texture.name = path.filename().string();
    texture.isLoaded = false;
    texture.FreeData();

    std::string assetPath = GetGlobalPathTextures(path);
    u8* ptr = stbi_load(assetPath.c_str(), &sizeX, &sizeY, &nrChannels, 4);
    if (ptr == nullptr) {
        std::cerr << "[Assets] Failed to read pixels! " << assetPath  << std::endl;
        return false;
    }
    texture.width = sizeX;
    texture.height = sizeY;
    texture.channels = nrChannels;
    texture.SetPixelFormat(Texture::TEX_FORMAT_sRGB32);
    texture.SetBytePixelsPtr(ptr);
    texture.isLoaded = true;
    if (uploadToGPU) {
        texture.UploadNewTextureToGL(true);
    }
    return true;
}

bool AssetManager::LoadCubemapSeparateAs6Texture(Texture& texture, const std::filesystem::path& basePath, i32 format)
{
    std::string formatEnding = ".png";
    switch(format) {
        case 1:
            formatEnding = ".jpg";
            break;
        case 2:
            formatEnding = ".tga";
            break;
    }
    std::vector<std::filesystem::path> list {};
    list.resize(6);
    list[0] = GetGlobalPathTextures( std::filesystem::path(basePath) / ("nx" + formatEnding) );
    list[1] = GetGlobalPathTextures( std::filesystem::path(basePath) / ("px" + formatEnding) );
    list[2] = GetGlobalPathTextures( std::filesystem::path(basePath) / ("py" + formatEnding) );
    list[3] = GetGlobalPathTextures( std::filesystem::path(basePath) / ("ny" + formatEnding) );
    list[4] = GetGlobalPathTextures( std::filesystem::path(basePath) / ("nz" + formatEnding) );
    list[5] = GetGlobalPathTextures( std::filesystem::path(basePath) / ("pz" + formatEnding) );
    return LoadTextureCubeMap6Face(texture, list);
}

bool AssetManager::LoadTextureCubeMap6Face(Texture& texture, const std::vector<std::filesystem::path>& facePaths) {
    bool didLoad = true;

    if (facePaths.size() != 6) {
        texture.isLoaded = false;
        PRINT_ERROR("[Assets] Possible error. Cubemap sides count is not 6");
        return false;
    }

    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    texture.graphicsID = textureID;
    texture.isLoaded = true;
    texture.SetPixelFormat(Texture::TEX_FORMAT_CUBEMAP);

    stbi_set_flip_vertically_on_load(false);

    size_t count = facePaths.size();
    for (size_t i = 0; i < count; i++) {
        i32 width, height, nrChannels;
        unsigned char* pixelData = stbi_load(facePaths[i].string().c_str(), &width, &height, &nrChannels, 0);
        if (pixelData != nullptr) {
            // OpenGL enum go like: (Right, Left, Top, Bottom, Front, Back)
            GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, pixelData);
            stbi_image_free(pixelData);
        }
        else {
            PRINT_ERROR2("[Assets] Failed to load cubemap texture at:  ", facePaths[i]);
            didLoad = false;
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return didLoad;
}



void AssetManager::CreateDefaultNormalMap() {
    constexpr i32 dimensions = 4;
    Texture& texture = GetNewTextureObject(defaultNormal);
    texture.GenerateDefaultNormalTexture(dimensions);
    texture.name = TEXTURE_NAME_DEFAULT_NORMAL;
}

void AssetManager::CreateDefaultWhiteTexture() {
    constexpr i32 dim = 4;
    Texture& texture = GetNewTextureObject(defaultWhiteTexture);
    texture.GenerateDefaultWhiteTexture(dim);
    texture.name = TEXTURE_NAME_DEFAULT_WHITE;

}
//endregion



// region Find By Name
Handle AssetManager::FindTextureByName(const char* name) {
    auto& vec = textures.GetVector();
    i32 idx = 0;
    for (auto& obj : vec) {

        if (obj.name.empty()) {
            continue;
        }
        if (std::strncmp(obj.name.c_str(), name, MAX_STRCMP_ITERATIONS) == 0) {

            return Handle(idx, textures.GetGenerationFor(idx));
        }
        idx++;
    }
    PRINT_ERROR2("[Assets] 404 Texture: ", name);
    return Handle(0,0);
}


Handle AssetManager::FindShaderByName(const char* name) {
    auto& vec = shaders.GetVector();
    i32 idx = 0;
    for (auto& obj : vec) {
        if (std::strncmp(obj.GetName().c_str(), name, MAX_STRCMP_ITERATIONS) == 0) {
            return Handle(idx, shaders.GetGenerationFor(idx));
        }
        idx++;
    }
    PRINT_ERROR2("[Assets] 404 Shader: ", name);
    return Handle(0,0);
}


Handle AssetManager::FindMeshByName(const char* name)
{
    auto& vec = meshes.GetVector();
    i32 idx = 0;
    for (auto& obj : vec) {
        if (std::strncmp(obj.name.c_str(), name, MAX_STRCMP_ITERATIONS) == 0) {
            return Handle(idx, meshes.GetGenerationFor(idx));
        }
        idx++;
    }
    PRINT_ERROR2("[Assets] 404 Mesh: ", name);
    return Handle(0,0);
}
// endregion
