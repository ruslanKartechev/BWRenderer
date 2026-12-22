#include <iostream>
#include "GraphicsGL.h"
#include "Material.h"
#include "Uniforms.h"
#include "Camera.h"
#include "Engine.h"
#include "Terrain.h"
#include "cglm/cglm.h"
#include "Mesh.h"
#include "Utils.h"
#include "GameTime.h"


#define DRAW_DEBUG_TERRAIN_COLORS__
#define LOG_INIT_PROPERTIES__


static RenderTarget renderTarget = {};
static PostProcessStack ppStack = {};


static constexpr u32 RENDER_TEX_TYPE = GL_FLOAT;
static constexpr i32 RENDER_TEX_STORE_FORMAT = GL_RGBA16F;
static constexpr u32 RENDER_TEX_IN_FORMAT = GL_RGBA;



static RenderFrameData frameData {};


void GL_UseShaderAndCount(u32 id) {
    // std::cout<<"GL_UseShader ["<<shaderCalls<<"]   " << id <<std::endl;

    glUseProgram(id);
    if (id > 0)
        frameData.shaderCalls++;
}


// region Helpers
static void GL_CleanState() {
    glBindVertexArray(0);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

static void GL_PrepareRenderScreenQuad() {
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);
}

static void GL_PrepareRenderFrameBufferToScreen(GLuint frameBuffer = 0) {
    glBindFramebuffer(GL_FRAMEBUFFER, frameBuffer); // default framebuffer
    GL_PrepareRenderScreenQuad();
}

static void GL_RenderScreenQuad(const RenderTarget& target) {
    glBindVertexArray(target.quadVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    GL_CleanState();
}


void GL_RenderPostProcessBufferToScreen(const GraphicsSettings& settings,
                                        AssetManager& assets,
                                        u32 readTexture) {

    Shader& screenShader = assets.GetShader(assets.shaderScreenRenderTexture);
    GL_UseShaderAndCount(screenShader.GetShaderId());

    f32 gammaValue = settings.GammaCorrectionOn ? settings.GammaValue : 1.0;
    screenShader.SetFloat("_GAMMA", gammaValue);
    // std::cout << "Gamme value " << gammaValue << "  settings.UseGammaCorrection" << settings.UseGammaCorrection << std::endl;

    GL_PrepareRenderFrameBufferToScreen(0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, readTexture);
    GL_RenderScreenQuad(renderTarget);
}

Handle GetLightingShaderHandle(const AssetManager& assets, const RendererViewMode& mode) {
    Handle shaderH = assets.shaderLightingModel;
    switch (mode.shadingMode) {
        case RendererViewMode::Debug_Albedo:
            shaderH = assets.shaderDebug_Albedo;
            break;
        case RendererViewMode::Debug_UV:
            shaderH = assets.shaderDebug_UV;
            break;
        case RendererViewMode::Debug_Normals:
            shaderH = assets.shaderDebug_Normals;
            break;
        case RendererViewMode::Debug_AO:
            shaderH = assets.shaderDebug_AO;
            break;
        case RendererViewMode::Debug_Roughness:
            shaderH = assets.shaderDebug_Roughness;
            break;
        case RendererViewMode::Debug_Metallic:
            shaderH = assets.shaderDebug_Metallic;
            break;
        case RendererViewMode::Direct_Light_Only:
            shaderH = assets.shaderDirect_Light_Only;
            break;
        case RendererViewMode::Additional_Lights_Only:
            shaderH = assets.shaderAdditional_Lights_Only;
            break;
        default:
            shaderH = assets.shaderLightingModel;
            break;
    }
    if (shaderH.IsEmpty())
        shaderH = assets.shaderLightingModel;
    return shaderH;
}


u32 FindSkyboxTexture(AssetManager& assets, const GameScene& scene) {
    u32 skyboxTexId = 0u;
    const auto& skyboxMat = assets.materials.GetItemRef(scene.skybox.mesh.hMaterial);
    Handle skyboxTextureHandle = skyboxMat.TryFindTextureDefinitionHandle(ID_SKYBOX_CUBEMAP);

    if (!skyboxTextureHandle.IsEmpty()) {
        auto& texture = assets.textures.GetItemRef(skyboxTextureHandle);
        if (assets.textures.IsNullItem(texture) == false) {
            skyboxTexId = texture.graphicsID;
        }
    }
    if (skyboxTexId == 0) { // if still failed to find
        auto& texture = assets.textures.GetItemRef(assets.defaultWhiteTexture);
        skyboxTexId = texture.graphicsID;
    }
    return skyboxTexId;
}

//endregion


// region Materials
void GL_InitMaterialParametersDefault3D(Material& material, AssetManager& assets) {
    material.shaderName = Shader_DefaultDeferredG;
    const f32 shade = 0.96f;
    material.SetVectorDefinition(ID_ColorTint, {shade, shade, shade, 1.0});

    material.passSkybox = true;
    material.skyboxBinding = 4;
    material.SetFloatDefinition(ID_ROUGHNESS, 0.05f);
    material.SetFloatDefinition(ID_SSR_POWER, 0.0f);

    material.SetTextureDefinitionHandle(ID_BASE_MAP, assets.defaultWhiteTexture, 0);
    material.SetTextureDefinitionHandle(ID_NORMAL_MAP, assets.defaultNormalTexture, 1);
    material.SetTextureDefinitionHandle(ID_ORM_MAP, assets.defaultORMTexture, 2);
    material.SetTextureDefinitionHandle(ID_SKYBOX_CUBEMAP, Handle(0,0), 3);

    material.SetVectorDefinition(ID_BASE_MAP_ST, {1.0f, 1.0f, 0.0f, 0.0f});
}


void GL_InitDefaultMaterials(AssetManager& assets) {
    // Default 3D
    {
        auto& material = assets.materials.GetNewObjectAndHandle(assets.materialDefault3d);
        GL_InitMaterialParametersDefault3D(material, assets);
        GL_InitMaterialProperties(material, assets);
    }
    // UI Quad
    {
        auto& material = assets.materials.GetNewObjectAndHandle(assets.materialUIQuad);
        material.shaderName = "UIQuad";
        material.shaderHandle = assets.shaderUIQuad;
        material.passTime = false;
        material.passCameraPosition = false;
        material.didInit = true;
        vector4 vec {};
        material.SetVectorDefinition("u_PositionSize", vec);
        material.SetVectorDefinition("u_ScreenResolution", vec);
        GL_InitMaterialProperties(material, assets);
    }
    // UI Quad 1 channel
    {
        auto& material = assets.materials.GetNewObjectAndHandle(assets.materialUIQuadSingleChannel);
        material.shaderName = "UIQuadSingleChannel";
        material.shaderHandle = assets.FindShaderByName("UIQuadSingleChannel");
        material.passTime = false;
        material.passCameraPosition = false;
        material.didInit = true;
        vector4 vec {100, 100};
        material.SetVectorDefinition("u_PositionSize", vec);
        material.SetVectorDefinition("u_ScreenResolution", vec);
        GL_InitMaterialProperties(material, assets);
    }
    // UI Quad 1 Biom
    {
        auto& material = assets.materials.GetNewObjectAndHandle(assets.materialBiom);
        material.shaderName = "UIQuadBiom";
        material.shaderHandle = assets.FindShaderByName("UIQuadBiom");
        material.passTime = false;
        material.passCameraPosition = false;
        material.didInit = true;
        vector4 vec {100, 100};
        material.SetVectorDefinition("u_PositionSize", vec);
        material.SetVectorDefinition("u_ScreenResolution", vec);
        GL_InitMaterialProperties(material, assets);
    }

}


void GL_InitMaterialProperties(Material& material,
                               AssetManager& assets) {
#ifdef LOG_INIT_PROPERTIES
    std::cout << "\n[Graphics][MaterialProperties] Shader: " << material.shaderName << std::endl;
#endif

    material.didInit = true;
    if (material.shaderHandle.IsEmpty()) {
        material.shaderHandle = assets.FindShaderByName(material.shaderName.c_str());
    }
    if (material.shaderHandle.IsEmpty()) {
#ifdef LOG_INIT_PROPERTIES
        std::cerr << "[Graphics] Failed to find shader: " << material.shaderName << std::endl;
#endif
        return;
    }
    auto& shader = assets.shaders.GetItemRef(material.shaderHandle);
    auto shaderId = shader.GetShaderId();
    GL_UseShaderAndCount(shaderId);

    for (auto i = 0; i < material.floatsDefinitions.size(); i++) {
        auto& paramName = material.floatsDefinitions[i].first;
        i32 uniformLocation = glGetUniformLocation(shaderId, paramName.c_str());
#ifdef LOG_INIT_PROPERTIES
        std::cout<<"[Material.Float] [shader "<<shaderId<<"] Name: "<<paramName<<", uniformLocation: "<<uniformLocation<<std::endl;
#endif
        material.floats.emplace_back(uniformLocation, material.floatsDefinitions[i].second);
    }

    for (auto i = 0; i < material.vectorsDefinitions.size(); i++) {
        auto& paramName = material.vectorsDefinitions[i].first;
        i32 uniformLocation = glGetUniformLocation(shaderId, paramName.c_str());
#ifdef LOG_INIT_PROPERTIES
        std::cout << "[Material.Vector] [shader " << shaderId << "] Name: " << paramName << ", uniformLocation: " << uniformLocation << std::endl;
#endif
        material.vectors.emplace_back(uniformLocation, material.vectorsDefinitions[i].second);
    }

    for (auto i = 0; i < material.textureHandleDefinition.size(); i++) {
        auto& paramName = material.textureHandleDefinition[i].first;
        auto& deff = material.textureHandleDefinition[i].second;
        TextureHandle tHandle = deff.assetHandle;
        if (tHandle.IsEmpty()) {
            tHandle.Copy(assets.defaultWhiteTexture);
        }
        material.textures.emplace_back(deff.binding, HandleBindingPair(tHandle, deff.binding));
        std::cout << "[Material.Texture] [shader " << shaderId << "] Param: "<<paramName<<" binding: "<<deff.binding<<" handle: "<<tHandle.index<<" "<<tHandle.generation<<std::endl;
#ifdef LOG_INIT_PROPERTIES
#endif
    }
    GL_UseShaderAndCount(0);
}

// endregion




// region Render-Target Framebuffer INIT
void GL_ResizeRenderTarget(i32 width,
                           i32 height) {
    RenderTarget& target = renderTarget;
    PostProcessStack& stack = ppStack;

    target.width = width;
    target.height = height;

    glViewport(0, 0, width, height);
    glBindTexture(GL_TEXTURE_2D, target.colorTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, GL_FLOAT, nullptr);
    glBindTexture(GL_TEXTURE_2D, target.normalTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, GL_FLOAT, nullptr);
    glBindTexture(GL_TEXTURE_2D, target.ormTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, GL_FLOAT, nullptr);


    glBindTexture(GL_TEXTURE_2D, target.depthTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);


    glBindTexture(GL_TEXTURE_2D, stack.postProcessA_DepthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

    glBindTexture(GL_TEXTURE_2D, stack.postProcessB_DepthTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

    glBindTexture(GL_TEXTURE_2D, stack.postProcessA_Texture);
    glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, GL_FLOAT, nullptr);

    glBindTexture(GL_TEXTURE_2D, stack.postProcessB_Texture);
    glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, GL_FLOAT, nullptr);

    i32 lvl = 0;
    for (auto& mm : stack.bloomMipmaps) {
        const i32 divisor = 1 << (lvl + 1);
        const i32 mipW = max(1, width / divisor);
        const i32 mipH = max(1, height / divisor);
        mm.sizeX = static_cast<f32>(mipW);
        mm.sizeY = static_cast<f32>(mipH);
        glBindTexture(GL_TEXTURE_2D, mm.texture);
        glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, mipW, mipH, 0, RENDER_TEX_IN_FORMAT, GL_FLOAT, nullptr);
        lvl++;
    }

    // glBindRenderbuffer(GL_RENDERBUFFER, stack.postProcessA_DepthRBO);
    // glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    // glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, stack.postProcessA_DepthRBO);
    //
    // glBindRenderbuffer(GL_RENDERBUFFER, stack.postProcessB_DepthRBO);
    // glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    // glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, stack.postProcessB_DepthRBO);


    GL_CleanState();
}


