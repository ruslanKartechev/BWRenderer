#version 460 core


#define IGNORE_BIOM
#define IGNORE_HEIGHT_MAP
#define _DEBUG_GRASS_ANGLE_0


#define GRASS_BUFFER_MAX_LEN 1000000 // 1,000,000
#define DEFAULT_COLOR_VAR 0.29
#define IND_COLOR_VAR 0.011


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

layout(binding = 0) uniform sampler2D _HeightMap;
layout(binding = 1) uniform sampler2D _BiomeMap;

uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;

uniform vec4 _TerrainSize;
uniform vec3 _TerrainOrigin;
uniform vec3 _CameraPosition;
uniform vec4 _GlobalTime; // x - time, y - deltaTime

uniform float GRASS_DENSITY = 5;
uniform float CULLING_RADIUS = 3;
uniform float CULLING_RADIUS_FLOWER = 4;
// Clustering
uniform float CLUSTER_PULL_STR = 0.056;
uniform float CLUSTER_VORONOI_FREQ = 0.1;
uniform float GRID_JITTER = 0.3;
uniform float COLOR_VAR_FREQ = 0.104512;
// Flower Placement
uniform float FLOWER_CHANCE = 0.02;


const float PI = 3.14159265359;
const float TWO_PI = 6.28318530718;
const float HALF_PI = 1.57079632679;
const float QUATER_PI = PI / 4;
const float SIXTHS_PI = PI / 6;

const int TYPE_GRASS = 1;
const int TYPE_FLOWER_1 = 2;
const int TYPE_FLOWER_2 = 3;
const int TYPE_FLOWER_3 = 4;

const float HEIGHT_SCALE = 10.0;

// Distance Fading
// Start of the fading section for individual grass blades
const float NEAR_FADE = 45;
// End of the fading section for individual grass blades
const float FAR_FADE = 65;
const float FAR_CLIP = 200;
const float FAR_CLIP2 = FAR_CLIP*FAR_CLIP;

const float NEAR_FADE2 = NEAR_FADE * NEAR_FADE;
const float FAR_FADE2 = FAR_FADE * FAR_FADE;
const float FADE_RANGE2 = FAR_FADE2 - NEAR_FADE2;

const float BACK_MARGIN = 6.0;
const float TILE_CULL_MARGIN = 2.5;

const float DISTANCE_SURVIVE_RATE = 0.2;
const float DISTANCE_SURVIVE_RATE_INV = 1.0 - DISTANCE_SURVIVE_RATE;

const vec2 PATCH_GRASS_HEIGHT_VAR = vec2(-.34, 0.25);
const vec2 BLADE_GRASS_HEIGHT_VAR = vec2(-.05, 0.08);




bool CheckFrustumPointBased(vec3 worldPos, float radius){
    vec4 clipPos = MATRIX_PROJECTION * MATRIX_VIEW * vec4(worldPos, 1.0);
    float w = clipPos.w + radius;
    return (clipPos.x > -w && clipPos.x < w)
            && (clipPos.y > -w && clipPos.y < w)
            && (clipPos.z > -w && clipPos.z < w);
}

float RandomHash2D(vec2 p){
    return fract(sin(dot(p, vec2(12.1025125, 901.1025912))) * 24125.612019);
}

vec2 hash2(vec2 p) {
    p = vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)));
    return fract(sin(p) * 43758.5453123);
}


// (x,y) Vector2 to center, (z,w) center point
vec4 VoronoiVectorToCenter(vec2 worldXZ, float freq) {
    vec2 sp = worldXZ * freq;
    vec2 n = floor(sp);
    vec2 f = fract(sp);
    float minDist2 = 8.0;
    vec2 vec2Center = vec2(0.0);
    vec2 center = vec2(0.0);
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            vec2 g = vec2(float(i), float(j));
            vec2 diff = g + hash2(n + g) - f;
            float dist2 = dot(diff, diff);
            if (dist2 < minDist2) {
                minDist2 = dist2;
                vec2Center = diff;
                center = n + g;
            }
        }
    }
    return vec4(vec2Center, center) / freq;
}


