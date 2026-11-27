#version 460 core

layout (local_size_x = 32 , local_size_y = 32, local_size_z = 1) in;

struct GrassInstance{
    // (x,y,z), Width-Scale
    vec4 posAndScale;
    // IndividualYAngle, GrassOrFlowerType, HeightVariation, ColorVariation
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

layout(binding = 0) uniform sampler2D _HEIGHT_MAP;
uniform vec4 _TerrainSize;

uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;

uniform sampler2D _HeightMap;
uniform sampler _BiomMap;
uniform vec3 _TerrainOrigin;
uniform vec3 _CameraPosition;
uniform vec4 _GlobalTime; // x - time, y - deltaTime


const float PI = 3.14159265359;
const float TWO_PI = 6.28318530718;
const float HALF_PI = 1.57079632679;

const int TYPE_GRASS = 1;
const int TYPE_FLOWER_1 = 2;
const int TYPE_FLOWER_2 = 3;
const int TYPE_FLOWER_3 = 4;

const int GRASS_BUFFER_MAX_LEN = 1000000; // 1,000,000
const int BLADES_GRID_SIZE = 4;
const float CLIP_RADIUS_ADDED = 2.0;
const float TERRAIN_HEIGHT_POWER = 3.0;

// Distance Fading
// Start of the fading section for individual grass blades
const float NEAR_FADE = 25;
// End of the fading section for individual grass blades
const float FAR_FADE = 50;
const float NEAR_FADE2 = NEAR_FADE * NEAR_FADE;
const float FAR_FADE2 = FAR_FADE * FAR_FADE;
const float FADE_RANGE2 = FAR_FADE2 - NEAR_FADE2;

const float DISTANCE_SURVIVE_RATE = 0.25;
const float DISTANCE_SURVIVE_RATE_INV = 1.0 - DISTANCE_SURVIVE_RATE;

// Clustering
const float PULL_STRENGTH = 0.105;
const float VORONOI_FREQ = 0.25;
const float GRASS_GRID_JITTER = 0.3;
const float COLOR_VAR_FREQ = 0.104512;



bool CheckFrustumPointBased(vec3 worldPos, float radius){
    vec4 clipPos = MATRIX_PROJECTION * MATRIX_VIEW * vec4(worldPos, 1.0);
    float w = clipPos.w + radius;
    return (clipPos.x > -w && clipPos.x < w)
            && (clipPos.y > -w && clipPos.y < w)
            && (clipPos.z > -w && clipPos.z < w);
}


float RandomHash2D(vec2 p){
    return fract(sin(dot(p, vec2(12.1025125, 901.1025912))) * 24125.612019  );
}

vec2 hash2(vec2 p) {
    p = vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)));
    return fract(sin(p) * 43758.5453123);
}



vec2 VoronoiVectorToCenter(vec2 worldXZ, float freq) {
    vec2 sp = worldXZ * freq;
    vec2 n = floor(sp);
    vec2 f = fract(sp);
    float minSq = 8.0;
    vec2 best = vec2(0.0);
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            vec2 g = vec2(float(i), float(j));
            vec2 diff = g + hash2(n + g) - f;
            float dSq = dot(diff, diff);
            if (dSq < minSq) {
                minSq = dSq;
                best = diff;
            }
        }
    }
    return best / freq;
}


float GetWorldPosHeight(vec2 worldPos){
    vec2 uv = (worldPos.xy + _TerrainSize.xy * 0.5 + 0.5) / _TerrainSize.xy;
    return texture(_HEIGHT_MAP, uv).r;
}

float CalculateHeight(float hRaw, float offset){
    float h = pow(hRaw * _TerrainSize.z, TERRAIN_HEIGHT_POWER) - offset;
    return h;
}

float GetDownOffset(){
    return pow(0.5 * _TerrainSize.z, TERRAIN_HEIGHT_POWER);
}

float SampleHeight(vec2 worldPos){
    float raw = GetWorldPosHeight(worldPos);
    return CalculateHeight(raw, GetDownOffset());
}