void GL_BuildPostProcessStack(PostProcessStack& stack,
                              i32 width,
                              i32 height) {
    // Buffer A
    {
        glGenFramebuffers(1, &stack.postProcessA_FB);
        glGenTextures(1, &stack.postProcessA_Texture);

        glBindFramebuffer(GL_FRAMEBUFFER, stack.postProcessA_FB);
        glBindTexture(GL_TEXTURE_2D, stack.postProcessA_Texture);
        glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, stack.postProcessA_Texture, 0);

        glGenTextures(1, &stack.postProcessA_DepthTex);
        glBindTexture(GL_TEXTURE_2D, stack.postProcessA_DepthTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, stack.postProcessA_DepthTex, 0);

        // glGenRenderbuffers(1, &stack.postProcessA_DepthRBO);
        // glBindRenderbuffer(GL_RENDERBUFFER, stack.postProcessA_DepthRBO);
        // glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
        // glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, stack.postProcessA_DepthRBO);
    }
    // Buffer B
    {
        glGenFramebuffers(1, &stack.postProcessB_FB);
        glGenTextures(1, &stack.postProcessB_Texture);

        glBindFramebuffer(GL_FRAMEBUFFER, stack.postProcessB_FB);
        glBindTexture(GL_TEXTURE_2D, stack.postProcessB_Texture);
        glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, stack.postProcessB_Texture, 0);

        glGenTextures(1, &stack.postProcessB_DepthTex);
        glBindTexture(GL_TEXTURE_2D, stack.postProcessB_DepthTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, stack.postProcessB_DepthTex, 0);
    }
    // Bloom
    // Bloom effect FBOs
    constexpr i32 MIP_LEVELS = 5;
    stack.bloomMipmaps.reserve(MIP_LEVELS + 1);

    for (i32 i = 0; i < MIP_LEVELS; i++) {
        BloomMipmap& mip = stack.bloomMipmaps.emplace_back();
        f32 divisor = (f32) pow(2.0, i + 1);
        f32 mip_width = ((f32) width / divisor);
        f32 mip_height = ((f32) height / divisor);
        mip.sizeX = mip_width;
        mip.sizeY = mip_height;
        // printf("--->> Created MIP level (%d) Dimensions: (%d, %d)\n\n", (i+1), (i32)mip_width, (i32)mip_height);

        glGenFramebuffers(1, &mip.fbo);
        glGenTextures(1, &mip.texture);

        glBindFramebuffer(GL_FRAMEBUFFER, mip.fbo);
        glBindTexture(GL_TEXTURE_2D, mip.texture);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, (i32) mip_width, (i32) mip_height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mip.texture, 0);
    }

    GL_CleanState();
}

void GL_AllocateScreenOutputQuad(u32 *vao, u32 *vbo) {
    f32 quadVertices[] = {
        // positions    // uvs
        -1.0f, +1.0f,   0.0f, 1.0f,
        -1.0f, -1.0f,   0.0f, 0.0f,
        +1.0f, -1.0f,   1.0f, 0.0f,
        -1.0f, +1.0f,   0.0f, 1.0f,
        +1.0f, -1.0f,   1.0f, 0.0f,
        +1.0f, +1.0f,   1.0f, 1.0f
    };
    glGenVertexArrays(1, vao);
    glGenBuffers(1, vbo);
    glBindVertexArray(*vao);
    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);
    // Vertices
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(f32), (const void*) (0 * sizeof(f32)));
    // UVs
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(f32), (const void*) (2 * sizeof(f32)));

    //Cleaning
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}


void GL_BuildRenderTarget(RenderTarget& target,
                          i32 width,
                          i32 height) {
    target.width = width;
    target.height = height;
    GL_AllocateScreenOutputQuad(&target.quadVAO, &target.quadVBO);

    // Create framebuffer
    glGenFramebuffers(1, &target.mainFB);
    glBindFramebuffer(GL_FRAMEBUFFER, target.mainFB);

    // Color texture (Attachment 0)
    {

        glGenTextures(1, &target.colorTexture);
        glBindTexture(GL_TEXTURE_2D, target.colorTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, RENDER_TEX_TYPE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // Bind to FB
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.colorTexture, 0);
    }
    // Normals texture (Attachment 1)
    {
        glGenTextures(1, &target.normalTexture);
        glBindTexture(GL_TEXTURE_2D, target.normalTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, RENDER_TEX_TYPE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // Bind to FB
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, target.normalTexture, 0);
    }
    // ORM texture (Attachment 1)
    {
        glGenTextures(1, &target.ormTexture);
        glBindTexture(GL_TEXTURE_2D, target.ormTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, RENDER_TEX_STORE_FORMAT, width, height, 0, RENDER_TEX_IN_FORMAT, RENDER_TEX_TYPE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        // Bind to FB
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, target.ormTexture, 0);
    }
    {
        // Depth Texture (Depth Attachment)
        glGenTextures(1, &target.depthTexture);
        glBindTexture(GL_TEXTURE_2D, target.depthTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, target.depthTexture, 0);
    }
    // Attach both textures to attachments
    GLuint attachments[3] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
    glDrawBuffers(3, attachments);

    // unbind into default state
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}


