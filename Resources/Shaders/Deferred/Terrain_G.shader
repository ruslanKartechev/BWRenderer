#version 460 core

///section Vertex
layout (location = 0) in vec2 position;

out vec4 vColor;
out vec2 vUV;
out vec3 FragPos;

layout (binding = 0) uniform sampler2D _HEIGHT_MAP;

uniform mat4 MATRIX_MODEL;
uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;

uniform vec4 _ColorTint;
uniform vec4 _TerrainSize;
uniform vec2 _CameraPosition;
uniform float _LODScale;
uniform float _IS_SKIRT;

const float TERRAIN_HEIGHT_POWER = 3.0;

float GetWorldPosHeight(vec2 worldPos){
    vec2 uv = (worldPos.xy + _TerrainSize.xy * 0.5 + 0.5) / _TerrainSize.xy;
    return texture(_HEIGHT_MAP, (uv)).r;
}

float SampleCoarseHeight(vec2 worldPos){
    float cStep = _LODScale * 2.0; // next one is twice as big
    vec2 origin = floor(worldPos / cStep) * cStep;
    vec2 t = (worldPos - origin) / cStep;

    float h00 = GetWorldPosHeight(origin);
    float h10 = GetWorldPosHeight(origin + vec2(cStep, 0.0));
    float h01 = GetWorldPosHeight(origin + vec2(0.0, cStep));
    float h11 = GetWorldPosHeight(origin + vec2(cStep, cStep));
    // Barycentric interpolation
    if (t.x + t.y < 1.0) {
        // Upper Left Triangle
        return h00 + t.x * (h10 - h00) + t.y * (h01 - h00);
    } else {
        // Bottom Right Triangle
        return h11 + (1.0 - t.x) * (h01 - h11) + (1.0 - t.y) * (h10 - h11);
    }
}

float CalculateHeight(float hRaw, float offset){
    float h = pow(hRaw * _TerrainSize.z, TERRAIN_HEIGHT_POWER) - offset;
    return h;
}
float GetDownOffset(){
    return pow(0.5 * _TerrainSize.z, TERRAIN_HEIGHT_POWER);
}

void main(){
    vec2 halfSize = _TerrainSize.xy * 0.5;
    float hScale = _TerrainSize.z;
    float downOffset = GetDownOffset();
    vec3 flatPos = (MATRIX_MODEL * vec4(position.x, 0.0, position.y, 1.0)).xyz;
    vUV = (flatPos.xz + halfSize + 0.5f) / _TerrainSize.xy;

    vec2 d = abs(flatPos.xz - _CameraPosition) / _LODScale;
    float dMax = max(d.x, d.y);
    float alpha = clamp((dMax - 24.0) / 6.0, 0.0, 1.0);
    float hRaw = texture(_HEIGHT_MAP, vUV).r;
    float hCoarsed = SampleCoarseHeight(flatPos.xz);
    float hBlendedRaw = mix(hRaw, hCoarsed, alpha);
    float h = CalculateHeight(hRaw, downOffset);
    if (_IS_SKIRT > 0.5) {
        float isBottom = mod(float(gl_VertexID), 2.0);
        float hCoarseFinal = CalculateHeight(hCoarsed, downOffset);
        float epsilonDrop = 0.01 * _LODScale;
        h = mix(h, hCoarseFinal, isBottom);
    }
    vec4 localPos = vec4(position.x, h, position.y, 1.0);
    FragPos = (MATRIX_MODEL * localPos).xyz;
    gl_Position = (MATRIX_PROJECTION * MATRIX_VIEW * MATRIX_MODEL) * localPos;
    vColor = vec4(_ColorTint.xyz, 1.0);
}
///endsection






///section Fragment
#define DEBUG_COLORS__

layout(location = 0) out vec4 gAlbedoSmoothness;
layout(location = 1) out vec4 gNormal;

layout(binding = 0) uniform sampler2D _HEIGHT_MAP;
layout(binding = 1) uniform sampler2D _SPLAT_MAP;
layout(binding = 2) uniform sampler2D _TERRAIN_TEX_1;
layout(binding = 3) uniform sampler2D _TERRAIN_TEX_2;
layout(binding = 4) uniform sampler2D _TERRAIN_TEX_3;
layout(binding = 5) uniform sampler2D _TERRAIN_TEX_4;

in vec4 vColor;
in vec2 vUV;
//in vec3 vNormal;
//in mat3 out_TBN;
in vec3 FragPos;

uniform float _METALLIC;
uniform float _SMOOTHNESS;
uniform float _SSR_POWER;
uniform vec4 _BASE_MAP_TO;
uniform vec4 _TerrainSize;

const float textureScale = 0.1; // repeat every 5 units
const float TERRAIN_HEIGHT_POWER = 3.0;

float GetTrueHeight(vec2 uv) {
    float hRaw = texture(_HEIGHT_MAP, fract(uv)).r;
    return pow(hRaw * _TerrainSize.z, TERRAIN_HEIGHT_POWER);
}

void main(){
    vec2 uv = vUV;
    vec2 texelSize = 1.0 / _TerrainSize.xy;
    float hLeft  = GetTrueHeight(uv - vec2(texelSize.x, 0.0));
    float hRight = GetTrueHeight(uv + vec2(texelSize.x, 0.0));
    float hDown  = GetTrueHeight(uv - vec2(0.0, texelSize.y));
    float hUp    = GetTrueHeight(uv + vec2(0.0, texelSize.y));

    vec3 normal = normalize(vec3(hLeft - hRight, 2.0, hDown - hUp));

    vec4 splatMask = texture(_SPLAT_MAP, uv);
    float w1 = splatMask.x;
    float w2 = splatMask.y;
    float w3 = splatMask.z;
    float w4 = splatMask.w;
    vec2 worldUV = FragPos.xz * textureScale;
    vec4 col1 = texture(_TERRAIN_TEX_1, worldUV) * w1;
    vec4 col2 = texture(_TERRAIN_TEX_2, worldUV) * w2;
    vec4 col3 = texture(_TERRAIN_TEX_3, worldUV) * w3;
    vec4 col4 = texture(_TERRAIN_TEX_4, worldUV) * w4;
    vec4 finalColor = col1 + col2 + col3 + col4;

    finalColor = clamp(finalColor, vec4(0.0), vec4(1.0));

    gAlbedoSmoothness = vec4(finalColor.xyz, _SMOOTHNESS);
    gNormal = vec4(normal, _SSR_POWER);

    #ifdef DEBUG_COLORS
        gAlbedoSmoothness = vec4(vColor.rgb, _SMOOTHNESS);
    #endif
}
///endsection


