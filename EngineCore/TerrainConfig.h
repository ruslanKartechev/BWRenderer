#pragma once
#define GAME_TERRAIN_CONFIG_H
#include "MyTypes.h"
#include "TerrainHeightData.h"
#include <vector>

struct TerrainConfig {

    static constexpr i32 NoiseSizeX = 1024;

    std::vector<NoiseLayer> terrainHeightNoiseLayers = {};
    std::vector<NoiseLayer> temperatureNoiseLayers = {};
    std::vector<NoiseLayer> moistureNoiseLayers = {};

    i32 LODS = 3;
    f32 R = 7.0f; // Innermost radius in world units
    f32 M = 3.0f; // Chunk block size in units
    f32 Gap = 2.0f; // Fix-up block width in units

    f32 heightScale = 100.0f;
    i32 seed = 1;

    f32 peakLevel = 60; // snow level
    f32 elevatedLevel = 30;
    f32 waterLevel = 3;

    i32 octaves = 8;
    f32 persistence = 0.5f;
    f32 erosionFactor = 1.25f;
    f32 rockSteepness = 0.15f;

    f32 temperatureCold = 0.22f;
    f32 temperatureNormal = 0.65f;
    f32 temperatureHot = 1.0f;

    f32 moistureDry = 0.22f;
    f32 moistureNormal = 0.65f;
    f32 moistureWet = 1.0f;

    // Procedural Temperature Map
    i32 temperatureMapOctaves = 4;
    f32 temperatureMapPersistence = 0.45f;
    i32 temperatureMapSeed = 3;
    vec2 temperatureOffset = {7500, 7500};
    // Procedural Moisture Map
    i32 moistureMapOctaves = 4;
    f32 moistureMapPersistence = 0.45f;
    i32 moistureMapSeed = 5;
    vec2 moistureOffset = {-4500, 4500};


    i32 TEMP_SEED_OFFSET = 3;
    i32 MOISTURE_SEED_OFFSET = 7;
    f32 TEMP_MIN_CELSIUS = -15.0f;
    f32 TEMP_MAX_CELSIUS = 35.0f;
    f32 ALTITUDE_COOLING_C = 20.0f;

    f32 SMOOTH_NOISE_GAIN = 1.75f;
    f32 WATER_LEVEL_NORM = 0.2f;
    f32 RIVER_BED_HEIGHT = 0.14f;
    f32 RIVER_HALF_WIDTH = 0.025f;
    f32 RIVER_BANK_WIDTH = 0.075f;
    f32 RIVER_WARP_FREQ = 0.0045f;
    f32 RIVER_WARP_STRENGTH = 65.0f;
    f32 MAX_MOUNTAIN_BOOST = 0.42f;
    f32 PLAINS_DETAIL_AMP = 0.035f;

    f32 RIVER_BIOME_THRESHOLD = 0.35f;
    f32 SHORE_HEIGHT_MARGIN_NORM = 0.025f;
    f32 EROSION_MOUNTAIN_MAX = 0.42f;
    f32 EROSION_PLAINS_MIN = 0.58f;

    bool fixTerrain; // Debugging purposes
    bool fixTexture; // Debugging purposes
    bool dirty;



};