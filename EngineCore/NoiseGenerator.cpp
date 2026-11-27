#include "NoiseGenerator.h"
#include "Engine.h"
#include <iostream>
#include <cmath>
#include "Utils.h"

#define DEBUG_SLOPE_TEXTURE
#define MAX_PRIME_IDX 10


static constexpr f64 PI = 3.1415927;
static constexpr f32 TWO_PI = 6.28318530718f;

static int primes[MAX_PRIME_IDX][3] = {
    { 995615039, 600173719, 701464987 },
    { 831731269, 162318869, 136250887 },
    { 174329291, 946737083, 245679977 },
    { 362489573, 795918041, 350777237 },
    { 457025711, 880830799, 909678923 },
    { 787070341, 177340217, 593320781 },
    { 405493717, 291031019, 391950901 },
    { 458904767, 676625681, 424452397 },
    { 531736441, 939683957, 810651871 },
    { 997169939, 842027887, 423882827 }
};


static f64 Noise(int i, int x, int y) {
    int n = x + y * 57;
    n = (n << 13) ^ n;
    int a = primes[i][0];
    int b = primes[i][1];
    int c = primes[i][2];
    int t = (n * (n * n * a + b) + c) & 0x7ffffff1;
    return 1.0 - (f64)(t)/1073741824.0;
}

static f64 SmoothedNoise(int i, int x, int y) {
    f64 corners = (Noise(i, x-1, y-1) + Noise(i, x+1, y-1) + Noise(i, x-1, y+1) + Noise(i, x+1, y+1)) / 16;
    f64 sides = (Noise(i, x-1, y) + Noise(i, x+1, y) + Noise(i, x, y-1) + Noise(i, x, y+1)) / 8;
    f64 center = Noise(i, x, y) / 4;
    return corners + sides + center;
}


// cosine interpolation
static f64 Interpolate(f64 a, f64 b, f64 x) {
    f64 f = (1 - cos(x * PI)) * 0.5;
    return  a * (1 - f) + b * f;
}


static f64 Interpolate2DNoise(i32 i, f64 x, f64 y) {
    i32 integer_X = (i32)std::floor(x);
    f64 fractional_X = x - integer_X;
    i32 integer_Y = (i32)std::floor(y);
    f64 fractional_Y = y - integer_Y;

    f64 v1 = SmoothedNoise(i, integer_X, integer_Y);
    f64 v2 = SmoothedNoise(i, integer_X + 1, integer_Y);
    f64 v3 = SmoothedNoise(i, integer_X, integer_Y + 1);
    f64 v4 = SmoothedNoise(i, integer_X + 1, integer_Y + 1);

    f64 i1 = Interpolate(v1, v2, fractional_X);
    f64 i2 = Interpolate(v3, v4, fractional_X);
    return Interpolate(i1, i2, fractional_Y);
}

f32 NoiseGenerator::TiledWindValue(i32 x, i32 y, i32 width, i32 height, std::vector<TilingWave>& waves) {
    f32 u = (f32)x / (f32)width;
    f32 v = (f32)y / (f32)height;

    f32 val = 0.0f;
    f32 total = 0.0f;
    for (const auto& w : waves) {
        f32 waveVal = std::sin(TWO_PI * (u * (f32)w.nx + v * (f32)w.ny) + w.phase);
        val += waveVal * w.amplitude;
        total += w.amplitude;
    }
    total = abs(total);
    return (val + total) / (2 * total);
}


f32 NoiseGenerator::SineWindValue(std::vector<WindWave>& waves, f32 x, f32 y) {
    f32 val = 0.0f;
    f32 total = 0.0f;
    for (const auto& w : waves) {
        f32 len = std::sqrt(w.dirX * w.dirX + w.dirY * w.dirY);
        f32 dx = w.dirX / len;
        f32 dy = w.dirY / len;
        f32 value = std::sin((x * dx + y * dy) * w.frequency + w.phase);
        val += value * w.amplitude;
        total += w.amplitude;
    }
    return val / total;
}

