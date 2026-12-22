#version 460 core

///section Vertex

layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
out vec2 v_uv;

void main() {
    gl_Position = vec4(pos.x, pos.y, 0.0, 1.0);
    v_uv = uv;
}

///endsection


///section Fragment
#define DEBUG_ALBEDO_
#define DEBUG_UVS_
#define DEBUG_NORMALS_
#define DEBUG_AO_
#define DEBUG_ROUGHNESS_
#define DEBUG_METALLIC_
#define DEBUG_DIRECT_LIGHT_ONLY_
#define DEBUG_ADDITIONAL_LIGHT_ONLY_

struct DirectionalLight {
    vec4 directionPad;   // xyz = light travel direction, w = unused
    vec4 colorIntensity; // rgb = color,                  w = intensity
};

struct PointLight {
    vec4 positionRadius; // xyz = world pos, w = radius
    vec4 colorIntensity; // rgb = color,     w = intensity
};

struct SpotLight {
    vec4 positionRadius; // xyz = world pos,      w = radius
    vec4 colorIntensity; // rgb = color,          w = intensity
    vec4 directionInner; // xyz = normalized dir, w = cos(innerAngle)
    vec4 outerPad;       // x   = cos(outerAngle)
};

// vertex Inputs
in vec2 v_uv;
layout(location = 0) out vec4 FragColor;

// uniforms
layout(binding = 0) uniform sampler2D u_gAlbedo;
layout(binding = 1) uniform sampler2D u_gNormal;
layout(binding = 2) uniform sampler2D u_gORM;
layout(binding = 3) uniform sampler2D u_gDepth;
layout(binding = 4) uniform samplerCube u_Skybox;

layout(std430, binding = 0) readonly buffer DirectionalLightsBuffer {
    DirectionalLight directionalLightsBuffer[];
};

layout(std430, binding = 1) readonly buffer PointLightsBuffer {
    PointLight pointLightsBuffer[];
};

layout(std430, binding = 2) readonly buffer SpotLightsBuffer {
    SpotLight spotLightsBuffer[];
};

uniform PointLight DIRECTIONAL_LIGHT;

uniform vec3 VIEW_POS;
uniform mat4 MATRIX_INVERSE_PROJECTION;
uniform mat4 MATRIX_INVERSE_VIEW;

uniform float _AMBIENT_LIGHT_INTENSITY;
uniform vec3 _AMBIENT_LIGHT_COLOR;

uniform int _DIRECTIONAL_LIGHTS_COUNT;
uniform int _POINT_LIGHTS_COUNT;
uniform int _SPOT_LIGHTS_COUNT;

// Constants
const float PI = 3.14159265359;
const float MAX_REFLECTION_LOD = 8.0;

const float SSS_DISTORTION = 0.15;
const float SSS_POWER = 2.0;
const float SSS_DIRECT_SCALE = 0.5;
const float SSS_BACK_DIFFUSE_SCALE = 0.5;
const vec3 SSS_TINT = vec3(1.15, 1.2, 0.55);
const float DIFFUSE_WRAP_STR = 0.3;


vec3 ReconstructWorldPos(vec2 uv, float depth) {
    vec4 ndc = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 viewPos = MATRIX_INVERSE_PROJECTION * ndc;
    viewPos /= viewPos.w;
    vec4 worldPos = MATRIX_INVERSE_VIEW * viewPos;
    return worldPos.xyz;
}

// GGX / Trowbridge-Reitz Normal Distribution
float DistributionGGX(float NdotH, float roughness) {
    float a2 = roughness * roughness;
    float denom = (NdotH * NdotH) * (a2 - 1.0) + 1.0;
    return a2 / max(PI * denom * denom, 0.0001);
}

// Schlick-GGX Geometry Term
float GeometrySchlickGGX(float NdotX, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return NdotX / max(NdotX * (1.0 - k) + k, 0.0001);
}

float GeometrySmith(float NdotV, float NdotL, float roughness) {
    return GeometrySchlickGGX(NdotV, roughness) * GeometrySchlickGGX(NdotL, roughness);
}

// Fresnel-Schlick
vec3 FresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 FresnelSchlickRoughness(float cosTheta, vec3 F0, float roughness) {
    return F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}


