#pragma once
#include "MyTypes.h"
#include <vector>


struct TerrainNoiseLayer{
    f32 weight;
    f32 frequency;
    f32 amplitude;

    TerrainNoiseLayer(f32 weight, f32 frequency, f32 amplitude) {
        this->weight = weight;
        this->frequency = frequency;
        this-> amplitude = amplitude;
    }
};



struct TerrainHeightData {
    static const i32 TYPE_PERLIN_SIMPLE = 0;
    static const i32 TYPE_PERLIN_RIDGED = 1;
    static const i32 TYPE_PERLIN_LAYERED = 2;
    static const i32 TYPE_DOMAIN_WARP = 3;
    static const i32 TYPE_DERIVATIVES = 4;

    i32 sizeX;
    i32 sizeY;
    bool isGenerated;
    bool updated;
    // array of actual noise values
    std::vector<TerrainNoiseLayer> layers = {};
    std::vector<f32> data = {};
    std::vector<f32> slopes = {};

    // Used for 'sweeping' as camera moves
    i32 sourceCenterX = 0;
    i32 sourceCenterY = 0;

    i32 windowMaxY = 0;
    i32 windowMinY = 0;
    i32 windowMaxX = 0;
    i32 windowMinX = 0;

    i32 noiseType = 0;

    bool FreeData() {
        if (!data.empty()) {
            data.clear();
            slopes.clear();
            return true;
        }
        return false;
    }

};