void NoiseGenerator::GenerateTilingWindMap(i32 worldSizeX, i32 worldSizeY, Texture& texture, std::vector<TilingWave>& waves){
    texture.FreeData();
    texture.SetPixelFormat(Texture::TEX_FORMAT_R32);
    imax size = texture.height * texture.width;
    f32* dataPtr = new f32[size];
    i32 hi = 0;
    for (i32 y = 0; y < texture.height; y++) {
        for (i32 x = 0; x < texture.width; x++) {
            dataPtr[hi++] = TiledWindValue(x, y, worldSizeX, worldSizeY, waves);
        }
    }
    texture.SetFloatDataPtr(dataPtr);

}


void NoiseGenerator::GenerateWindMap(Texture& texture, std::vector<WindWave>& waves) {
    texture.FreeData();
    texture.SetPixelFormat(Texture::TEX_FORMAT_R32);
    imax size = texture.height * texture.width;
    f32* dataPtr = new f32[size];
    i32 hi = 0;
    for (i32 y = 0; y < texture.height; y++) {
        for (i32 x = 0; x < texture.width; x++) {
            dataPtr[hi++] = SineWindValue(waves, x, y);
        }
    }
    texture.SetFloatDataPtr(dataPtr);
}

NoiseGrad NoiseGenerator::NoiseWithDerivatives(i32 primeIndexOffset, f64 x, f64 y) {
    NoiseGrad output = {};
    i32 ix = (int)std::floor(x);
    i32 iy = (int)std::floor(y);
    f64 fx = x - ix;
    f64 fy = y - iy;
    f64 a = SmoothedNoise(primeIndexOffset, ix, iy);
    f64 b = SmoothedNoise(primeIndexOffset, ix + 1, iy);
    f64 c = SmoothedNoise(primeIndexOffset, ix, iy + 1);
    f64 d = SmoothedNoise(primeIndexOffset, ix + 1, iy + 1);

    f64 u = fx * fx * (3.0 - 2.0 * fx); // using 3rd degree polyn.
    f64 v = fy * fy * (3.0 - 2.0 * fy); // using 3rd degree polyn.
    f64 du = 6.0 * fx * (1.0f - fx); // analytical derivative
    f64 dv = 6.0 * fy * (1.0f - fy); // analytical derivative
    // a + (b-a)u + (c-a)v + (a-b-c+d)uv : Bilinear interpolation simplification
    f64 k0 = a;
    f64 k1 = b - a;
    f64 k2 = c - a;
    f64 k3 = a - b - c + d;
    output.val = k0 + k1 * u + k2 * v + k3 * u * v;
    output.dx = (k1 + k3 * v) * du;
    output.dy = (k2 + k3 * u) * dv;

    output.val = (output.val + 1.0) * 0.5;
    output.dx *= 0.5;
    output.dy *= 0.5;

    return output;
}



f64 NoiseGenerator::RidgedNoise_2D(i32 primeIdx, f32 persistence, f64 x, f64 y, i32 octaves) {
    f64 total = 0;
    f64 frequency = pow(2, octaves);

    f64 amplitude = 1;
    f64 weight = 1.0;
    f64 maxAmp = 0.0;
    for (int i = 0; i < octaves; ++i) {
        frequency /= 2;
        f64 n = Interpolate2DNoise((primeIdx + i) % MAX_PRIME_IDX, x / frequency, y / frequency);
        n = 1.0 - std::abs(n);
        n *= n;
        total += n * amplitude * weight;
        maxAmp += amplitude * weight;

        amplitude *= persistence;
        weight = std::clamp(n, 0.0, 1.0);
    }

    return total / maxAmp;
}

// Initial Frequency is set to 256
f64 NoiseGenerator::ValueNoise_2D(i32 primeIdx, f32 persistence, f64 x, f64 y, i32 octaves) {
    f64 total = 0.0f;
    f64 amplitude = 1.0f;
    f64 frequency = 256.0f;
    for (int i = 0; i < octaves; ++i) {
        amplitude *= persistence;
        total += Interpolate2DNoise((primeIdx + i) % MAX_PRIME_IDX, x / frequency, y / frequency) * amplitude;
        frequency /= 2.0f;
    }
    return total;
}


