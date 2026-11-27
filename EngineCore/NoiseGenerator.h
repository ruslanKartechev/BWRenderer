#pragma once
#define DEBUG_SLOPE_TEXTURE

#include "MyTypes.h"
#include "SplatMapData.h"
#include "TerrainHeightData.h"
#include "Terrain.h"
#include "BiomData.h"
#include "Texture.h"

struct TilingWave {
    int nx;          // Number of times repeated on X axis
    int ny;          // Number of times repeated on Y axis
    float amplitude;
    float phase;
};

struct WindWave {
    float dirX, dirY;  // Direction
    float frequency;   // Lower frq. = longer waves
    float amplitude;   // Force amplitude
    float phase;       // random starting point (phi param)
};

struct NoiseGrad {
    f64 val;
    f64 dx;
    f64 dy;
};

struct HeightSlopePair {
    f64 height;
    f64 slope;
};



class NoiseGenerator{
public:

    static bool GenerateTerrainHeightMap(TerrainHeightData& data, TerrainConfig& config);

    static bool GenerateSplatMapForTerrain(Terrain& terrain, int xMin, int xMax, int yMin, int yMax);

    static NoiseGrad NoiseWithDerivatives(i32 primeIndexOffset, f64 x, f64 y);

    static void GenerateHeightForCoordinatesInRange(TerrainHeightData& hData,
        TerrainConfig& config,
        int xMin, int xMax, int yMin, int yMax);

    static void GenerateBiomsInRange(BiomData& data,
        TerrainHeightData& hMap,
        SplatMapData& splatmap,
        TerrainConfig& config,
        int xMin, int xMax, int yMin, int yMax);


    static void GenerateWindMap(Texture& texture, std::vector<WindWave>& waves);

    static void GenerateTilingWindMap(i32 worldSizeX, i32 worldSizeY, Texture& texture, std::vector<TilingWave>& waves);


    static f32 TiledWindValue(i32 x, i32 y, i32 width, i32 height, std::vector<TilingWave>& waves);
    static f32 SineWindValue(std::vector<WindWave>& waves, f32 x, f32 y);

    static f64 ValueNoise_2D(i32 primeIdx, f32 persistence, f64 x, f64 y, i32 octaves);
    static f64 RidgedNoise_2D(i32 primeIdx, f32 persistence, f64 x, f64 y, i32 octaves);
    static f64 LayerNoise2D(i32 primeIdx, f32 persistence, f64 x, f64 y, std::vector<TerrainNoiseLayer>& layers);

    static HeightSlopePair GradientNoise2D(i32 primeIdx, f32 persistence, f64 x, f64 y, i32 octaves, f32 erosion);

};