int SampleBiomType(vec2 worldPos){
    vec2 uv = (worldPos.xy + _TerrainSize.xy * 0.5 + 0.5) / _TerrainSize.xy;
    return int(texture(_BiomeMap, uv).r);
}


float GetWorldPosHeight(vec2 worldPos){
#ifdef IGNORE_HEIGHT_MAP
    return 0.0;
#endif
    vec2 uv = (worldPos.xy + _TerrainSize.xy * 0.5 + 0.5) / _TerrainSize.xy;
    return texture(_HeightMap, uv).r * _TerrainSize.z;
}


float SampleHeight(vec2 worldPos){
#ifdef IGNORE_HEIGHT_MAP
    return 0.0;
#endif
    return GetWorldPosHeight(worldPos);
}


vec2 GetVegetationType(float roll, float patchNoise){
    int flowerType = TYPE_GRASS;
    int offset = 0 * GRASS_BUFFER_MAX_LEN;
    if(roll < FLOWER_CHANCE)
    {
        if(patchNoise < 1.0/3)
        {
            flowerType = TYPE_FLOWER_1;
            offset = 1 * GRASS_BUFFER_MAX_LEN;
        }
        else if(patchNoise < 2.0/3)
        {
            flowerType = TYPE_FLOWER_2;
            offset = 2 * GRASS_BUFFER_MAX_LEN;
        }
        else if(patchNoise < 1.0)
        {
            flowerType = TYPE_FLOWER_3;
            offset = 3 * GRASS_BUFFER_MAX_LEN;
        }
    }
    return vec2(float(flowerType), float(offset));
}


// BIOM_None = 0
// BIOM_RiverSand = 1
// BIOM_Grass = 2
// BIOM_Forest = 3
// BIOM_Pine = 4
// BIOM_Rock = 5
// BIOM_Snow = 6
// BIOM_Desert = 7
// BIOM_Rainforest = 8
// BIOM_Tundra = 9
// BIOM_Savanna = 10

