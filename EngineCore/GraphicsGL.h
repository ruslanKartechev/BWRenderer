#pragma once
#include "RenderObject.h"
#include "Material.h"
#include "GameScene.h"
#include "AssetManager.h"
#include "ProjectSettings.h"
#include "Engine.h"
#include "Instancing.h"
#include "Terrain.h"
#include "UIObject.h"


struct RenderTarget {
    i32 width;
    i32 height;

    /// G-Buffer for deferred pipeline. Main render buffer for forward pipeline
    GLuint mainFB;
    GLuint depthTexture;
    GLuint colorTexture;
    GLuint normalTexture;

    // GLuint rbo;
    GLuint quadVAO;
    GLuint quadVBO;
};

struct BloomMipmap {
    GLuint fbo {0};
    GLuint texture {0};
    float sizeX {1};
    float sizeY {1};

};

struct PostProcessStack {
    GLuint postProcessA_FB {0};
    GLuint postProcessA_Texture {0};
    GLuint postProcessA_DepthTex {0};

    GLuint postProcessB_FB {0};
    GLuint postProcessB_Texture {0};
    GLuint postProcessB_DepthTex {0};

    std::vector<BloomMipmap> bloomMipmaps {};
};


// region Materials
void GL_InitMaterialProperties(Material& material, AssetManager& assets);
void GL_InitDefaultMaterials(AssetManager& assets);
void GL_InitMaterialParametersDefault3D(Material& material, AssetManager& assets);
// endregion

// region Render Targets Graphics
void GL_BuildRenderTargets(i32 width, i32 height);

void GL_ResizeRenderTarget(i32 width, i32 height);
// endregion

// region Rendering Loop
void GL_RenderScene(Engine& engine);
void GL_OpaquePass(GameScene& scene, Camera& camera, AssetManager& assets);
void GL_ForwardRenderTransparent(GameScene& scene, Camera& camera, AssetManager& assets, GraphicsSettings& settings);
void GL_SkyboxPass(GameScene& scene, AssetManager& assets, u32 frameBuffer);
void GL_AllocateGraphicsTerrain(Terrain& terrain);

void GL_InitInstanceBuffer(InstanceBuffer& buffer);
void GL_InitVegetationBuffer(VegetationBuffer& buffer, u32 bufferMaxLengthInUnits);

void GL_UpdateFloatProperty(Shader& shader, const char* name, const f32 value);
void GL_UpdateVector3Property(Shader& shader, const char* name, const vec3 value);
void GL_UpdateVector4Property(Shader& shader, const char* name, const vec4 value);

void GL_Windows_EndFrame(Engine& engine);
// endregion



// region Graphics Objects Initialization
void GL_AllocateGraphicsSkybox(RenderMesh& obj);

void GL_AllocateGraphicsForObject(RenderObject& obj, AssetManager& assets);

void GL_AllocateGraphicsMesh(RenderMesh& meshRenderData, AssetManager& assets);

void GL_AllocateGUIQuad(UIObject& obj);
// endregion
