#version 460 core

///section Vertex

layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
out vec2 v_uv;

void main(){
    gl_Position = vec4(pos.x, pos.y, 0.0, 1.0);
    v_uv = uv;
}

///endsection




///section Fragment
#define DEBUG_NORMALS__

layout(location = 0) out vec4 FragColor;
layout(binding = 0) uniform sampler2D u_gAlbedoSmoothness;
layout(binding = 1) uniform sampler2D u_gNormal;
layout(binding = 2) uniform sampler2D u_gDepth;
layout(binding = 3) uniform samplerCube u_Skybox;

in vec2 v_uv;

struct Light{
    vec3 direction;
    vec3 color;
    float intensity;
};

uniform Light DIRECTIONAL_LIGHT;
uniform vec3 VIEW_POS;
uniform mat4 MATRIX_INVERSE_PROJECTION;
uniform mat4 MATRIX_INVERSE_VIEW;
uniform float _AMBIENT_LIGHT_INTENSITY;
uniform vec3 _AMBIENT_LIGHT_COLOR;

vec3 ReconstructWorldPos(vec2 uv, float depth) {
    vec4 ndc = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 viewPos = MATRIX_INVERSE_PROJECTION * ndc;
    viewPos /= viewPos.w;
    vec4 worldPos = MATRIX_INVERSE_VIEW * viewPos;
    return worldPos.xyz;
}

const float SSS_DISTORTION = 0.125;
const float SSS_POWER = 2.0;
const float SSS_DIRECT_SCALE = 0.9;
const float SSS_BACK_DIFFUSE_SCALE = 0.8;
const vec3 SSS_TINT = vec3(1.15, 1.2, 0.55);
const float DIFFUSE_WRAP_STR = 0.3;

void main(){
    float depth = texture(u_gDepth, v_uv).r;
    if (depth >= 0.9999) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    vec4 albedoRead = texture(u_gAlbedoSmoothness, v_uv);
    vec4 normalRead = texture(u_gNormal, v_uv);
    vec3 N = normalRead.xyz;
    vec3 color = albedoRead.rgb;
    float smoothness = albedoRead.w;
    float translucency = normalRead.w;
    float reflectivity = 0.0;
    vec3 fragWorldPos = ReconstructWorldPos(v_uv, depth);
    vec3 V = normalize(VIEW_POS - fragWorldPos);
    vec3 invL = normalize(-DIRECTIONAL_LIGHT.direction);
    vec3 L = -invL;
    // Diffuse
    float wrap = DIFFUSE_WRAP_STR * translucency;
    vec3 lightColor = DIRECTIONAL_LIGHT.color * DIRECTIONAL_LIGHT.intensity;
    vec3 diffuseLight = max(dot(N, invL) + wrap, 0.0) * color * lightColor;
    // Specular (Gloss)
    vec3 halfway = normalize(V + invL);
    float specPower = pow(max(dot(N, halfway), 0.0), exp2(25.0 * smoothness + 1.0));
    vec3 specularColor = specPower * color * lightColor;
    // Translusency (Backside lighting)
    vec3 backLightDir = -normalize(invL + N * SSS_DISTORTION);
    float forwardScatter = pow(max(dot(V, backLightDir), 0.0), SSS_POWER) * SSS_DIRECT_SCALE;
    float backDiffuse = max(dot(N, L), 0.0) * SSS_BACK_DIFFUSE_SCALE;
    vec3 trans = (forwardScatter + backDiffuse) * lightColor * color * translucency;
//    trans = vec3(0.0, 0.0, 0.0);

    // Skybox reflections
    float lodLevel = (1.0 - smoothness) * 8.0;
    vec3 reflectionDir = reflect(-V, N);
    vec3 reflectionColor = textureLod(u_Skybox, reflectionDir, lodLevel).xyz;
    vec3 environmentSpecular = reflectionColor * color * reflectivity;

    vec3 outcolor = diffuseLight + specularColor + environmentSpecular + trans;

    #ifdef DEBUG_NORMALS
    FragColor = vec4(N,  1.0);
    #else
    FragColor = vec4(outcolor,  1.0);
    #endif
}
///endsection