HeightSlopePair NoiseGenerator::GradientNoise2D(i32 primeIdx, f32 persistence, f64 x, f64 y, i32 octaves, f32 erosion) {
    f64 total = 0.0;
    f64 wavelength = 256.0;
    f64 amplitude = 1.0;
    f64 maxAmplitude = 0.0;
    f64 dx = 0.0;
    f64 dy = 0.0;
    f64 totalSlope = 0.0;
    for (int i = 0; i < octaves; i++) {
        f64 warpFactor = 0.8;
        f64 sampleX = (x / wavelength) + (dx * warpFactor);
        f64 sampleY = (y / wavelength) + (dy * warpFactor);
        NoiseGrad nPoint = NoiseWithDerivatives((primeIdx + i) % MAX_PRIME_IDX, sampleX, sampleY);
        dx += nPoint.dx;
        dy += nPoint.dy;
        f64 slope = dx * dx + dy * dy;
        totalSlope += slope;
        f64 newAmplitude = amplitude / (1.0 + erosion * slope);
        total += nPoint.val * newAmplitude;
        maxAmplitude += newAmplitude;
        amplitude *= persistence;
        wavelength /= 2.0f;
    }
    HeightSlopePair pair{};
    pair.height = total / maxAmplitude;
    pair.slope = totalSlope;
    return pair;
}


// TODO: COMPLETE THIS AND TRY THIS METHOD LATER
f64 NoiseGenerator::LayerNoise2D(i32 primeIdx, f32 persistence, f64 x, f64 y, std::vector<TerrainNoiseLayer>& layers) {
    f64 total = 0;
    imax size = layers.size();
    for (imax i = 0; i < size; i++) {
        total += Interpolate2DNoise((primeIdx + (i32)i) % MAX_PRIME_IDX, x / layers[i].frequency, y / layers[i].frequency) * layers[i].amplitude;
    }
    return total;
}


bool NoiseGenerator::GenerateTerrainHeightMap(TerrainHeightData& data, TerrainConfig& config) {
    if (data.sizeY == 0 && data.sizeX == 0) {
        std::cerr << "[noise generator] size is 0" << std::endl;
        return false;
    }
    data.data.clear();
    i32 arrayLen = data.sizeY * data.sizeX;
    data.data.resize(arrayLen, 0);
    data.slopes.resize(arrayLen, 0);
    // data.sourceCenterX = 0;
    // data.sourceCenterY = 0;
    GenerateHeightForCoordinatesInRange(data, config, data.windowMinX, data.windowMaxX, data.windowMinY, data.windowMaxY);
    data.isGenerated = true;
    return true;
}


void NoiseGenerator::GenerateHeightForCoordinatesInRange(TerrainHeightData& hData, TerrainConfig& config,
    int xMin, int xMax, int yMin, int yMax)