void GL_BuildRenderTargets(i32 width, i32 height)
{
    std::cout << "[Graphics] GL_BuildRenderTargets ["<<width<<", "<<height<<"]"<< std::endl;
    GL_BuildRenderTarget(renderTarget, width, height);
    GL_BuildPostProcessStack(ppStack, width, height);
    glDisable(GL_FRAMEBUFFER_SRGB);

    glGenBuffers(1, &renderTarget.directionalLightsSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, renderTarget.directionalLightsSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, MAX_DIRECTIONAL_LIGHTS * sizeof(GPUDirectionalLight), nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, renderTarget.directionalLightsSSBO);

    glGenBuffers(1, &renderTarget.pointLightsSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, renderTarget.pointLightsSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, MAX_POINT_LIGHTS * sizeof(GPUPointLight), nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, renderTarget.pointLightsSSBO);

    glGenBuffers(1, &renderTarget.spotLightsSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, renderTarget.spotLightsSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, MAX_SPOT_LIGHTS * sizeof(GPUSpotLight), nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, renderTarget.spotLightsSSBO);

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

}
// endregion


// region Graphics Allocation
void GL_AllocateGraphicsSkybox(RenderMesh& obj) {
    f32 skyboxVertices[] = { // 24 vertices, because each cube side must have a unique vertex
        -1.0f, 1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,
        -1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, -1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f,
        -1.0f, 1.0f, -1.0f,
        1.0f,  1.0f, -1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        -1.0f, 1.0f, 1.0f,
        -1.0f, 1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, 1.0f
    };
    glGenVertexArrays(1, &obj.vao);
    glGenBuffers(1, &obj.vbo);
    glBindVertexArray(obj.vao);
    glBindBuffer(GL_ARRAY_BUFFER, obj.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(f32), (void*) 0);
    glBindVertexArray(0);
}



void GL_AllocateGUIQuad(UIObject& obj) {
    i32 stride = 4;
    i32 startIndexVertex = 0;
    i32 startIndexUV = 2;

    i32 vertexDataCount = 4 * stride;
    i32 indexCount = 6;
    f32 vertexData[] = {
        // POSITION    // UV
        0.0f,  0.0f,   0.0f, 0.0f, // 0
        1.0f,  0.0f,   1.0f, 0.0f, // 1
        1.0f,  1.0f,   1.0f, 1.0f, // 2
        0.0f,  1.0f,   0.0f, 1.0f, // 3
    };
    i32 indexData[6] = { 0, 1, 2, 0, 2, 3 };

    GLuint vao;
    GLuint vbo;
    GLuint ebo;
    i32 strideBytes = stride * sizeof(f32);

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    // Positions
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(f32) * vertexDataCount, vertexData, GL_DYNAMIC_DRAW);
    // Triangles
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(i32) * indexCount, indexData, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, strideBytes, (const void*)(startIndexVertex * sizeof(f32) )); // XYZ
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, strideBytes, (const void*) (startIndexUV * sizeof(f32) )); // UV
    glEnableVertexAttribArray(1);

    obj.vao = vao;
    obj.vbo = vbo;
    obj.ebo = ebo;
}



void GL_AllocateMeshOnGPU(Mesh& mesh, GLuint& vao, GLuint& vbo, GLuint& ebo)
{
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(f32) * mesh.vertexDataCount, mesh.vertexData, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(i32) * mesh.indexCount, mesh.indexData, GL_DYNAMIC_DRAW);

    i32 strideBytes = mesh.stride * sizeof(f32);
    i32 attributeIdx = 0;
    glVertexAttribPointer(attributeIdx, 3, GL_FLOAT, GL_FALSE, strideBytes, (const void*)(mesh.startIndexVertex * sizeof(f32) )); // XYZ
    glEnableVertexAttribArray(attributeIdx);
    attributeIdx++;
    if (mesh.startIndexUV >= 0) {
        glVertexAttribPointer(attributeIdx, 2, GL_FLOAT, GL_FALSE, strideBytes, (const void*) (mesh.startIndexUV * sizeof(f32) )); // UV
        glEnableVertexAttribArray(attributeIdx);
        attributeIdx++;
    }
    if (mesh.startIndexNormals >= 0) {
        glVertexAttribPointer(attributeIdx, 3, GL_FLOAT, GL_FALSE, strideBytes, (const void*) (mesh.startIndexNormals * sizeof(f32))); // XYZ normals
        glEnableVertexAttribArray(attributeIdx);
        attributeIdx++;
    }
    if (mesh.startIndexTangent >= 0) {
        // Tangents
        glVertexAttribPointer(attributeIdx, 3, GL_FLOAT, GL_FALSE, strideBytes, (const void*) (mesh.startIndexTangent * sizeof(f32))); // XYZ
        glEnableVertexAttribArray(attributeIdx);
        attributeIdx++;
    }
    glBindVertexArray(0);
}



void GL_AllocateClipmapMesh(ClipmapMesh& mesh, bool addUvs = false) {
    GLuint vao;
    GLuint vbo;
    GLuint ebo;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(f32) * mesh.vertexDataCount, mesh.vertexDataPtr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(i32) * mesh.indexCount, mesh.indexDataPtr, GL_DYNAMIC_DRAW);

    i32 stride = mesh.stride * sizeof(f32);

    // Vertex Positions
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (const void*)(0 * sizeof(f32) )); // XYZ
    glEnableVertexAttribArray(0);
    if (addUvs) {
        // Vertex UVs
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (const void*)(3 * sizeof(f32))); // UV
        glEnableVertexAttribArray(1);
    }

    glBindVertexArray(0);
    mesh.vao = vao;
    mesh.vbo = vbo;
    mesh.ebo = ebo;

}


void GL_AllocateGraphicsTerrain(Terrain& terrain) {
    GL_AllocateClipmapMesh(terrain.centerMesh);
    GL_AllocateClipmapMesh(terrain.blockMesh);
    GL_AllocateClipmapMesh(terrain.fixUpXMesh);
    GL_AllocateClipmapMesh(terrain.fixUpZMesh);
    GL_AllocateClipmapMesh(terrain.trimXMesh);
    GL_AllocateClipmapMesh(terrain.trimZMesh);

    GL_AllocateClipmapMesh(terrain.zeroAreaX1);
    GL_AllocateClipmapMesh(terrain.zeroAreaX2);
    GL_AllocateClipmapMesh(terrain.zeroAreaZ1);
    GL_AllocateClipmapMesh(terrain.zeroAreaZ2);
}




void GL_AllocateGraphicsMesh(RenderMesh& meshRenderData, AssetManager& assets) {
    Mesh& mesh = assets.meshes.GetItemRef(meshRenderData.hMesh);
    GL_AllocateMeshOnGPU(mesh, meshRenderData.vao, meshRenderData.vbo, meshRenderData.ebo);
}




void GL_AllocateGraphicsForObject(RenderObject& obj,
                                  AssetManager& assets) {
    obj.renderMeshes.reserve(1);
    if (obj.renderMeshes.size() < 1) {
        obj.renderMeshes.resize(1);
    }
    for (auto& meshRenderData: obj.renderMeshes) {
        GL_AllocateGraphicsMesh(meshRenderData, assets);
    }
}
// endregion



// region Rendering Loop
void BindRenderTarget(const RenderTarget& target) {
    glBindFramebuffer(GL_FRAMEBUFFER, target.mainFB);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
}

void GL_BindTexture(const Texture& texture, const int binding) {
    glBindTextureUnit(binding, texture.graphicsID);

    // auto type = GL_TEXTURE_2D;
    // switch (texture.pixelFormat) {
    //     case Texture::TEX_FORMAT_sRGB32:
    //         type = GL_TEXTURE_2D;
    //         break;
    //     case Texture::TEX_FORMAT_R32:
    //         type = GL_TEXTURE_2D;
    //         break;
    //     case Texture::TEX_FORMAT_CUBEMAP:
    //         type = GL_TEXTURE_CUBE_MAP;
    //         break;
    //     default:
    //         type = GL_TEXTURE_2D;
    //         break;
    // }
    // if (texture.name == std::string(TEXTURE_NAME_DEFAULT_NORMAL)) {
    //     std::cout << "binding texture ["<<texture.name<<"] binding: "<<binding<<"  id: " << texture.graphicsID << std::endl;
    // }
    // std::cout << "binding texture ["<<texture.name<<"] binding: "<<binding<<"  id: " << texture.graphicsID << std::endl;
}

void GL_BindMaterialTextures(const Material& material, AssetManager& assets) {
    for (auto& texturePair: material.textures) {
        Texture& texture = assets.textures.GetItemRef(texturePair.second.assetHandle);
        if (assets.textures.IsNullItem(texture))
        {
            continue;
        }
        // std::cout << "BINDING TEXTURE " << texture.name << std::endl;
        GL_BindTexture(texture, texturePair.first);
    }
}


