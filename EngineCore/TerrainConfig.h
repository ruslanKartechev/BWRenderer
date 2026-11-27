#pragma once
#define Game_TerrainConfig
#include "MyTypes.h"

struct TerrainConfig {

    static constexpr f32 HeightPower = 3.0f;
    static constexpr i32 NoiseSizeX = 1024;
    static constexpr f32 TerrainHeightScale = 10.0f;

    i32 LODS = 3;
    f32 R = 7.0f; // Innermost radius in world units
    f32 M = 3.0f; // Chunk block size in units
    f32 Gap = 2.0f; // Fix-up block width in units

    f32 peakLevel = 60; // snow level
    f32 elevatedLevel = 30;
    f32 waterLevel = 3;

    i32 octaves = 8;
    f32 persistence = 0.5f;
    i32 seed = 1;
    f32 erosionFactor = 1.25f;
    f32 rockSteepness = 0.15f;
    f32 heightScale; // hardcoded in constants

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




};