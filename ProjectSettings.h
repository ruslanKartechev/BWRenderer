#pragma once

#include "string"
#include "cglm/cglm.h"
#include "MyTypes.h"


struct ProjectSettings {
    static std::string RootPath;
    static std::string ResourcesPath;

    vec4 Ambient_Light_Color;
    vec4 Direct_Light_Color;

    f32 Ambient_Light_Brightness;
    f32 Direct_Light_Intensity;
    f32 Camera_Move_Speed;
    f32 Camera_Rotation_Speed;
    f32 BloomExposure = 1.2f;
    f32 BloomThreshold = 0.5f;
    f32 GammaValue = 2.2f;

    bool UseGammaCorrection;
    bool RenderShadows;
    bool RenderSkyBox;
    bool PostProcess;

    bool PostProcess_SSR;
    bool PostProcess_Bloom;
    bool PostProcess_DOF;
    bool PostProcess_SSAO;
    bool PostProcess_ToneMapping;
    bool PostProcess_BW;

    bool DebugVisualizeLightSources;

    bool DevRenderUvs;
    bool DevRenderDepths;
    bool DevRenderNormals;
    bool DevRenderColors;

};

