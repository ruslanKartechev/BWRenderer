#ifndef GAME_GAMEVEGETATIONCONFIG_H
#define GAME_GAMEVEGETATIONCONFIG_H
#include "MyTypes.h"

struct GameVegetationConfig {

    // Grass Placement uniforms
    i32 grassDensity = 5; // GRASS_DENSITY
    f32 clusteringPullStr = 0.105; // CLUSTER_PULL_STR
    f32 clusteringVoronoiFreq = 0.25; // CLUSTER_VORONOI_FREQ
    f32 placementGridJitter = 0.3; // GRID_JITTER
    f32 grassCullingRadius = 2.0; // CULLING_RADIUS


};

#endif