static void GL_UseMaterial(const Material& material,
                    AssetManager& assets,
                    Camera& camera,
                    const Transform& cameraTransform) {

    auto& shader = assets.shaders.GetItemRef(material.shaderHandle);
    auto shaderId = shader.GetShaderId();
    GL_UseShaderAndCount(shaderId);

    for (auto& floatPair: material.floats) {
        glUniform1f(floatPair.first, floatPair.second);
    }
    for (auto& vecPair: material.vectors) {
        vec4 vec = {vecPair.second.x, vecPair.second.y, vecPair.second.z, vecPair.second.w};
        glUniform4fv(vecPair.first, 1, (const f32*) vec);
    }
    if (material.passCameraPosition) {
        shader.SetVec3(ID_CameraPosition, cameraTransform.position);
    }
    if (material.passTime) {
        vec4 timeVec = {};
        SET_VEC4(timeVec, (f32)Time_GetTotal(), (f32)Time_Dt(), 0, 0);
        shader.SetVec4(ID_GlobalTime, timeVec);
    }
    if (material.passSkybox) {
        glBindTextureUnit(material.skyboxBinding, frameData.currentSkyboxTex);
    }
    // if (shader.IsCompute()) {
    //     for (auto& temp : material.floatsDefinitions) {
    //         std::cout << temp.first << " " << temp.second << std::endl;
    //     }
    // }
    i32 view_Location = glGetUniformLocation(shaderId, ID_UNIFORM_VIEW);
    i32 proj_Location = glGetUniformLocation(shaderId, ID_UNIFORM_PROJECTION);
    glUniformMatrix4fv(view_Location, 1, GL_FALSE, (f32*)camera.viewMatrix);
    glUniformMatrix4fv(proj_Location, 1, GL_FALSE, (f32*)camera.projectionMatrix);

    GL_BindMaterialTextures(material, assets);
}



void GL_OpaquePass(GameScene& scene,
                   Camera& camera,
                   AssetManager& assets) {
    glBindFramebuffer(GL_FRAMEBUFFER, renderTarget.mainFB); // Main frame buffer

    Transform& cameraTransform = scene.transforms.GetItemRef(camera.transformHandle);
    vec3 cameraViewDir;
    // vec3 camPosition = {cameraTransform.position[0], cameraTransform.position[1], cameraTransform.position[2]};
    Transform_GetFrw(cameraTransform, cameraViewDir);

    vec4& backgroundColor = scene.backgroundColor;
    glClearColor(backgroundColor[0], backgroundColor[1], backgroundColor[2], backgroundColor[3]);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);

    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    glDisable(GL_BLEND);

    for (auto& objHandle: scene.activeWorldHandles) {
        if (scene.renderObjects.IsValid(objHandle) == false) {
            continue;
        }
        RenderObject& obj = scene.renderObjects.GetItemRef(objHandle);
        Transform& transform = scene.transforms.GetItemRef(obj.hTransform);

        for (auto& renderData: obj.renderMeshes) {

            Material& material = assets.materials.GetItemRef(renderData.hMaterial);
            Shader& shader = assets.GetShader(material.shaderHandle);
            Mesh& mesh = assets.meshes.GetItemRef(renderData.hMesh);

            if (assets.shaders.IsNullItem(shader)) {
                // Shader is null
                continue;
            }

            auto shaderId = shader.GetShaderId();
            GL_UseMaterial(material, assets, camera, cameraTransform);

            i32 model_Location = glGetUniformLocation(shaderId, ID_UNIFORM_MODEL);
            i32 view_Location = glGetUniformLocation(shaderId, ID_UNIFORM_VIEW);
            i32 proj_Location = glGetUniformLocation(shaderId, ID_UNIFORM_PROJECTION);
            glUniformMatrix4fv(model_Location, 1, GL_FALSE, (f32*) transform.modelMatrix);
            glUniformMatrix4fv(view_Location, 1, GL_FALSE, (f32*) camera.viewMatrix);
            glUniformMatrix4fv(proj_Location, 1, GL_FALSE, (f32*) camera.projectionMatrix);

            glBindVertexArray(renderData.vao);
            glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, nullptr);
            // printf("opaque object vao %d \n", renderData.vao);

            // Reset State
            glBindTexture(GL_TEXTURE_2D, 0);
            glBindVertexArray(0);
        }
    }

    glBindVertexArray(0);
    GL_UseShaderAndCount(0);
}



void GL_SkyboxPass(GameScene& scene,
                   AssetManager& assets,
                   u32 frameBuffer) {
    auto& skybox = scene.skybox;
    if (skybox.mesh.hMaterial.IsEmpty()) {
        return;
    }

    auto& skyboxMaterial = assets.materials.GetItemRef(skybox.mesh.hMaterial);
    auto& camera = scene.camera;
    Transform& cameraTransform = scene.transforms.GetItemRef(camera.transformHandle);

    auto& shader = assets.shaders.GetItemRef(skyboxMaterial.shaderHandle);
    auto shaderId = shader.GetShaderId();


    glBindFramebuffer(GL_FRAMEBUFFER, frameBuffer);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);

    glDepthFunc(GL_LEQUAL);
    // GL_UseShaderAndCount(shaderId);
    // GL_BindMaterialTextures(skyboxMaterial, assets);
    GL_UseMaterial(skyboxMaterial, assets, camera, cameraTransform);

    mat4 viewNoTranslation;
    camera.GetViewMatrixNoTranslation(viewNoTranslation);
    glUniformMatrix4fv(glGetUniformLocation(shaderId, ID_UNIFORM_VIEW), 1, GL_FALSE, (f32*) viewNoTranslation);
    glUniformMatrix4fv(glGetUniformLocation(shaderId, ID_UNIFORM_PROJECTION), 1, GL_FALSE, (f32*) camera.projectionMatrix);

    glBindVertexArray(skybox.mesh.vao);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glDepthFunc(GL_LESS);

    GL_CleanState();
}



void GL_CopyDepthBufferToPostProcess(RenderTarget target,
                             PostProcessStack stack) {

    glBindFramebuffer(GL_READ_FRAMEBUFFER, target.mainFB);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, stack.postProcessA_FB);
    glBlitFramebuffer(0, 0, target.width, target.height, 0, 0, target.width, target.height, GL_DEPTH_BUFFER_BIT, GL_NEAREST);

    // glBindFramebuffer(GL_READ_FRAMEBUFFER, target.mainFB);
    // glBindFramebuffer(GL_DRAW_FRAMEBUFFER, stack.postProcessB_FB);
    // glBlitFramebuffer(0, 0, target.width, target.height, 0, 0, target.width, target.height, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
}


void GL_Windows_EndFrame(Engine& engine) {
    if (engine.mainWin != nullptr) {
        SwapBuffers(engine.mainWin->dc);
    }
}
// endregion




//region Deferred-Lighting

template <typename T>
static i32 UploadAndBindLightSSBO(u32 ssbo, u32 binding, const std::vector<T>& data) {
    const u32 count = static_cast<u32>(data.size());
    if (count > 0) {
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
        glBufferSubData(GL_SHADER_STORAGE_BUFFER, 0,
                        static_cast<GLsizeiptr>(count * sizeof(T)),
                        data.data());
    }
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, binding, ssbo);
    return static_cast<i32>(count);
}

void GatherLights(GameScene& scene, Camera& camera) {

    // Directional lights
    frameData.visibleDirLights.clear();
    const size_t dirCount = min(scene.sunLights.size(), static_cast<size_t>(MAX_DIRECTIONAL_LIGHTS));
    for (size_t i = 0; i < dirCount; i++) {
        frameData.visibleDirLights.push_back(scene.sunLights[i].light);
    }

    // Point lights
    frameData.visiblePointLights.clear();
    const size_t pointCount = min(scene.pointLights.size(), static_cast<size_t>(MAX_POINT_LIGHTS));
    for (size_t i = 0; i < pointCount; i++) {
        frameData.visiblePointLights.push_back(scene.pointLights[i].light);
    }

    // Spot-lights (normalize direction & precompute cosines on CPU)
    frameData.visibleSpotLights.clear();
    const size_t spotCount = min(scene.spotLights.size(), static_cast<size_t>(MAX_SPOT_LIGHTS));
    for (size_t i = 0; i < spotCount; i++) {
        const SpotLight& src = scene.spotLights[i];

        vec3 dir = { src.direction.x, src.direction.y, src.direction.z };
        if (glm_vec3_norm2(dir) > 0.0001f) {
            glm_vec3_normalize(dir);
        } else {
            dir[0] = 0.0f; dir[1] = -1.0f; dir[2] = 0.0f;
        }

        const f32 innerAngle = min(src.angleInner, src.angleOuter);
        const f32 outerAngle = max(src.angleInner, src.angleOuter);
        const f32 cosInner   = std::cos(glm_rad(innerAngle));
        const f32 cosOuter   = std::cos(glm_rad(outerAngle));

        GPUSpotLight gpu {};
        gpu.positionRadius = src.light.positionRadius;
        gpu.colorIntensity = src.light.colorIntensity;
        gpu.directionInner = vector4(dir[0], dir[1], dir[2], cosInner);
        gpu.outerPad       = vector4(cosOuter, 0.0f, 0.0f, 0.0f);
        frameData.visibleSpotLights.push_back(gpu);
    }


}


