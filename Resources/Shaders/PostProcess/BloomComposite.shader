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
out vec4 FragColor;
in vec2 v_uv;

layout (binding = 0) uniform sampler2D u_MainTex;
layout (binding = 1) uniform sampler2D u_BlendWith;
uniform float u_Exposure = 1.0;
uniform float u_BloomStrength = 0.04;

void main() {
    vec3 baseColor  = texture(u_MainTex, v_uv).rgb;
    vec3 bloomColor = texture(u_BlendWith, v_uv).rgb;

    vec3 hdrColor = baseColor + bloomColor * u_BloomStrength;
    vec3 mapped   = vec3(1.0) - exp(-hdrColor * u_Exposure);
    FragColor = vec4(mapped, 1.0);


}
///endsection
