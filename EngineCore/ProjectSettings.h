#pragma once

#include "string"
#include "cglm/cglm.h"
#include "MyTypes.h"
#include "vector4.h"

struct ProjectSettings {
    static std::string RootAbsPath;
    static std::string ResourcesAbsPath;
    f32 EditorCamera_Move_Speed;
    f32 EditorCamera_Rotation_Speed;
    i32 EditorCamera_FOV;


    bool Window_Fullscreen;
    i32 Window_StartWidth;
    i32 Window_StartHeight;
};




struct GraphicsSettings {
    bool ForceSceneColorOverride;
    vector4 Ambient_Light_Color;
    vector4 Direct_Light_Color;
    f32 Ambient_Light_Brightness;
    f32 Direct_Light_Intensity;

    f32 GammaValue = 2.2f;
    bool GammaCorrectionOn;

    bool ShadowsOn;
    bool SkyboxOn;

    bool PostProcess_On;
    bool PostProcess_SSR;
    bool PostProcess_Bloom;
    bool PostProcess_DOF;
    bool PostProcess_SSAO;
    bool PostProcess_ToneMapping;
    bool PostProcess_BW;

    bool DevRenderDepths;
    bool DevRenderNormals;
    bool DevRenderUvs;

    f32 BloomExposure = 1.2f;
    f32 BloomThreshold = 0.5f;

};