void GL_DeferredLightingPass(RenderTarget target,
                             PostProcessStack stack,
                             GameScene& scene,
                             Camera& camera,
                             AssetManager& assets,
                             const RendererViewMode& mode) {

    GatherLights(scene, camera);

    Handle shaderH = GetLightingShaderHandle(assets, mode);
    Transform& cameraTransform = scene.transforms.GetItemRef(camera.transformHandle);
    mat4 inverseProjection;
    mat4 inverseView;

    u32 skyboxTexId = FindSkyboxTexture(assets, scene);
    auto outputFB = stack.postProcessA_FB;
    GL_PrepareRenderFrameBufferToScreen(outputFB);
    glDisable(GL_DEPTH_TEST);

    glm_mat4_inv(camera.projectionMatrix, inverseProjection);
    glm_mat4_inv(camera.viewMatrix, inverseView);

    auto& shader = assets.GetShader(shaderH);
    auto shaderId = shader.GetShaderId();
    GL_UseShaderAndCount(shaderId);

    shader.SetVec3(ID_UNIFORM_VIEW_POS, cameraTransform.position);
    shader.SetMat4("MATRIX_INVERSE_PROJECTION", inverseProjection);
    shader.SetMat4("MATRIX_INVERSE_VIEW", inverseView);

    vec3 ambientRGB = { scene.ambientLightColor[0], scene.ambientLightColor[1], scene.ambientLightColor[2] };
    shader.SetVec3("_AMBIENT_LIGHT_COLOR", ambientRGB);
    shader.SetFloat("_AMBIENT_LIGHT_INTENSITY", scene.ambientLightColor[3]);

    const i32 dirCount   = UploadAndBindLightSSBO(target.directionalLightsSSBO, 0, frameData.visibleDirLights);
    const i32 pointCount = UploadAndBindLightSSBO(target.pointLightsSSBO,       1, frameData.visiblePointLights);
    const i32 spotCount  = UploadAndBindLightSSBO(target.spotLightsSSBO,        2, frameData.visibleSpotLights);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    std::cout
    << "dirCount: " << dirCount << "   "
    << "pointCount: " << pointCount << "   "
    << "spotCount: " << spotCount  << "   "
    << std::endl;

    shader.SetInt(ID_DIRECTIONAL_LIGHTS_COUNT, dirCount);
    shader.SetInt(ID_POINT_LIGHTS_COUNT,       pointCount);
    shader.SetInt(ID_SPOT_LIGHTS_COUNT,        spotCount);

    glBindTextureUnit(0, target.colorTexture);  // gAlbedo
    glBindTextureUnit(1, target.normalTexture); // gNormal
    glBindTextureUnit(2, target.ormTexture);    // gORM
    glBindTextureUnit(3, target.depthTexture);  // gDepth
    glBindTextureUnit(4, skyboxTexId);          // skybox

    GL_RenderScreenQuad(target);
    glEnable(GL_DEPTH_TEST);
}

//endregion




// region Dev-Render options
void GL_RenderDepthOnly(const RenderTarget& target,
                        Shader& shader,
                        Camera& camera) {
    GL_PrepareRenderFrameBufferToScreen(0);
    auto shaderId = shader.GetShaderId();
    GL_UseShaderAndCount(shaderId);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, target.depthTexture);
    glUniform1i(glGetUniformLocation(shaderId, ID_DEPTH_TEX), 0);

    glUniform1f(glGetUniformLocation(shaderId, ID_FAR_PLANE), camera.farPlane);
    glUniform1f(glGetUniformLocation(shaderId, ID_NEAR_PLANE), camera.nearPlane);

    GL_RenderScreenQuad(target);
}

void GL_RenderNormalsOnly(const RenderTarget& target,
                          Shader& shader,
                          Camera& camera) {
    GL_PrepareRenderFrameBufferToScreen(0);
    auto shaderId = shader.GetShaderId();
    GL_UseShaderAndCount(shaderId);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, target.normalTexture);
    glUniform1i(glGetUniformLocation(shaderId, ID_NORMALS_TEX), 0);

    GL_RenderScreenQuad(target);
}

void GL_RenderColorsOnly(const RenderTarget& target,
                         Shader& shader,
                         Camera& camera) {
    GL_PrepareRenderFrameBufferToScreen(0);
    auto shaderId = shader.GetShaderId();
    GL_UseShaderAndCount(shaderId);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, target.colorTexture);
    glUniform1i(glGetUniformLocation(shaderId, ID_COLOR_TEX), 0);

    GL_RenderScreenQuad(target);
}
// endregion


// region Instancing
void GL_InitInstanceBuffer(InstanceBuffer& buffer) {

    glGenBuffers(1, &buffer.glArrayObject);
    glBindBuffer(GL_ARRAY_BUFFER, buffer.glArrayObject);
    glBufferData(GL_ARRAY_BUFFER, buffer.entries.size() * sizeof(mat4), buffer.entries.data(), GL_STATIC_DRAW);

    glBindVertexArray(buffer.renderData.vao); // VAO is MESH data
    constexpr size_t colSize = sizeof(vec4);
    constexpr i32 uniformIdxStart = 3;

    // Column-per-column uniforms declaration
    for (i32 i = 0; i < 4; i++) {
        i32 uni = uniformIdxStart + i;
        glEnableVertexAttribArray(uni);
        // (2) THIS size is in 'floats' (not bytes)     // (5) Here sizeof(mat4) is 4*4*4 = 64 bytes
        glVertexAttribPointer(uni, 4, GL_FLOAT, GL_FALSE, sizeof(mat4), (void*) (i * colSize));
        glVertexAttribDivisor(uni, 1);
    }
    glBindVertexArray(0);
}

void GL_InitVegetationBuffer(VegetationBuffer& buffer, u32 bufferMaxLengthInUnits) {
    constexpr GLsizeiptr GRASS_INST_STRUCT_SIZE = sizeof(vec4) + sizeof(vec4);

    GL_AllocateMeshOnGPU(buffer.combinedMesh.mesh, buffer.vao, buffer.vbo, buffer.ebo);
    const u32 typesCount = static_cast<u32>(buffer.combinedMesh.subMeshes.size());
    if (typesCount == 0) {
        return;
    }

    const GLsizeiptr totalInstancesBytes =
        static_cast<GLsizeiptr>(bufferMaxLengthInUnits) * GRASS_INST_STRUCT_SIZE * typesCount;

    glGenBuffers(1, &buffer.instancesSSBO);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer.instancesSSBO);
    glBufferData(GL_SHADER_STORAGE_BUFFER, totalInstancesBytes, nullptr, GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, buffer.instancesSSBO);

    std::vector<DrawIndirectCommand> drawCommands(typesCount);
    for (u32 i = 0; i < typesCount; i++) {
        const auto& submesh = buffer.combinedMesh.subMeshes[i];
        drawCommands[i] = {
            submesh.indexCount, // count
            0, // instanceCount
            submesh.indexStartIdx, // firstIndex
            0, // baseVertex
            bufferMaxLengthInUnits * i // baseInstance
        };
    }

    glGenBuffers(1, &buffer.indirectCommandBuffer);
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, buffer.indirectCommandBuffer);
    glBufferData(GL_DRAW_INDIRECT_BUFFER,
                 static_cast<GLsizeiptr>(sizeof(DrawIndirectCommand) * typesCount),
                 drawCommands.data(),
                 GL_DYNAMIC_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, buffer.indirectCommandBuffer);

    glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
}

void GL_InstancedPass(RenderTarget& target, AssetManager& assets, Camera& camera, GameScene& scene)
{
    Transform& cameraTransform = scene.GetCameraTransform();
    glBindFramebuffer(GL_FRAMEBUFFER, target.mainFB);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);

    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    glDisable(GL_BLEND);

    // std::cout << "Rendering "<< InstancedBuffers.size() << " Instanced buffers" << std::endl;
    for (auto& buffer: scene.instancedBuffers) {
        auto& mesh = assets.meshes.GetItemRef(buffer.renderData.hMesh);
        auto& material = assets.materials.GetItemRef(buffer.renderData.hMaterial);
        auto& shader = assets.shaders.GetItemRef(material.shaderHandle);
        auto shaderId = shader.GetShaderId();
        GL_UseMaterial(material, assets, camera, cameraTransform);

        if (buffer.isDirty) {
            buffer.isDirty = false;
            GLsizeiptr dataSize = sizeof(mat4) * buffer.entries.size();
            glBindBuffer(GL_ARRAY_BUFFER, buffer.glArrayObject);
            glBufferSubData(GL_ARRAY_BUFFER, 0, dataSize, buffer.entries.data());
            glBindBuffer(GL_ARRAY_BUFFER, 0);
        }
        glBindVertexArray(buffer.renderData.vao);
        // printf("Rendering shader id (%d)  view_Location (%d), proj_Location (%d)\n", shaderId, view_Location, proj_Location);

        i32 view_Location = glGetUniformLocation(shaderId, ID_UNIFORM_VIEW);
        i32 proj_Location = glGetUniformLocation(shaderId, ID_UNIFORM_PROJECTION);
        glUniformMatrix4fv(view_Location, 1, GL_FALSE, (f32*) camera.viewMatrix);
        glUniformMatrix4fv(proj_Location, 1, GL_FALSE, (f32*) camera.projectionMatrix);

        glDrawElementsInstanced(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, 0, buffer.entries.size());
        glBindVertexArray(0);
    }
}