vec3 EvaluateDirectLight(vec3 N, vec3 V, vec3 L, vec3 radiance,
                         vec3 albedo, float roughness, float metallic,
                         vec3 F0, float translucency) {
    vec3 H = normalize(V + L);

    float NdotV = max(dot(N, V), 0.0001);
    float NdotL = max(dot(N, L), 0.0);
    float NdotH = max(dot(N, H), 0.0);
    float HdotV = max(dot(H, V), 0.0);

    // Cook-Torrance specular
    float D = DistributionGGX(NdotH, roughness);
    float G = GeometrySmith(NdotV, NdotL, roughness);
    vec3  F = FresnelSchlick(HdotV, F0);
    vec3 specular = (D * G * F) / max(4.0 * NdotV * NdotL, 0.0001);

    // Energy-conserving diffuse (with foliage wrap)
    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    float wrap = DIFFUSE_WRAP_STR * translucency;
    float wrappedNdotL = max((dot(N, L) + wrap) / (1.0 + wrap), 0.0);

    vec3 diffuse  = (kD * albedo / PI) * wrappedNdotL * radiance;
    vec3 specOut  = specular * NdotL * radiance;

    // Backside foliage translucency
    vec3 backLightDir = -normalize(L + N * SSS_DISTORTION);
    float forwardScatter = pow(max(dot(V, backLightDir), 0.0), SSS_POWER) * SSS_DIRECT_SCALE;
    float backDiffuse = max(dot(N, -L), 0.0) * SSS_BACK_DIFFUSE_SCALE;
    vec3 trans = (forwardScatter + backDiffuse) * radiance * albedo * translucency;

    return diffuse + specOut + trans;
}

vec3 EvaluatePointLights(vec3 fragWorldPos, vec3 N, vec3 V,
                         vec3 albedo, float roughness, float metallic,
                         vec3 F0, float translucency) // using Epic/Karis windowed attenuation 
{
    vec3 total = vec3(0.0);

    for (int i = 0; i < _POINT_LIGHTS_COUNT; i++) {
        vec3 toLight = pointLightsBuffer[i].positionRadius.xyz - fragWorldPos;
        float radius = pointLightsBuffer[i].positionRadius.w;
        float distSq = dot(toLight, toLight);

        // Cheap squared-distance early out
        if (distSq >= radius * radius || radius <= 0.0001) {
            continue;
        }

        float dist = sqrt(distSq);
        vec3 L = toLight / max(dist, 0.0001);

        // Smooth windowed inverse-square falloff (zero at dist == radius)
        float ratio  = dist / radius;
        float ratio2 = ratio * ratio;
        float window = clamp(1.0 - ratio2 * ratio2, 0.0, 1.0);
        float attenuation = (window * window) / (distSq + 1.0);

        vec3 radiance = pointLightsBuffer[i].colorIntensity.rgb
        * pointLightsBuffer[i].colorIntensity.w
        * attenuation;

        total += EvaluateDirectLight(N, V, L, radiance, albedo, roughness, metallic, F0, translucency);
    }

    return total;
}

vec3 EvaluateDirectionalLights(vec3 N, vec3 V,
                               vec3 albedo, float roughness, float metallic,
                               vec3 F0, float translucency) {
    vec3 total = vec3(0.0);

    for (int i = 0; i < _DIRECTIONAL_LIGHTS_COUNT; i++) {
        vec3 dir = directionalLightsBuffer[i].directionPad.xyz;

        if (dot(dir, dir) < 0.0001) {
            continue;
        }

        vec3 invL = normalize(-dir);
        vec3 radiance = directionalLightsBuffer[i].colorIntensity.rgb
                        * directionalLightsBuffer[i].colorIntensity.w * PI;

        total += EvaluateDirectLight(N, V, invL, radiance, albedo, roughness, metallic, F0, translucency);
    }

    return total;
}

vec3 EvaluateSpotLights(vec3 fragWorldPos, vec3 N, vec3 V,
                        vec3 albedo, float roughness, float metallic,
                        vec3 F0, float translucency) {
    vec3 total = vec3(0.0);

    for (int i = 0; i < _SPOT_LIGHTS_COUNT; i++) {
        vec3 toLight = spotLightsBuffer[i].positionRadius.xyz - fragWorldPos;
        float radius = spotLightsBuffer[i].positionRadius.w;
        float distSq = dot(toLight, toLight);

        if (distSq >= radius * radius || radius <= 0.0001) {
            continue;
        }

        float dist = sqrt(distSq);
        vec3 L = toLight / max(dist, 0.0001);

        // Cone falloff: compare light-to-fragment (-L) against spotlight forward
        vec3 spotDir = normalize(spotLightsBuffer[i].directionInner.xyz);
        float theta    = dot(-L, spotDir);
        float cosInner = spotLightsBuffer[i].directionInner.w;
        float cosOuter = spotLightsBuffer[i].outerPad.x;
        float coneAtten = clamp((theta - cosOuter) / max(cosInner - cosOuter, 0.0001), 0.0, 1.0);
        if (coneAtten <= 0.0) {
            continue;
        }
        coneAtten *= coneAtten;

        // Epic/Karis windowed distance attenuation
        float ratio  = dist / radius;
        float ratio2 = ratio * ratio;
        float window = clamp(1.0 - ratio2 * ratio2, 0.0, 1.0);
        float attenuation = ((window * window) / (distSq + 1.0)) * coneAtten;

        vec3 radiance = spotLightsBuffer[i].colorIntensity.rgb
        * spotLightsBuffer[i].colorIntensity.w
        * attenuation;

        total += EvaluateDirectLight(N, V, L, radiance, albedo, roughness, metallic, F0, translucency);
    }

    return total;
}

