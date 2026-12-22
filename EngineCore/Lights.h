#pragma once
#include "Handle.h"
#include "vector4.h"


struct GPUDirectionalLight {
    vector4 positionRadius;     // xyz = light travel direction, w = unused
    vector4 colorIntensity;   // rgb = linear color,           w = intensity
};
static_assert(sizeof(GPUDirectionalLight) == 32);


struct GPUPointLight {
    vector4 positionRadius;   // xyz = world position, w = radius
    vector4 colorIntensity;   // rgb = linear color,   w = intensity
};
static_assert(sizeof(GPUPointLight) == 32);


struct GPUSpotLight {
    vector4 positionRadius;   // xyz = world position,  w = radius
    vector4 colorIntensity;   // rgb = linear color,    w = intensity
    vector4 directionInner;   // xyz = normalized dir,  w = cos(innerAngle)
    vector4 outerPad;         // x   = cos(outerAngle), yzw = reserved
};
static_assert(sizeof(GPUSpotLight) == 64);





struct PointLight {
    GPUPointLight light;

    void SetColorRGB01(f32 r, f32 g, f32 b) {
        light.colorIntensity.SetColorRGB01(r, g, b);
    }

    void SetColorRGB255(i32 r, i32 g, i32 b) {
        light.colorIntensity.SetColorRGB255(r, g, b);
    }

    void SetIntensity(f32 value) {
        light.colorIntensity.w = value;
    }
};

struct SpotLight {
    GPUPointLight light;
    vector4 direction {0.0f, -1.0f, 0.0f, 0.0f}; // xyz = spotlight forward direction
    f32 angleInner = 15.0f;                      // half-angle in degrees (see note below)
    f32 angleOuter = 25.0f;                      // half-angle in degrees

    void SetColorRGB01(f32 r, f32 g, f32 b) {
        light.colorIntensity.SetColorRGB01(r, g, b);
    }

    void SetColorRGB255(i32 r, i32 g, i32 b) {
        light.colorIntensity.SetColorRGB255(r, g, b);
    }

    void SetIntensity(f32 value) {
        light.colorIntensity.w = value;
    }
};

struct SunLight {
    GPUDirectionalLight light;

    void SetColorRGB01(f32 r, f32 g, f32 b) {
        light.colorIntensity.SetColorRGB01(r, g, b);
    }

    void SetColorRGB255(i32 r, i32 g, i32 b) {
        light.colorIntensity.SetColorRGB255(r, g, b);
    }

    void SetIntensity(f32 value) {
        light.colorIntensity.w = value;
    }
};