void main()
{
    vec2 halfGrid = vec2(gl_NumWorkGroups.xy * gl_WorkGroupSize.xy) * 0.5;
    float maxShift = max(min(halfGrid.x, halfGrid.y) - BACK_MARGIN, 0.0);
    float forwardShift = min(FAR_CLIP * 0.5, maxShift);

    vec3 camForward = -vec3(MATRIX_VIEW[0][2], MATRIX_VIEW[1][2], MATRIX_VIEW[2][2]);
    vec2 patchCenter = _CameraPosition.xz +   camForward.xz * forwardShift;
    vec2 gridOrigin = floor(patchCenter - halfGrid);
    vec2 gridPos = gridOrigin + vec2(gl_GlobalInvocationID.xy);

    // Per-tile distance & frustum early-out
    vec2 tileCenterXZ = gridPos + vec2(0.5);
    vec2 tileToCam = tileCenterXZ - _CameraPosition.xz;
    float maxTileDist = FAR_CLIP + TILE_CULL_MARGIN;
    if (dot(tileToCam, tileToCam) > maxTileDist * maxTileDist) {
        return;
    }

    vec3 tileWorldPos = vec3(tileCenterXZ.x, SampleHeight(tileCenterXZ), tileCenterXZ.y);
    if (!CheckFrustumPointBased(tileWorldPos, CULLING_RADIUS + TILE_CULL_MARGIN)) {
        return;
    }

    vec2 xzPos = gridPos;
    vec3 worldPos3D = vec3(1.0);
    float angle = 0.0;
    float scale = 1.0;
    vec2 jitter = vec2(0.0, 0.0);

    int biomCheck = SampleBiomType(xzPos);
    bool canDrawGrass = true;
    float colorVariation = DEFAULT_COLOR_VAR;

#ifndef IGNORE_BIOM
    canDrawGrass = bool(biomCheck == 2 || biomCheck == 3 || biomCheck == 4 || biomCheck == 8 || biomCheck == 10);
    if(biomCheck == 2){ colorVariation = 0.14; }
    else if(biomCheck == 4){ colorVariation = 0.05; }
    else if(biomCheck == 8){ colorVariation = 0.55; }
    else if(biomCheck == 9){ colorVariation = 0.3; }
    else if(biomCheck == 10){ colorVariation = 0.9;}
#endif
    if(!canDrawGrass){
        return;
    }

    int density = int(GRASS_DENSITY);
    float invDensity = 1.0 / float(density);

    // 4. Per-blade placement (100% deterministic in world space)
    for (int z = 0; z < density; z++) {
        for (int x = 0; x < density; x++) {
            vec2 baseSubPos = gridPos + vec2(float(x), float(z)) * invDensity;

            vec2 b2camera = baseSubPos - _CameraPosition.xz;
            float distToCam2 = dot(b2camera, b2camera);
            if (distToCam2 > FAR_CLIP2) {
                continue;
            }

            float fadeLerp = 0.0;
            if (distToCam2 > NEAR_FADE2) {
                fadeLerp = clamp((distToCam2 - NEAR_FADE2) / FADE_RANGE2, 0.0, 1.0);
                // Hash world-space baseSubPos (NOT b2camera) so distant blades never flicker on camera move
                float surviveRoll = RandomHash2D(baseSubPos);
                if (surviveRoll < fadeLerp * DISTANCE_SURVIVE_RATE_INV) {
                    continue;
                }
            }

            jitter = vec2(RandomHash2D(baseSubPos + vec2(0.5, -200.0)),
                          RandomHash2D(baseSubPos + vec2(-150.0, 910.0))
                          ) * GRID_JITTER;

            vec2 subPos = baseSubPos + jitter;
            vec4 voronoiVec = VoronoiVectorToCenter(subPos, CLUSTER_VORONOI_FREQ);
            float cellDist = length(voronoiVec.xy) * CLUSTER_VORONOI_FREQ;
            float pullStr = smoothstep(0.05, 0.65, cellDist) * CLUSTER_PULL_STR;
            subPos += voronoiVec.xy * pullStr;
            vec3 worldPos3D = vec3(subPos.x, SampleHeight(subPos), subPos.y);

            // Height variation per voronoi patch
            float patchCenterNoise = RandomHash2D(voronoiVec.zw);
            float patchHeightVar = mix(PATCH_GRASS_HEIGHT_VAR.x, PATCH_GRASS_HEIGHT_VAR.y, patchCenterNoise);
            float patchAngle = patchCenterNoise * TWO_PI;

            float subPosNoise = RandomHash2D(subPos);

            vec2 ss = GetVegetationType(subPosNoise, patchCenterNoise);
            int flowerType = int(ss.x);
            int offset = int(ss.y);

            float cullRad = flowerType == TYPE_GRASS ? CULLING_RADIUS : CULLING_RADIUS_FLOWER;
            if (!CheckFrustumPointBased(worldPos3D, cullRad)){
                continue;
            }

            int maxCount = offset + GRASS_BUFFER_MAX_LEN;
            if(drawCommands[flowerType - 1].instanceCount >= GRASS_BUFFER_MAX_LEN){
                return;
            }
            uint instIdx = atomicAdd(drawCommands[flowerType - 1].instanceCount, 1) + offset;
            if (instIdx >= maxCount){
                continue;
            }
            float baseWidth = mix(1.0, 3.0, fadeLerp);
            float angle = patchAngle + subPosNoise * QUATER_PI;
            #ifdef DEBUG_GRASS_ANGLE_0
                angle = 0;
            #endif

            // Height variation per blade, added to patch variation
            float heightVariation = patchHeightVar + mix(BLADE_GRASS_HEIGHT_VAR.x, BLADE_GRASS_HEIGHT_VAR.y, RandomHash2D(subPos));
            // Color variation per individual instance
            colorVariation += subPosNoise * IND_COLOR_VAR;
            colorVariation = clamp(colorVariation, 0.0, 1.0);

            instances[instIdx].posAndScale = vec4(worldPos3D, baseWidth);
            instances[instIdx].data = vec4(angle, float(flowerType), heightVariation, colorVariation);
        } // for loop
    } // for loop



}