void main() {
    float depth = texture(u_gDepth, v_uv).r;
    if (depth >= 0.9999) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }

    vec4 albedoRead = texture(u_gAlbedo, v_uv);
    vec4 normalRead = texture(u_gNormal, v_uv);
    vec4 ormRead    = texture(u_gORM, v_uv);

    vec3 albedo        = albedoRead.rgb;
    vec3 N             = normalize(normalRead.xyz);
    float translucency = normalRead.w;

    // R = AO, G = Roughness, B = Metallic
    float ao           = clamp(ormRead.r, 0.0, 1.0);
    float rawRoughness = clamp(ormRead.g, 0.0, 1.0);
    float roughness    = clamp(rawRoughness, 0.04, 1.0); // Avoid specular divide-by-zero
    float metallic     = clamp(ormRead.b, 0.0, 1.0);

    vec3 fragWorldPos = ReconstructWorldPos(v_uv, depth);
    vec3 V    = normalize(VIEW_POS - fragWorldPos);
    vec3 invL = normalize(-DIRECTIONAL_LIGHT.positionRadius.xyz);
    vec3 L    = -invL;
    vec3 H    = normalize(V + invL);
    float NdotV = max(dot(N, V), 0.0001);
    vec3 R = reflect(-V, N); // reflection direction

    // main light source
    vec3 sunLightColor = DIRECTIONAL_LIGHT.colorIntensity.xyz * DIRECTIONAL_LIGHT.colorIntensity.w * PI;
    // Base reflectance: 0.04 for dielectrics, for metals it is tinted by albedo map
    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    // Indirect ambient + skybox reflections modulated by AO
    vec3 F_env = FresnelSchlickRoughness(NdotV, F0, roughness);
    vec3 kD_env = (vec3(1.0) - F_env) * (1.0 - metallic);
    vec3 ambientDiffuse = _AMBIENT_LIGHT_COLOR * _AMBIENT_LIGHT_INTENSITY * albedo * kD_env;

    float lodLevel = roughness * MAX_REFLECTION_LOD;
    vec3 reflectionColor = textureLod(u_Skybox, R, lodLevel).rgb;
    vec3 environmentSpecular = reflectionColor * F_env * (1.0 - roughness);
    vec3 indirectLight = (ambientDiffuse + environmentSpecular) * ao;

    vec3 directLight = EvaluateDirectionalLights(N, V, albedo, roughness, metallic, F0, translucency);
    vec3 additionalLights = EvaluatePointLights(fragWorldPos, N, V, albedo, roughness, metallic, F0, translucency)
                            + EvaluateSpotLights(fragWorldPos, N, V, albedo, roughness, metallic, F0, translucency);


#if defined(DEBUG_NORMALS)
    FragColor = vec4(N * 0.5 + 0.5, 1.0);
#elif defined(DEBUG_AO)
    FragColor = vec4(vec3(ao), 1.0);
#elif defined(DEBUG_ROUGHNESS)
    FragColor = vec4(vec3(rawRoughness), 1.0);
#elif defined(DEBUG_METALLIC)
    FragColor = vec4(vec3(metallic), 1.0);
#elif defined(DEBUG_ALBEDO)
    FragColor = vec4(albedo, 1.0);
#elif defined(DEBUG_UVS)
    FragColor = vec4(v_uv, 0.0, 1.0);

#else // Calculate lighting

    #if defined(DEBUG_DIRECT_LIGHT_ONLY)
    vec3 outcolor = directLight;
    #elif defined(DEBUG_ADDITIONAL_LIGHT_ONLY)
    vec3 outcolor = additionalLights;
    #else
    vec3 outcolor = directLight + additionalLights + indirectLight;
    #endif

    FragColor = vec4(outcolor, 1.0);
#endif
}
///endsection