void GL_VegetationPass(AssetManager& assets, Camera& camera, GameScene& scene) {
    glDisable(GL_CULL_FACE);
    Transform& camTransform = scene.GetCameraTransform();

    for(auto& buffer : scene.vegetationBuffers.slots) {
        if (buffer.active == false) {
            continue;
        }
        u32 commandsCount = buffer.combinedMesh.subMeshes.size();

        Material& computeMaterial = assets.materials.GetItemRef(buffer.computeMaterial);
        Material& renderMaterial = assets.materials.GetItemRef(buffer.renderMaterial);

        glBindBuffer(GL_SHADER_STORAGE_BUFFER, buffer.indirectCommandBuffer);

        for (i32 i = 0; i < commandsCount; i++)
        {
            i32 countByteOffset = i * sizeof(DrawIndirectCommand)
#ifdef _WIN32
            + woffsetof(DrawIndirectCommand, instanceCount);
#else
            + offsetof(DrawIndirectCommand, instanceCount);
#endif
            const u32 counter = 0;
            glBufferSubData(GL_SHADER_STORAGE_BUFFER, countByteOffset, sizeof(u32), &counter);
        }
        // Activate the compute material to Use the Compute Shader + initialize its uniforms
        GL_UseMaterial(computeMaterial, assets, camera, camTransform);

        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, buffer.instancesSSBO); // rebind buffers to slot 0 (Must do this 'cause registry is global!)
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, buffer.indirectCommandBuffer); // rebind buffers to slot 1 (Must do this 'cause registry is global!)
        glDispatchCompute(buffer.dispatchSize[0], buffer.dispatchSize[1], buffer.dispatchSize[2]);
        glMemoryBarrier(GL_COMMAND_BARRIER_BIT | GL_SHADER_STORAGE_BARRIER_BIT);

        GL_UseMaterial(renderMaterial, assets, camera, camTransform);

        glBindVertexArray(buffer.vao);
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, buffer.indirectCommandBuffer);
        glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, (void*)0, commandsCount, 0);
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
    }
    glEnable(GL_CULL_FACE);

}
// endregion









//region Terrain render
// TODO FIX THE degenerate triangle strips at the bottom and left (rotation is flipped)
void GL_TerrainPass(RenderTarget& renderTarget, GameScene& scene, Camera& camera, AssetManager& assets) {

    if (scene.terrain.isBuilt == false) {
        return;
    }
    Terrain& terrain = scene.terrain;
    Material& material = assets.materials.GetItemRef(terrain.hMaterial);

    if (assets.materials.IsNullItem(material)) {
        std::cerr << "No terrain material" << std::endl;
        return;
    }
    auto& camTransform = scene.GetCameraTransform();
    auto& transform = scene.transforms.GetItemRef(terrain.hTransform);
    Shader& shader = assets.shaders.GetItemRef(material.shaderHandle);
    auto shaderId = shader.GetShaderId();

    // f32 worldSize = terrain.worldSize;
    // vec4 sizeScaleVec = {
    //     (worldSize),
    //     (worldSize),
    //     terrain.config.heightScale,
    //     1.0
    // };
    // Get frustum planes
    mat4 viewProj;
    glm_mat4_mul(camera.projectionMatrix, camera.viewMatrix, viewProj);
    vec4 frustumPlanes[6];
    glm_frustum_planes(viewProj, frustumPlanes); // left, right, bottom, top, near, far

    // 2 AABB frustum culling
    auto IsInsideFrustum = [](vec3 min, vec3 max, vec4 planes[6]) -> bool {
        for (int i = 0; i < 6; i++) {
            f32 px = planes[i][0] > 0.0f ? max[0] : min[0];
            f32 py = planes[i][1] > 0.0f ? max[1] : min[1];
            f32 pz = planes[i][2] > 0.0f ? max[2] : min[2];
            f32 distance = (px * planes[i][0]) + (py * planes[i][1]) + (pz * planes[i][2]) + planes[i][3];
            if (distance < 0.0f) {
                return false;
            }
        }
        return true;
    };

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT);
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, renderTarget.mainFB);
    GL_UseMaterial(material, assets, camera, camTransform);

    i32 model_Location = glGetUniformLocation(shaderId, ID_UNIFORM_MODEL);
    i32 view_Location = glGetUniformLocation(shaderId, ID_UNIFORM_VIEW);
    i32 proj_Location = glGetUniformLocation(shaderId, ID_UNIFORM_PROJECTION);
    i32 color_Location = glGetUniformLocation(shaderId, ID_ColorTint);
    i32 scaleLoc = glGetUniformLocation(shaderId, "_LODScale");
    i32 skirtLoc = glGetUniformLocation(shaderId, "_IS_SKIRT");
    i32 camPosLoc = glGetUniformLocation(shaderId, ID_CameraPosition);

    f32 terrainY = transform.position[1];
    f32 camx = camTransform.position[0];
    f32 camz = camTransform.position[2];
    if (terrain.config.fixTerrain) {
        camx = 0;
        camz = 0;
    }
    i32 gridPosX = static_cast<f32>( static_cast<i32>(camx) );
    i32 gridPosZ = static_cast<f32>( static_cast<i32>(camz) );

    // Logging
    // i32 frame  = Engine::GetInstance()->frameCount;
    // printf(" [TerrainPass] [Frame %d] Camera Position: %d, %d \n", frame, gridPosX, gridPosZ);
    // endlogging

    vec2 viewPosXZ = {0, 0};
    f32 yMax = FLT_MAX / 2.0f;
    f32 yMin = -yMax;

    // Draw Lambda
    auto DrawMesh = [&](ClipmapMesh& mesh, f32 ox, f32 oz,
        f32 scale, f32 skirt
#ifdef DRAW_DEBUG_TERRAIN_COLORS
        , vec4 color
#endif
        )
    {
        vec3 aabbMin = {ox, yMin, oz};
        vec3 aabbMax = {ox + mesh.sizeX * scale, yMax, oz + mesh.sizeZ * scale};
        bool culled = !IsInsideFrustum(aabbMin, aabbMax, frustumPlanes);
        if (culled) {
            return;
        }

        mat4 matModel;
        glm_mat4_identity(matModel);
        glm_translate(matModel, vec3{ox, terrainY, oz});
        glm_scale(matModel, vec3{scale, 1.0f, scale});

        glUniformMatrix4fv(model_Location, 1, GL_FALSE, (f32*)matModel);
        glUniformMatrix4fv(view_Location, 1, GL_FALSE, (f32*)camera.viewMatrix);
        glUniformMatrix4fv(proj_Location, 1, GL_FALSE, (f32*)camera.projectionMatrix);
        glUniform1f(scaleLoc, scale);
        glUniform1f(skirtLoc, skirt);

        glUniform2fv(camPosLoc, 1, (const f32*)viewPosXZ);
#ifdef DRAW_DEBUG_TERRAIN_COLORS
        glUniform4fv(color_Location, 1, (const f32*)color);
#endif
        glBindVertexArray(mesh.vao);
        glDrawElements(GL_TRIANGLES, mesh.indexCount, GL_UNSIGNED_INT, nullptr);
    };


#ifdef DRAW_DEBUG_TERRAIN_COLORS
    vec4 color1 = {0.65, 0.52, 0.78255, 1.0};
    vec4 color2 = {0.65, 1.0, 0.85, 1.0};
    vec4 color3 = {0.0, 1.0, 1.0, 1.0};
    vec4 color4 = {0.25f, 0.25f, 0.25f, 1.0};
    vec4 color5 = {0.5, 0.5, 1.0, 1.0};
