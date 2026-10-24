#version 460 core

layout (local_size_x = 16 , local_size_y = 16, local_size_z = 1) in;

struct GrassInstance{
    vec4 posAndScale;
    vec4 data;
};

struct DrawCommand {
    uint count;
    uint instanceCount;
    uint firstVertex;
    uint baseVertex;
    uint baseInstance;
};

// Output instances
layout(std430, binding = 0) buffer InstanceBuffer {
    GrassInstance instances[];
};

// Indirect draw command buffer
layout (std430, binding = 1) buffer CommandsBuffer {
    DrawCommand drawCommands[];
};

uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;

uniform sampler2D _HeightMap;
uniform sampler _BiomMap;
uniform vec3 _TerrainOrigin;
uniform float _TerrainSize = 512;

const int TYPE_GRASS = 1;
const int TYPE_FLOWER = 2;
const int TYPE_FLOWER2 = 3;
const int TYPE_FLOWER3 = 4;
const int MAX_COUNT = 100000;
const float CLIP_RADIUS_ADDED = 2.0;

bool CheckFrustumPointBased(vec3 worldPos, float radius){
    vec4 clipPos = MATRIX_PROJECTION * MATRIX_VIEW * vec4(worldPos, 1.0);
    float w = clipPos.w + radius;
    return (clipPos.x > -w && clipPos.x < w)
            && (clipPos.y > -w && clipPos.y < w)
            && (clipPos.z > -w && clipPos.z < w);
}

float hash(vec2 p){
    return fract(sin(dot(p, vec2(12.1025125, 901.1025912))) * 24125.612019  );
}

void main(){
    vec2 gridPos = vec2(gl_GlobalInvocationID.xy) * 0.5;
//    if(gridPos.x >= _TerrainSize || gridPos.y >= _TerrainSize)
//        return;

    vec2 uv = gridPos / _TerrainSize;
    vec2 jitter = vec2(hash(gridPos), hash(gridPos + vec2(10, -12))) - 0.5;
//  jitter = vec2(1.0, 1.0);
    vec2 xzPos = gridPos + jitter + _TerrainOrigin.xz;
    float worldY = 0.01;
    float scale = clamp((hash(gridPos * 2.5) * 1.2), 0.88, 1.0);
    float angle = 0.0;
    vec3 pos = vec3(1.0);


    // GRASS
    pos = vec3(xzPos.x, worldY, xzPos.y);
    if(CheckFrustumPointBased(pos, CLIP_RADIUS_ADDED))
    {
        uint grassIdx = atomicAdd(drawCommands[TYPE_GRASS-1].instanceCount, 1);
        instances[grassIdx].posAndScale = vec4(pos, scale); // position-scale
        instances[grassIdx].data = vec4(angle, float(TYPE_GRASS), 0.0, 0.0); // extra data
    }
    // Flower 1
    pos = vec3(xzPos.x + 0.5, worldY, xzPos.y + 0.5);
    if(CheckFrustumPointBased(pos, CLIP_RADIUS_ADDED))
    {
        uint flowerIdx = atomicAdd(drawCommands[TYPE_FLOWER-1].instanceCount, 1) + MAX_COUNT;
        angle = hash(vec2(xzPos.x, xzPos.y)) * 180;
        instances[flowerIdx].posAndScale = vec4(pos, scale); // position-scale
        instances[flowerIdx].data = vec4(angle, float(TYPE_FLOWER), 0.0, 0.0); // extra data
    }

    // sample terrain height

    // sample terrain type

    // cull


}















