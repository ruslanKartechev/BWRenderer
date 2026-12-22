#version 460 core

///section Vertex
layout (location = 0) in vec2 position;

out vec4 vColor;
out vec2 vUV;
out vec3 FragPos;

layout(binding = 0) uniform sampler2D _HeightMap;

uniform mat4 MATRIX_MODEL;
uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;

uniform vec4 _ColorTint;
uniform vec4 _TerrainSize;
uniform vec2 _CameraPosition;
uniform float _LODScale;
uniform float _IS_SKIRT;


float GetWorldPosHeight(vec2 worldPos){
    vec2 uv = (worldPos.xy + _TerrainSize.xy * 0.5 + 0.5) / _TerrainSize.xy;
    return texture(_HeightMap, (uv)).r;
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

float CalculateHeight(float hRaw){
    return hRaw * _TerrainSize.z * 10;
}



void main(){
    vec2 halfSize = _TerrainSize.xy * 0.5;
    vec3 flatPos = (MATRIX_MODEL * vec4(position.x, 0.0, position.y, 1.0)).xyz;
    vUV = (flatPos.xz + halfSize + 0.5f) / _TerrainSize.xy;

    vec2 d = abs(flatPos.xz - _CameraPosition) / _LODScale;
    float dMax = max(d.x, d.y);
    float alpha = clamp((dMax - 24.0) / 6.0, 0.0, 1.0);
    float hRaw = texture(_HeightMap, vUV).r;
    float hCoarsed = SampleCoarseHeight(flatPos.xz);
    float hBlendedRaw = mix(hRaw, hCoarsed, alpha);
    float h = (hRaw * _TerrainSize.z);

    vec4 localPos = vec4(position.x, h, position.y, 1.0);
    FragPos = (MATRIX_MODEL * localPos).xyz;
    gl_Position = (MATRIX_PROJECTION * MATRIX_VIEW * MATRIX_MODEL) * localPos;

}
///endsection






///section Fragment
#define DEBUG_COLORS__

layout(location = 0) out vec4 gAlbedoSmoothness;
layout(location = 1) out vec4 gNormal;

layout(binding = 0) uniform sampler2D _HeightMap;
layout(binding = 1) uniform sampler2D _BiomeMap;
layout(binding = 2) uniform sampler2DArray _TerrainAlbedoArray;
layout(binding = 3) uniform sampler2DArray _TerrainNormalArray;

in vec4 vColor;
in vec2 vUV;
in vec3 FragPos;

uniform float _SMOOTHNESS;
uniform float _SSR_POWER;
uniform vec4 _BASE_MAP_TO;
uniform vec4 _TerrainSize;
uniform float NORMAL_STRENGTH = 0.5;

const float textureScale = 0.2; // repeat every 5 units
const float HEIGHT_SCALE = 10.0;


float GetTrueHeight(vec2 uv) {
    float hRaw = texture(_HeightMap, fract(uv)).r;
    return hRaw * _TerrainSize.z;
}

void main(){
    vec2 uv = vUV;
    vec2 texelSize = 1.0 / _TerrainSize.xy;
    float hLeft  = GetTrueHeight(uv - vec2(texelSize.x, 0.0));
    float hRight = GetTrueHeight(uv + vec2(texelSize.x, 0.0));
    float hDown  = GetTrueHeight(uv - vec2(0.0, texelSize.y));
    float hUp    = GetTrueHeight(uv + vec2(0.0, texelSize.y));

    vec3 N = normalize(vec3(hLeft - hRight, 2.0, hDown - hUp));
    vec2 worldUV = FragPos.xz * textureScale;

    int biomeId = clamp(int(texture(_BiomeMap, uv).r) - 1, 0, 11);
//    biomeId = 0;
    vec3 albedo = texture(_TerrainAlbedoArray, vec3(worldUV, float(biomeId))).rgb;

    vec3 T = normalize(vec3(N.y, -N.x, 0.0)); // cross(N, vec3(0, 0, 1)), always orthogonal to N
    vec3 B = cross(T, N);                     // Already unit length, points along +Z when flat
    vec3 detailN = texture(_TerrainNormalArray, vec3(worldUV, float(biomeId))).xyz * 2.0 - 1.0;
    detailN.xy *= NORMAL_STRENGTH;
    mat3 TBN = mat3(T, B, N);
    vec3 worldNormal = normalize(TBN * detailN);

    vec4 finalColor = vec4(albedo, 1.0);
    finalColor = clamp(finalColor, vec4(0.0), vec4(1.0));

    gAlbedoSmoothness = vec4(finalColor.xyz, _SMOOTHNESS);
    gNormal = vec4(worldNormal, _SSR_POWER);

#ifdef DEBUG_COLORS
        gAlbedoSmoothness = vec4(vColor.rgb, _SMOOTHNESS);
#endif
}
///endsection


