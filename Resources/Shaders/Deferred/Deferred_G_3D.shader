#version 460 core

///section Vertex
layout (location = 0) in vec3 position;
layout (location = 1) in vec2 uv;
layout (location = 2) in vec3 normal;
layout (location = 3) in vec3 tangent;

out vec4 out_vertColor;
out vec2 v_uv;
out vec3 v_normal;
out vec3 v_tangent;
out vec3 FragPos;

uniform mat4 MATRIX_MODEL;
uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;
uniform vec4 _ColorTint;

void main() {
    vec4 worldPos = MATRIX_MODEL * vec4(position, 1.0);
    FragPos = worldPos.xyz;
    gl_Position = (MATRIX_PROJECTION * MATRIX_VIEW) * worldPos;

    mat3 normalMatrix = mat3(transpose(inverse(MATRIX_MODEL)));
    v_normal  = (dot(normal, normal) > 0.0001)   ? normalize(normalMatrix * normal)        : vec3(0.0);
    v_tangent = (dot(tangent, tangent) > 0.0001) ? normalize(mat3(MATRIX_MODEL) * tangent) : vec3(0.0);

    v_uv = uv;
    out_vertColor = vec4(_ColorTint.xyz, 1.0);
}
///endsection


///section Fragment
layout(location = 0) out vec4 gAlbedoSmoothness;
layout(location = 1) out vec4 gNormal;
layout(location = 2) out vec4 gORM; // R = AO, G = Roughness, B = Metallic, A = SSR Power

layout(binding = 0) uniform sampler2D _BASE_MAP;
layout(binding = 1) uniform sampler2D _NORMAL_MAP;
layout(binding = 2) uniform sampler2D _ORM_MAP;

in vec4 out_vertColor;
in vec2 v_uv;
in vec3 v_normal;
in vec3 v_tangent;
in vec3 FragPos;

uniform float _AO_STRENGTH = 1.0;
uniform float _ROUGHNESS   = 1.0;
uniform float _METALLIC    = 0.0;
uniform float _SSR_POWER   = 0.0;
uniform vec4 _BASE_MAP_ST  = vec4(1.0, 1.0, 0.0, 0.0);

vec3 PerturbNormalCotangent(vec3 N, vec3 worldPos, vec2 uv, vec3 mapN) {
    vec3 dp1  = dFdx(worldPos);
    vec3 dp2  = dFdy(worldPos);
    vec2 duv1 = dFdx(uv);
    vec2 duv2 = dFdy(uv);

    vec3 dp2perp = cross(dp2, N);
    vec3 dp1perp = cross(N, dp1);
    vec3 T = dp2perp * duv1.x + dp1perp * duv2.x;
    vec3 B = dp2perp * duv1.y + dp1perp * duv2.y;

    float maxLen2 = max(dot(T, T), dot(B, B));
    if (maxLen2 < 1e-8) {
        return N;
    }
    float invMax = inversesqrt(maxLen2);
    return normalize(mat3(T * invMax, B * invMax, N) * mapN);
}

void main() {
    vec2 uv = (v_uv * _BASE_MAP_ST.xy) + _BASE_MAP_ST.zw;
    vec4 texColor = texture(_BASE_MAP, uv) * out_vertColor;


    vec3 ormSample = texture(_ORM_MAP, uv).rgb;
    float ao         = mix(1.0, ormSample.r, clamp(_AO_STRENGTH, 0.0, 1.0));
    float roughness  = clamp(_ROUGHNESS, 0.0, 1.0);
    float metallic   = clamp(ormSample.b * _METALLIC, 0.0, 1.0);

    // 2. Normal with fallback for missing vertex normals or tangents
    vec3 N;
    if (dot(v_normal, v_normal) > 0.0001) {
        N = normalize(v_normal);
    } else {
        vec3 faceN = cross(dFdx(FragPos), dFdy(FragPos));
        N = (dot(faceN, faceN) > 1e-8) ? normalize(faceN) : vec3(0.0, 1.0, 0.0);
    }

    vec3 mapN = texture(_NORMAL_MAP, uv).xyz * 2.0 - 1.0;

    vec3 T = v_tangent - dot(v_tangent, N) * N;
    vec3 worldNormal;
    if (dot(T, T) > 0.0001) {
        T = normalize(T);
        vec3 B = cross(N, T);
        worldNormal = normalize(mat3(T, B, N) * mapN);
    } else {
        worldNormal = PerturbNormalCotangent(N, FragPos, uv, mapN);
    }

    gAlbedoSmoothness = vec4(texColor.rgb, 0.0);
    gNormal           = vec4(worldNormal, 0.0);
    gORM              = vec4(ao, roughness, metallic, _SSR_POWER);
}
///endsection