{
    switch (hData.noiseType) {
        // simplest
        case TerrainHeightData::TYPE_PERLIN_SIMPLE: {
            for (i32 y = yMin; y <= yMax; y++) {
                i32 bufferY = TrueMod(y, hData.sizeY);
                i32 startIdx = bufferY * hData.sizeX;
                for (i32 x = xMin; x <= xMax; x++) {

                    f64 val = ValueNoise_2D(config.seed, config.persistence, x, y, config.octaves);
                    val = (val + 1.0) / 2.0;
                    i32 bufferX = TrueMod(x, hData.sizeX);
                    hData.data[startIdx + bufferX] = static_cast<f32>(val);
                }
            }
            break;
        }
        // variation on simple perlin
        case TerrainHeightData::TYPE_PERLIN_RIDGED: {
            for (i32 y = yMin; y <= yMax; y++) {
                i32 bufferY = TrueMod(y, hData.sizeY);
                i32 startIdx = bufferY * hData.sizeX;

                for (i32 x = xMin; x <= xMax; x++) {

                    f64 val = RidgedNoise_2D(config.seed, config.persistence, x, y, config.octaves);
                    i32 bufferX = TrueMod(x, hData.sizeX);
                    hData.data[startIdx + bufferX] = static_cast<f32>(val);
                }
            }
            break;
        }
        // doesn't give good results
        case TerrainHeightData::TYPE_DOMAIN_WARP: {
            const f64 warpOffset = 5.2;
            const f64 warpStrength = 15.0;
            for (i32 y = yMin; y <= yMax; y++) {
                i32 bufferY = TrueMod(y, hData.sizeY);
                i32 startIdx = bufferY * hData.sizeX;

                for (i32 x = xMin; x <= xMax; x++) {

                    f64 warpX = ValueNoise_2D(config.seed, config.persistence, x, y, 3) * warpStrength;
                    f64 warpY = ValueNoise_2D(config.seed, config.persistence, x + warpOffset, y + warpOffset, 3) * warpStrength;
                    f64 val = ValueNoise_2D(config.seed, config.persistence, x + warpX, y + warpY, config.octaves);
                    val = (val + 1.0) / 2.0;

                    i32 bufferX = TrueMod(x, hData.sizeX);
                    hData.data[startIdx + bufferX] = static_cast<f32>(val);
                }
            }
            break;
        }
        // TODO: reimplement correctly
        case TerrainHeightData::TYPE_PERLIN_LAYERED: {
            break;
        }

        // Complex. The one actually used!
        case TerrainHeightData::TYPE_DERIVATIVES: {
            for (i32 y = yMin; y <= yMax; y++) {
                i32 bufferY = TrueMod(y, hData.sizeY);
                i32 startIdx = bufferY * hData.sizeX;

                for (i32 x = xMin; x <= xMax; x++) {
                    auto heightSlope = GradientNoise2D(config.seed, config.persistence, x, y, config.octaves, config.erosionFactor);
                    i32 bufferX = TrueMod(x, hData.sizeX);
                    hData.data[startIdx + bufferX] = static_cast<f32>(heightSlope.height);
                    hData.slopes[startIdx + bufferX] = heightSlope.slope;
                }
            }
            break;
        }

    }
}



