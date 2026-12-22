#version 460 core

///section Vertex
layout (location = 0) in vec3 position;
layout (location = 1) in vec2 uv;

out vec4 out_vertColor;
out vec2 v_uv;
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

    v_uv = uv;
    out_vertColor = vec4(_ColorTint.xyz, 1.0);
}
///endsection


///section Fragment
layout(location = 0) out vec4 gAlbedoSmoothness;
layout(location = 1) out vec4 gNormal;
layout(location = 2) out vec4 gORM; // R = AO, G = Roughness, B = Metallic, A = SSR Power

layout(binding = 0) uniform sampler2D _BASE_MAP;
uniform float _EMISSION_POWER = 1.0;

in vec4 out_vertColor;
in vec2 v_uv;
in vec3 FragPos;

uniform float _AO_STRENGTH = 1.0;
uniform float _ROUGHNESS   = 1.0;
uniform float _METALLIC    = 0.0;
uniform float _SSR_POWER   = 0.0;
uniform vec4 _BASE_MAP_ST  = vec4(1.0, 1.0, 0.0, 0.0);


void main() {
    vec2 uv = (v_uv * _BASE_MAP_ST.xy) + _BASE_MAP_ST.zw;
    vec4 texColor = texture(_BASE_MAP, uv) * out_vertColor;

    gAlbedoSmoothness = vec4(texColor.rgb, 0.0) * (1.0 + _EMISSION_POWER);
    gNormal           = vec4(0.0, 1.0, 0.0, 0.0);
    gORM              = vec4(1.0, 0.0, 0.0, _SSR_POWER);
}
///endsection