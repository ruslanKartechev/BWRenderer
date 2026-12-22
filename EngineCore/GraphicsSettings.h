#pragma once
#include "MyTypes.h"
#include "vector4.h"


struct RendererViewMode {

    static constexpr i32 Full_Lighting = 0;
    static constexpr i32 Debug_Albedo = 1;
    static constexpr i32 Debug_UV = 2;
    static constexpr i32 Debug_Normals = 3;
    static constexpr i32 Debug_AO = 4;
    static constexpr i32 Debug_Roughness = 5;
    static constexpr i32 Debug_Metallic = 6;
    static constexpr i32 Direct_Light_Only = 7;
    static constexpr i32 Additional_Lights_Only = 8;

    // 0 Full-lighting
    // 1 Debug-Albedo
    // 2 Debug-UV
    // 3 Debug-Normals
    // 4 Debug-AO
    // 5 Debug-Roughness
    // 6 Debug-Metallic
    // 7 Direct-Light-Only
    // 8 Additional-Lights-Only
    i32 shadingMode = Full_Lighting;


};


struct GraphicsSettings {
    bool ForceSceneColorOverride;
    vector4 Ambient_Light_Color;
    vector4 Direct_Light_Color;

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


    f32 BloomExposure = 1.2f;
    f32 BloomThreshold = 0.5f;

};