#endif

    f32 R = terrain.config.R;
    f32 M = terrain.config.M;
    f32 Gap = terrain.config.Gap;
    i32 LODS = terrain.config.LODS;
    // Central chunk
    {
        viewPosXZ[0] = gridPosX;
        viewPosXZ[1] = gridPosZ;
        f32 offset = std::floor(-R * 0.5f);
        f32 x = viewPosXZ[0] + offset;
        f32 z = viewPosXZ[1] + offset;
#ifdef DRAW_DEBUG_TERRAIN_COLORS
        DrawMesh(terrain.centerMesh, x, z, 1.0f, 0.0f, color1);
#else
        DrawMesh(terrain.centerMesh, x, z, 1.0f, 0.0f);
#endif
    }

    // Rings around center starting from scale = 1
    for (i32 i = 0; i < LODS; i++) {

        i32 x0, x1, x2, x3, xgap = 0.0;
        i32 z0, z1, z2, z3, zgap = 0.0;
        // Coordinates for vertical trims
        i32 trimVertL, trimVertR, trimVertZ = 0;
        // Coordinates for horizontal trims
        i32 trimHorLow, trimHorHigh, trimHorX = 0;
        // Coordinates for vertical skirts
        i32 skirtVertLeft = 0, skirtVertRight = 0, skirtVertZ = 0;
        // Coordinates for horizontal skirts
        i32 skirtZLow = 0, skirtZHigh = 0, skirtHorX = 0;

        i32 scale = static_cast<i32>(1 << i);
        i32 stepsX = (i32)(gridPosX / scale);
        i32 stepsZ = (i32)(gridPosZ / scale);
        i32 camSnapX = stepsX * scale;
        i32 camSnapZ = stepsZ * scale;
        // if (frameCount % 120 == 0)
            // printf("level %i, stepsX %i, stepsZ %i, camSnapX %i, camSnapZ %i \n\n", i, stepsX, stepsZ, camSnapX, camSnapZ);

        viewPosXZ[0] = camSnapX;
        viewPosXZ[1] = camSnapZ;

        i32 r = static_cast<i32>(R * scale);
        i32 m = static_cast<i32>(M * scale);
        i32 gap = static_cast<i32>(Gap * scale);

        x0 = std::floor(-r) + camSnapX;
        z0 = std::floor(-r) + camSnapZ;

        x1 = x0 + m;
        xgap = x1 + m;
        x2 = xgap + gap;
        x3 = x2 + m;

        z1 = z0 + m;
        zgap = z1 + m;
        z2 = zgap + gap;
        z3 = z2 + m;

        // region Trims Coordinate Calculation
        trimVertZ = z0 - scale; // constant for both vertical trims
        trimHorX = x0; // constant for both horizontal trims


        if (stepsX >= 0) {
            trimVertL = (x0 - scale);
            skirtVertLeft = trimVertL;

            if (stepsX % 2 == 0) {
                trimVertR = (x3 + m);
                skirtVertRight = trimVertR + scale;
            }
            else {
                trimVertR = trimVertL - scale;
                skirtVertRight = trimVertR;
            }
        }
        else {
            trimVertR = (x3 + m);
            skirtVertRight = trimVertR + scale;

            if (stepsX % 2 != 0) {
                trimVertL = trimVertR + scale;
                skirtVertLeft = trimVertL + scale;
            }
            else {
                trimVertL = x0 - scale;
                skirtVertLeft = trimVertL;
            }
        }

        if (stepsZ >= 0) {
            trimHorLow = (z0 - scale);
            skirtZLow = trimHorLow;

            if (stepsZ % 2 == 0) {
                trimHorHigh = (z3 + m);
                skirtZHigh = trimHorHigh + scale;
            }
            else {
                trimHorHigh = trimHorLow - scale;
                skirtZHigh  = trimHorHigh;
                trimVertZ -= scale;
            }
        }
        else {
            trimHorHigh = (z3 + m);
            skirtZHigh = trimHorHigh + scale;
            if (stepsZ % 2 != 0) {
                trimHorLow = trimHorHigh + scale;
                skirtZLow = trimHorLow + scale;
                trimVertZ += scale;
            }
            else {
                trimHorLow = z0 - scale;
                skirtZLow = trimHorLow;
            }
        }
        skirtHorX = trimHorX - scale;
        skirtVertZ = trimVertZ;

        // printf("LOD lvl %d\n", i);
        // printf("skirtVertLeft: %i\n", skirtVertLeft);
        // printf("skirtVertRight: %i\n", skirtVertRight);
        // printf("skirtVertZ: %i\n", skirtVertZ);
        // printf("skirtZLow: %i\n", skirtZLow);
        // printf("skirtZHigh: %i\n", skirtZHigh);
        // printf("skirtHorX: %i\n", skirtHorX);


//endregion

// region Drawing
#ifdef DRAW_DEBUG_TERRAIN_COLORS
        DrawMesh(terrain.blockMesh, x0, z0, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x1, z0, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x2, z0, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x3, z0, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x0, z1, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x3, z1, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x0, z2, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x3, z2, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x0, z3, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x1, z3, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x2, z3, scale, 0.0f, color4);
        DrawMesh(terrain.blockMesh, x3, z3, scale, 0.0f, color4);
        DrawMesh(terrain.fixUpXMesh, x0, zgap, scale, 0.0f, color2);
        DrawMesh(terrain.fixUpXMesh, x3, zgap, scale, 0.0f, color2);
        DrawMesh(terrain.fixUpZMesh, xgap, z0, scale, 0.0f, color3);
        DrawMesh(terrain.fixUpZMesh, xgap, z3, scale, 0.0f, color3);
        if (i < LODS - 1) {
            DrawMesh(terrain.trimZMesh, trimVertL, trimVertZ, scale, 0.0f, color5);
            DrawMesh(terrain.trimZMesh, trimVertR, trimVertZ, scale, 0.0f, color5);
            DrawMesh(terrain.trimXMesh, trimHorX, trimHorLow, scale, 0.0f, color5);
            DrawMesh(terrain.trimXMesh, trimHorX, trimHorHigh, scale, 0.0f, color5);
        }

        // DrawMesh(terrain.zeroAreaX1, skirtHorX, skirtZHigh, scale, 1.0f, color3);
        // DrawMesh(terrain.zeroAreaX2, skirtHorX, skirtZLow, scale, 1.0f, color3);
        // DrawMesh(terrain.zeroAreaZ1, skirtVertLeft, skirtVertZ, scale, 1.0f, color3);
        // DrawMesh(terrain.zeroAreaZ2, skirtVertRight, skirtVertZ, scale, 1.0f, color3);
#else
        DrawMesh(terrain.blockMesh, x0, z0, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x1, z0, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x2, z0, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x3, z0, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x0, z1, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x3, z1, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x0, z2, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x3, z2, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x0, z3, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x1, z3, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x2, z3, scale, 0.0f);
        DrawMesh(terrain.blockMesh, x3, z3, scale, 0.0f);
        DrawMesh(terrain.fixUpXMesh, x0, zgap, scale, 0.0f);
        DrawMesh(terrain.fixUpXMesh, x3, zgap, scale, 0.0f);
        DrawMesh(terrain.fixUpZMesh, xgap, z0, scale, 0.0f);
        DrawMesh(terrain.fixUpZMesh, xgap, z3, scale, 0.0f);

        if (i < LODS - 1) {
            DrawMesh(terrain.trimZMesh, trimVertL, trimVertZ, scale, 0.0f);
            DrawMesh(terrain.trimZMesh, trimVertR, trimVertZ, scale, 0.0f);
            DrawMesh(terrain.trimXMesh, trimHorX, trimHorLow, scale, 0.0f);
            DrawMesh(terrain.trimXMesh, trimHorX, trimHorHigh, scale, 0.0f);
        }
        // DrawMesh(terrain.zeroAreaX1, skirtHorX, skirtZHigh, scale, 1.0f);
        // DrawMesh(terrain.zeroAreaX2, skirtHorX, skirtZLow, scale, 1.0f);
        // DrawMesh(terrain.zeroAreaZ1, skirtVertLeft, skirtVertZ, scale, 1.0f);
        // DrawMesh(terrain.zeroAreaZ2, skirtVertRight, skirtVertZ, scale, 1.0f);
#endif

//endregion
    }

    // Reset State
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindVertexArray(0);
    GL_UseShaderAndCount(0);
}

//endregion









void GL_TransparentPass(GameScene& scene,
                        Camera& camera,
                        AssetManager& assets) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
}