void NoiseGenerator::GenerateBiomsInRange(BiomData& data,
    TerrainHeightData& hMap,
    SplatMapData& splatmap,
    TerrainConfig& config,
    i32 xMin, i32 xMax, i32 yMin, i32 yMax)
{
    if (data.sizeY == 0 || data.sizeX == 0) {
        std::cerr << "Error, size is 0" << std::endl;
        return;
    }
    i32 len = data.sizeX * data.sizeY;
    if (data.temperature.size() != len) {
        data.temperature.resize(len, 0);
    }
    if (data.moisture.size() != len) {
        data.moisture.resize(len, 0);
    }
    if (data.biomMap.size() != len) {
        data.biomMap.resize(len, 0);
    }

    // printf("yMin %d, yMax %d, xMin %d, xMax %dm length: %d \n", yMin, yMax, xMin, xMax, len);
    for (i32 y = yMin; y <= yMax; y++) {
        i32 bufferY = TrueMod(y, data.sizeY);
        i32 startIdx = bufferY * data.sizeX;

        for (i32 x = xMin; x <= xMax; x++) {

            i32 bufferX = TrueMod(x, data.sizeX);
            i32 i = startIdx + bufferX;

            f32 temperature = ValueNoise_2D(config.temperatureMapSeed, config.temperatureMapPersistence, x+config.temperatureOffset[0], y+config.temperatureOffset[1], config.temperatureMapOctaves);
            f32 moisture = ValueNoise_2D(config.moistureMapSeed, config.moistureMapPersistence, x+config.moistureOffset[0], y+config.moistureOffset[1], config.moistureMapOctaves);
            temperature = (temperature + 1) / 2;
            moisture = (moisture + 1) / 2;

            data.temperature[i] = temperature;
            data.moisture[i] = moisture;

            // printf("temperature %f, moisture %f,  i %d \n", temperature, moisture, i);

            f32 hRaw = hMap.data[i];
            f32 hVis = std::pow(hRaw * TerrainConfig::TerrainHeightScale, TerrainConfig::HeightPower);
            i16 Biom = 0;

            if (hVis < config.waterLevel) { // near or below water
                Biom = BiomData::BIOM_RiverSand;
            }
            else if (hVis < config.elevatedLevel) { // plains

                if (temperature < config.temperatureCold) {

                    if (moisture <= config.moistureDry)
                        Biom = BiomData::BIOM_Tundra;
                    else
                        Biom = BiomData::BIOM_Taiga;
                }
                else if (temperature < config.temperatureNormal) {

                    if (moisture <= config.moistureDry)
                        Biom = BiomData::BIOM_Grass;
                    else if (moisture <= config.moistureNormal)
                        Biom = BiomData::BIOM_Forest;
                    else
                        Biom = BiomData::BIOM_Rainforest;

                }
                else {
                    if (moisture <= config.moistureDry)
                        Biom = BiomData::BIOM_Desert;
                    else if (moisture <= config.moistureNormal)
                        Biom = BiomData::BIOM_Savanna;
                    else
                        Biom = BiomData::BIOM_Rainforest;
                }


            }
            else if (hVis < config.peakLevel){ // elevated

                if (temperature < config.temperatureCold) {

                    if (moisture <= config.moistureDry)
                        Biom = BiomData::BIOM_Tundra;
                    else
                        Biom = BiomData::BIOM_Taiga;
                }
                else if (temperature < config.temperatureNormal) {

                    if (moisture <= config.moistureDry)
                        Biom = BiomData::BIOM_Grass;
                    else if (moisture <= config.moistureNormal)
                        Biom = BiomData::BIOM_Forest;
                    else
                        Biom = BiomData::BIOM_Rainforest;
                }
                else {
                    if (moisture <= config.moistureDry)
                        Biom = BiomData::BIOM_Desert;
                    else if (moisture <= config.moistureNormal)
                        Biom = BiomData::BIOM_Savanna;
                    else
                        Biom = BiomData::BIOM_Rainforest;
                }
            }
            else { // very high

                if (moisture <= config.moistureDry)
                    Biom = BiomData::BIOM_Rock;
                else
                    Biom = BiomData::BIOM_Snow;
            }
            data.biomMap[i] = Biom;
        }
    }
}



