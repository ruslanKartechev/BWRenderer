#pragma once

#include "MyTypes.h"
#include "TerrainHeightData.h"
#include "Terrain.h"
#include "BiomData.h"
#include "Texture.h"
#include "Vector4.h"
#include "NoiseTypes.h"


struct HeightSlopePair {
    f64 height;
    f64 slope;
};


struct SplinePoint {
    f32 input;
    f32 output;
};

struct TerrainSample {
    f32 height01;    // Final shaped height in [0, 1]
    f32 erosion01;   // [0, 1] [mountains, plains]
    f32 riverMask;   //  [0, 1] [land, river channel]
    f32 continent;   // Raw continentalness in [-1, 1]
};



class NoiseGenerator{
public:

    static bool GenerateTerrainHeightMap(TerrainHeightData& data, TerrainConfig& config);

    static void GenerateHeightForCoordinatesInRange(TerrainHeightData& hData,
    TerrainConfig& config,
    int xMin, int xMax, int yMin, int yMax);

    static void GenerateBiomsInRange(BiomData& data,
        TerrainHeightData& hMap,
        const TerrainConfig& config,
        int xMin, int xMax, int yMin, int yMax);




    inline static void EvaluateMinecraftTerrain(TerrainSample& sample, i32 seed, f64 x, f64 y, const TerrainConfig& config);

    inline static f32 ComputeLocalSlope(const TerrainHeightData& hMap, i32 x, i32 y, f32 heightScale);

    static u8 ClassifyBiomeFromTerrain( const TerrainHeightData& data, i32 dataIdx, f32 effectiveTemp, f32 moisture, const TerrainConfig& config);


    static void GenerateWindMap(Texture& texture, const std::vector<WindWave>& waves);
    static void GenerateTilingWindMap(vector2Int textureSize, Texture& texture, const std::vector<TilingWave>& waves);
    static f32 TiledWindValue(i32 x, i32 y, i32 width, i32 height, const std::vector<TilingWave>& waves);
    static f32 SineWindValue(const std::vector<WindWave>& waves, f32 x, f32 y);


    static f64 ValueNoise_2D(i32 primeIdx, f32 persistence, f64 x, f64 y, i32 octaves);
    static f64 RidgedNoise_2D(i32 primeIdx, f32 persistence, f64 x, f64 y, i32 octaves);
    static f64 LayerNoise2D(i32 primeIdx, f64 x, f64 y, std::vector<NoiseLayer>& layers);

    static HeightSlopePair GradientNoise2D(i32 primeIdx, f32 persistence, f64 x, f64 y, i32 octaves, f32 erosion);
    static NoiseGrad NoiseWithDerivatives(i32 primeIndexOffset, f64 x, f64 y);

};