// region Post-Processing
void SSR(const RenderTarget& target,
         const PostProcessStack& stack,
         Camera& camera,
         AssetManager& assets) {

    GL_PrepareRenderFrameBufferToScreen(stack.postProcessB_FB);

    Shader& shaderSSR = assets.GetShader(assets.shaderSSR);
    auto ssrShaderId = shaderSSR.GetShaderId();
    GL_UseShaderAndCount(ssrShaderId);

    mat4 inverseProjection;
    glm_mat4_inv(camera.projectionMatrix, inverseProjection);
    shaderSSR.SetMat4(ID_UNIFORM_VIEW, camera.viewMatrix);
    shaderSSR.SetMat4(ID_UNIFORM_PROJECTION, camera.projectionMatrix);
    shaderSSR.SetMat4(ID_UNIFORM_PROJECTION_INVERSE, inverseProjection);

    glUniform1f(glGetUniformLocation(ssrShaderId, ID_FAR_PLANE), camera.farPlane);
    glUniform1f(glGetUniformLocation(ssrShaderId, ID_NEAR_PLANE), camera.nearPlane);

    glBindTextureUnit(0, stack.postProcessA_Texture);
    glBindTextureUnit(1, target.normalTexture);
    glBindTextureUnit(2, stack.postProcessA_DepthTex);

    // glActiveTexture(GL_TEXTURE0);
    // glBindTexture(GL_TEXTURE_2D, stack.postProcessA_Texture);
    // glUniform1i(glGetUniformLocation(ssrShaderId, ID_COLOR_TEX), 0);
    //
    // glActiveTexture(GL_TEXTURE1);
    // glBindTexture(GL_TEXTURE_2D, target.normalTexture);
    // glUniform1i(glGetUniformLocation(ssrShaderId, ID_NORMALS_TEX), 1);
    //
    // glActiveTexture(GL_TEXTURE2);
    // glBindTexture(GL_TEXTURE_2D, stack.postProcessA_DepthTex);
    // glUniform1i(glGetUniformLocation(ssrShaderId, ID_DEPTH_TEX), 2);

    GL_RenderScreenQuad(target);
}


void Bloom(const RenderTarget& target,
           const PostProcessStack& stack,
           AssetManager& assets,
           bool readFromBufferA,

           f32 BloomExposure,
           f32 BloomThreshold) {


    auto sourceFrameTextureId =  readFromBufferA ? stack.postProcessA_Texture : stack.postProcessB_Texture;
    // Downsampling
    i32 count = stack.bloomMipmaps.size();
    for (size_t pass = 0; pass < count; pass++) {


        auto& mip = stack.bloomMipmaps[pass];
        vec2 dim = {1.0f / mip.sizeX, 1.0f / mip.sizeY};
        GLuint shaderId{};

        glBindFramebuffer(GL_FRAMEBUFFER, mip.fbo);
        glViewport(0, 0, mip.sizeX, mip.sizeY);
        // USING DIFFERENT SHADER FOR 1st pass
        if (pass == 0) {

            auto& downSampleFShader = assets.GetShader(assets.shaderBloomDownsampleFirst);
            shaderId = downSampleFShader.GetShaderId();
            GL_UseShaderAndCount(shaderId);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, sourceFrameTextureId);

            downSampleFShader.SetTexture("u_InputTexture", 0);
            downSampleFShader.SetVec2("u_TexelSize", dim);
            downSampleFShader.SetFloat("u_Threshold", BloomThreshold);
        }
        else {
            auto& prevMip = stack.bloomMipmaps[pass - 1];
            Shader& downSampleShader = assets.GetShader(assets.shaderBloomDownsample);
            shaderId = downSampleShader.GetShaderId();
            GL_UseShaderAndCount(shaderId);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, prevMip.texture);
            downSampleShader.SetTexture("u_InputTexture", 0);
            downSampleShader.SetVec2("u_TexelSize", dim);
        }
        GL_RenderScreenQuad(renderTarget);
    }
    // Upsampling
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_ONE, GL_ONE);

        auto& upSampleShader = assets.GetShader(assets.shaderBloomUpSample);
        auto shaderId = upSampleShader.GetShaderId();
        GL_UseShaderAndCount(shaderId);
        upSampleShader.SetFloat("u_FilterRadius", 0.005f);

        for (i32 pass = count - 1; pass >= 1; pass--) {
            auto& mipSrc = stack.bloomMipmaps[pass];
            auto& mipTarget = stack.bloomMipmaps[pass - 1];

            glBindFramebuffer(GL_FRAMEBUFFER, mipTarget.fbo);
            glViewport(0, 0, mipTarget.sizeX, mipTarget.sizeY);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, mipSrc.texture);
            upSampleShader.SetTexture("u_InputTexture", 0);

            GL_RenderScreenQuad(renderTarget);
        }
        glDisable(GL_BLEND);
    }

    // Composition
    {
        if (readFromBufferA)
            GL_PrepareRenderFrameBufferToScreen(stack.postProcessB_FB);
        else
            GL_PrepareRenderFrameBufferToScreen(stack.postProcessA_FB);

        glViewport(0, 0, target.width, target.height);
        auto& composeShader = assets.GetShader(assets.shaderBloomComposite);
        GL_UseShaderAndCount(composeShader.GetShaderId());

        composeShader.SetFloat("u_Exposure", BloomExposure);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sourceFrameTextureId);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, stack.bloomMipmaps[0].texture);

        GL_RenderScreenQuad(renderTarget);
    }
}


void GL_PostProcessPass(const RenderTarget& target,
                        const PostProcessStack& stack,
                        AssetManager& assets,
                        Camera& camera,
                        const GraphicsSettings& settings) {

    i32 buffer = 0;
    // SSR writes to B_Buffer
    if (settings.PostProcess_SSR) {
        SSR(target, stack, camera, assets);
        buffer++;
    }
    // Bloom writes to A_Buffer
    if (settings.PostProcess_Bloom) {
        Bloom(target, stack, assets, buffer%2==0, settings.BloomExposure, settings.BloomThreshold);
        buffer++;
    }

    u32 finalTex = buffer%2==0 ? stack.postProcessA_Texture : stack.postProcessB_Texture;
    GL_RenderPostProcessBufferToScreen(settings, assets, finalTex);
}
//endregion



//region UI pass
void GL_UIPass(RenderTarget& target, GameScene& scene, AssetManager& assets, EditorGUI* gui) {
    constexpr i32 quadIndexCount = 6;
    auto& camTransform = scene.GetCameraTransform();
    imax count = scene.activeUIHandles.size();
    if (count == 0) {
        if (gui != nullptr) {
            gui->RenderFrame();
        }
        return;
    }
    vec2 screenSize = {(f32)target.width, (f32)target.height};
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    // glEnable(GL_CULL_FACE);
    // glCullFace(GL_FRONT);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (size_t i = 0; i < count; i++) {
        Handle h = scene.activeUIHandles[i];
        auto& uiObj = scene.uiObjects.GetItemRef(h);
        auto& material = assets.materials.GetItemRef(uiObj.hMaterial);
        auto& shader = assets.shaders.GetItemRef(material.shaderHandle);

        GL_UseShaderAndCount(shader.GetShaderId());
        GL_UseMaterial(material, assets, scene.camera, camTransform);
        GL_UseShaderAndCount(shader.GetShaderId());

        vec4 positionSize = {uiObj.position[0], uiObj.position[1], uiObj.size[0], uiObj.size[1]};
        if (!uiObj.hMainTex.IsEmpty()) {
            Texture& tex = assets.textures.GetItemRef(uiObj.hMainTex);
            GL_BindTexture(tex, 0);
        }
        shader.SetFloat("_ShadeTint", uiObj.shadeTint);
        shader.SetVec4("u_PositionSize", positionSize);
        shader.SetVec2("u_ScreenResolution", screenSize);

        glBindVertexArray(uiObj.vao);
        glDrawElements(GL_TRIANGLES, quadIndexCount, GL_UNSIGNED_INT, nullptr);
    }

    if (gui != nullptr) {
        gui->RenderFrame();
    }

    GL_CleanState();
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
}
//endregion




void GL_RenderScene(Engine& engine) {

    BindRenderTarget(renderTarget);
    auto& settings = engine.graphicsSettings;
    auto& camera = engine.scene.camera;
    auto& assets = engine.assets;
    GameScene& scene = engine.scene;

    frameData.currentSkyboxTex = FindSkyboxTexture(assets, scene);

    bool postProcess = settings.PostProcess_On;
    if (engine.renderViewMode.shadingMode != RendererViewMode::Full_Lighting) {
        postProcess = false;
    }

#ifdef DEBUG_FLAGS
    std::cout << "postProcess: "<<postProcess<<", ShadingMode:"<<engine.renderViewMode.shadingMode<<std::endl;
#endif

    GL_OpaquePass(scene, camera, assets);
    GL_InstancedPass(renderTarget, assets, camera, scene);

    GL_TerrainPass(renderTarget, scene, camera, assets);
    GL_VegetationPass(assets, camera, scene);

    GL_DeferredLightingPass(renderTarget, ppStack, scene, camera, assets, engine.renderViewMode);
    GL_CopyDepthBufferToPostProcess(renderTarget, ppStack);

    if (settings.SkyboxOn) {
        GL_SkyboxPass(scene, assets, ppStack.postProcessA_FB);
    }

    // Transparent Pass
    // GL_ForwardRenderTransparent(engine.scene, camera, assets);

    if (postProcess) {
        GL_PostProcessPass(renderTarget, ppStack, assets, camera, settings);
    }
    else {
        GL_RenderPostProcessBufferToScreen(settings, assets, ppStack.postProcessA_Texture);
    }
    GL_CleanState();

    GL_UIPass(renderTarget, scene, assets, &engine.gui);
    GL_CleanState();
}

// endregion