bool NoiseGenerator::GenerateSplatMapForTerrain(Terrain& terrain, int xMin, int xMax, int yMin, int yMax)
{
    auto& splatMap = terrain.terrainSplat;
    auto& hMap = terrain.heightData;
    auto& biomes = terrain.biomesData;
    if (hMap.data.empty()) {
        std::cerr << "[NoiseGen] TerrainNoise.dataPtr is null!" << std::endl;
        return false;
    }
    i32 channels = splatMap.stride;
    if (channels == 0) {
        splatMap.stride = channels = 4;
    }

    i32 arrSize = hMap.data.size() * splatMap.stride;
    if (splatMap.data.size() != arrSize) {
        splatMap.data.resize(arrSize);
    }

    splatMap.sizeX = hMap.sizeX;
    splatMap.sizeY = hMap.sizeY;
    for (i32 y = yMin; y <= yMax; y++)
    {
        i32 bufferY = TrueMod(y, splatMap.sizeY);
        i32 startIdx = bufferY * splatMap.sizeX;
        for (i32 x = xMin; x <= xMax; x++)
        {
            i32 bufferX = TrueMod(x, splatMap.sizeX);
            i32 i = startIdx + bufferX;
            // Weights
            f32 wSand = 0.0f;
            f32 wGrass  = 0.0f;
            f32 wRock = 0.0f;
            f32 wSnow = 0.0f;

            i16 biome = biomes.biomMap[i];

            f32 rawSlope = hMap.slopes[i];
            f32 height = hMap.data[i];
            height = max(height, 0.001f);
            f32 trueSlope = TerrainConfig::HeightPower * std::pow(height * terrain.config.heightScale, TerrainConfig::HeightPower - 1.0f) * terrain.config.heightScale * rawSlope;
            f32 slopeBlend = std::clamp(trueSlope / terrain.config.rockSteepness, 0.0f, 1.0f);
            slopeBlend = slopeBlend * slopeBlend * (3.0f - 2.0f * slopeBlend); // Smoothstep

            switch (biome) {
                case BiomData::BIOM_None:  wSand = 1.0f; break;
                case BiomData::BIOM_RiverSand: wSand = 1.0f; break;
                case BiomData::BIOM_Grass: wGrass = 1.0f; break;
                case BiomData::BIOM_Forest: wGrass = 1.0f; break;
                case BiomData::BIOM_Pine: wGrass = 1.0f; break;
                case BiomData::BIOM_Rock: wRock = 1.0f; break;
                case BiomData::BIOM_Snow: wSnow = 1.0f; break;
                case BiomData::BIOM_Desert: wSand = 1.0f; break;
                case BiomData::BIOM_Rainforest: wGrass = 1.0f; break;
                case BiomData::BIOM_Tundra: wSnow = 1.0f; break;
                case BiomData::BIOM_Taiga: wSnow = 1.0f; break;
                case BiomData::BIOM_Savanna: wGrass = 1.0f; break;
                default: wGrass = 1.0f; break;
            }

            wSand  *= (1.0f - slopeBlend);
            wGrass *= (1.0f - slopeBlend);
            wSnow  *= (1.0f - slopeBlend);
            wRock  += slopeBlend;
            wRock   = std::clamp(wRock, 0.0f, 1.0f);

            /* R */ splatMap.data[i * channels + 0] = static_cast<u8>(wSand * 255.0f);
            /* G */ splatMap.data[i * channels + 1] = static_cast<u8>(wGrass * 255.0f);
            /* B */ splatMap.data[i * channels + 2] = static_cast<u8>(wRock * 255.0f);
            /* A */ splatMap.data[i * channels + 3] = static_cast<u8>(wSnow * 255.0f);
        }
    }

    // Debugging
    // for (i32 y = yMin; y <= yMax; y += 10) {
    //     i32 bufferY = TrueMod(y, splatMap.sizeY);
    //     i32 startIdx = bufferY * splatMap.sizeX;
    //     for (i32 x = xMin; x <= xMax; x += 10) {
    //         i32 bufferX = TrueMod(x, splatMap.sizeX);
    //
    //         i32 i = startIdx + bufferX;
    //         i16 biome = biomes.biomMap[i];
    //         switch (biome) {
    //             case BiomData::BIOM_None: printf("BIOM_None \n"); break;
    //             case BiomData::BIOM_RiverSand: printf("BIOM_RiverSand \n"); break;
    //             case BiomData::BIOM_Grass: printf("BIOM_Grass \n"); break;
    //             case BiomData::BIOM_Forest: printf("BIOM_Forest \n"); break;
    //             case BiomData::BIOM_Pine: printf("BIOM_Pine \n"); break;
    //             case BiomData::BIOM_Rock: printf("BIOM_Rock \n"); break;
    //             case BiomData::BIOM_Snow: printf("BIOM_Snow \n"); break;
    //             case BiomData::BIOM_Desert: printf("BIOM_Desert \n"); break;
    //             case BiomData::BIOM_Rainforest: printf("BIOM_Rainforest \n"); break;
    //             case BiomData::BIOM_Tundra: printf("BIOM_Tundra \n"); break;
    //             case BiomData::BIOM_Taiga: printf("BIOM_Taiga \n"); break;
    //             case BiomData::BIOM_Savanna: printf("BIOM_Savanna \n"); break;
    //         }
    //     }
    // }


    splatMap.isGenerated = true;
    return true;
}


