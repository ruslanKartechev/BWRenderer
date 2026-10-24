#version 460 core

#section Vertex
layout (location = 0) in vec3 position;
layout (location = 1) in vec2 uv;
layout (location = 2) in vec3 normal;

out vec2 v_uv;
out vec3 v_normal;
out vec3 FragPos;

struct GrassInstance {
    vec4 posAndScale;
    vec4 data;
};

layout(std430, binding = 0) buffer InstanceBuffer {
    GrassInstance instances[];
};

uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;

uniform vec3 _CAMERA_POSITION;
uniform float _GLOBAL_TIME;

vec3 RotateY(vec3 position, float angle){
    float c = cos(angle); // Angle (around Y)
    float s = sin(angle); // Angle (around Y)
    vec3 rotatedPos = position;
    rotatedPos.x = (position.x * c) - (position.z * s);
    rotatedPos.z = (position.x * s) + (position.z * c);
    return rotatedPos;
}

void main() {
    v_uv = uv;
    vec4 posData = instances[gl_InstanceID].posAndScale;
    vec4 otherData = instances[gl_InstanceID].data;
    vec3 origin = posData.xyz;
    vec3 scale = vec3(posData.w, posData.w, posData.w);
    vec3 localPos = position * scale;
    localPos = RotateY(localPos, otherData.x);

    vec3 up = vec3(0.0, 1.0, 0.0);
    vec3 worldPos = origin + localPos;
    float windWeight = uv.y * uv.y;
    float windPhase = (worldPos.x * 0.5) + (_GLOBAL_TIME * 2.0);
    float swayX = sin(windPhase) * 0.2;
    float swayZ = cos(windPhase * 0.8) * 0.2;
//    worldPos.x += swayX * windWeight;
//    worldPos.z += swayZ * windWeight;
    FragPos = worldPos;
    v_normal = RotateY(normal, otherData.x);

    gl_Position = (MATRIX_PROJECTION * MATRIX_VIEW) * vec4(worldPos, 1.0);
}
#endsection


#section Fragment
layout(location = 0) out vec4 gAlbedoSmoothness;
layout(location = 1) out vec4 gNormal;

in vec2 v_uv;
in vec3 v_normal;
//in vec3 FragPos;

uniform vec4 _COLOR_TINT;
uniform float _SMOOTHNESS;

void main(){
//    vec2 uv = (v_uv * _BASE_MAP_TO.xy) + _BASE_MAP_TO.zw;
//    vec4 texColor = texture(_BASE_MAP, uv);
    vec3 texColor = vec3(1.0,1.0,1.0);
    vec3 color = _COLOR_TINT.rgb;
    if(v_uv.x > 1){
        color = vec3(1.0,1.0,1.0) * fract(v_uv.y);
    }
    else{
        color *= v_uv.y;
    }
    gAlbedoSmoothness = vec4(texColor * color, _SMOOTHNESS);
    gNormal = vec4(v_normal, 1.0);
}
#endsection