float GetGrassColorVariation(vec2 worldPos){
    return (sin( (1.2 * worldPos.x - worldPos.y) * COLOR_VAR_FREQ) + 1.0) / 2.0;
//    return (sin( length(worldPos.x + worldPos.y) * COLOR_VAR_FREQ) + 1.0) / 2.0;
}


void main(){
    vec2 gridPos = vec2(gl_GlobalInvocationID.xy);
    vec2 uv = gridPos / _TerrainSize.xz;
    vec3 worldPos3D = vec3(1.0);
    float angle = 0.0;
    vec2 originOffset = -vec2(_TerrainSize.xz * .1f) - vec2(0, 40);
    gridPos += originOffset;

    // Per-SquareTile Distance Culling (not very good looking)
//    vec2 gridToCam = (gridPos - _CameraPosition.xz);
//    float distToCam2 =  gridToCam.x * gridToCam.x + gridToCam.y * gridToCam.y;
//    if( distToCam2 > NEAR_FADE2)
//    {
//        float survivalRoll = RandomHash2D(gridPos);
//        float fadeLerp = clamp((distToCam2 - NEAR_FADE2) / FADE_RANGE2, 0.0, 1.0);
//        if(survivalRoll < fadeLerp * DISTANCE_SURVIVE_RATE_INV)
//        {
//            return;
//        }
//    }

    float scale = 1.0;
    vec2 jitter = vec2(0.0, 0.0);
    vec2 xzPos = gridPos;
    float colorVariation = 0.0;
    float heightVariation = 0.0;
    float fadeLerp = 0.0;

    // Grass Blades
    for(int z = 0; z < BLADES_GRID_SIZE; z++) {
        for(int x = 0; x < BLADES_GRID_SIZE; x++){
            vec2 subPos = xzPos + vec2(x * 1 / float(BLADES_GRID_SIZE), z * 1 / float(BLADES_GRID_SIZE));

            // Per-Blade Distance Culling (more expensive)
            vec2 b2camera = (subPos - _CameraPosition.xz);
            float distToCam2 =  b2camera.x * b2camera.x + b2camera.y * b2camera.y;
            if( distToCam2 > NEAR_FADE2)
            {
                fadeLerp = clamp((distToCam2 - NEAR_FADE2) / FADE_RANGE2, 0.0, 1.0);
                float surviveRoll = RandomHash2D(b2camera);
                if(surviveRoll < fadeLerp * DISTANCE_SURVIVE_RATE_INV)
                {
                    continue;
                }
            }


            jitter = vec2(RandomHash2D(subPos), RandomHash2D(subPos)) * GRASS_GRID_JITTER;
            subPos = subPos + jitter;
            vec2 toCenter = VoronoiVectorToCenter(subPos, VORONOI_FREQ);
            float cellDist = length(toCenter) * VORONOI_FREQ;
            float pull = smoothstep(0.05, 0.65, cellDist) * PULL_STRENGTH;
            subPos = subPos + toCenter * pull;

            worldPos3D = vec3(subPos.x, SampleHeight(subPos), subPos.y);
            if(CheckFrustumPointBased(worldPos3D, CLIP_RADIUS_ADDED))
            {
                uint grassIdx = atomicAdd(drawCommands[TYPE_GRASS - 1].instanceCount, 1);
                if(grassIdx < GRASS_BUFFER_MAX_LEN)
                {
                    float baseWidth = mix(1.0, 3.0, fadeLerp);
                    angle = RandomHash2D(vec2(subPos)) * 6.28;
//                    angle = PI * +0.5;
                    float hr = RandomHash2D(subPos + vec2(-25.25, 15.3));
                    heightVariation = mix(-0.2, 0.1, hr);
                    // Position Hash based variation
                    // colorVariation = HasRandom(subPos + vec2(0.1, 0.1));
                    // Sine-Wave based variation
                    colorVariation = GetGrassColorVariation(subPos);

                    instances[grassIdx].posAndScale = vec4(worldPos3D, baseWidth); // position-scale
                    instances[grassIdx].data = vec4(angle, float(TYPE_GRASS), heightVariation, colorVariation); // extra data
                }
                else
                {
                    break;
                }
            }
        }
    }

//    for(int i = 0; i < BLADES_PER_M2; i++){
//
//        jitter = vec2(HasRandom(gridPos + vec2(i, i)), HasRandom(gridPos + vec2(10 + i, -12-i) )) - 0.5;
//        xzPos = gridPos + jitter;
//        worldPos3D = vec3(xzPos.x, SampleHeight(xzPos), xzPos.y);
//
//        if(CheckFrustumPointBased(worldPos3D, CLIP_RADIUS_ADDED))
//        {
//            uint grassIdx = atomicAdd(drawCommands[TYPE_GRASS-1].instanceCount, 1);
//            if(grassIdx < GRASS_BUFFER_MAX_LEN)
//            {
//                angle = HasRandom(vec2(xzPos.x, xzPos.y));
//                scale = clamp((HasRandom(gridPos * 2.5) * 1.2), 0.85, 1.0);
//                instances[grassIdx].posAndScale = vec4(worldPos3D, scale); // position-scale
//                instances[grassIdx].data = vec4(angle, float(TYPE_GRASS), 0.0, 0.0); // extra data
//            }
//            else
//            {
//                break;
//            }
//        }
//    }

//    jitter = vec2(hash(gridPos), hash(gridPos + vec2(51, -987) )) - 0.5;
//    // Flower 1
//    xzPos += vec2(0.5, 0.5);
//    worldPos3D = vec3(xzPos.x, SampleHeight(xzPos), xzPos.y);
//    if(CheckFrustumPointBased(worldPos3D, CLIP_RADIUS_ADDED))
//    {
//        uint flowerIdx = atomicAdd(drawCommands[TYPE_FLOWER_1 - 1].instanceCount, 1) + GRASS_BUFFER_MAX_LEN * 1;
//        if(flowerIdx < 2 * GRASS_BUFFER_MAX_LEN){
//            angle = hash(vec2(xzPos.x, xzPos.y)) * 90;
//            instances[flowerIdx].posAndScale = vec4(worldPos3D, scale); // position-scale
//            instances[flowerIdx].data = vec4(angle, float(TYPE_FLOWER_3), 0.0, 0.0); // extra data
//        }
//    }
//    // Flower 2
//    xzPos += vec2(0.25, -0.351);
//    worldPos3D = vec3(xzPos.x, SampleHeight(xzPos), xzPos.y);
//    if(CheckFrustumPointBased(worldPos3D, CLIP_RADIUS_ADDED))
//    {
//        uint flowerIdx = atomicAdd(drawCommands[TYPE_FLOWER_2 - 1].instanceCount, 1) + GRASS_BUFFER_MAX_LEN * 2;
//        if(flowerIdx < 3 * GRASS_BUFFER_MAX_LEN) {
//            angle = hash(vec2(xzPos.x, xzPos.y)) * 180;
//            instances[flowerIdx].posAndScale = vec4(worldPos3D, scale); // position-scale
//            instances[flowerIdx].data = vec4(angle, float(TYPE_FLOWER_2), 0.0, 0.0); // extra data
//        }
//    }
//    // Flower 3
//    xzPos += vec2(-0.89, -0.125);
//    worldPos3D = vec3(xzPos.x, SampleHeight(xzPos), xzPos.y);
//    if(CheckFrustumPointBased(worldPos3D, CLIP_RADIUS_ADDED))
//    {
//        uint flowerIdx = atomicAdd(drawCommands[TYPE_FLOWER_3 - 1].instanceCount, 1) + GRASS_BUFFER_MAX_LEN * 3;
//        if(flowerIdx < 4 * GRASS_BUFFER_MAX_LEN) {
//            angle = hash(vec2(xzPos.x, xzPos.y)) * 270;
//            instances[flowerIdx].posAndScale = vec4(worldPos3D, scale); // position-scale
//            instances[flowerIdx].data = vec4(angle, float(TYPE_FLOWER_1), 0.0, 0.0); // extra data
//        }
//    }
//

}















