#include "NoiseGenerator.h"
#include "Engine.h"
#include <iostream>
#include <cmath>
#include "Utils.h"

static constexpr i32 TERRAIN_NOISE_TYPE = TerrainHeightData::TYPE_MINECRAFT;
static constexpr f64 PI = 3.1415927;
static constexpr f32 TWO_PI = 6.28318530718f;

#define MAX_PRIME_IDX 10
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



//region General Random values And Interpolation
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
static f64 CosInterpolate(f64 a, f64 b, f64 x) {
    f64 f = (1 - cos(x * PI)) * 0.5;
    return  a * (1 - f) + b * f;
}

static f64 SmoothNoise4Tap(i32 i, f64 x, f64 y) {
    i32 integer_X = (i32)std::floor(x);
    f64 fractional_X = x - integer_X;
    i32 integer_Y = (i32)std::floor(y);
    f64 fractional_Y = y - integer_Y;

    f64 v1 = SmoothedNoise(i, integer_X + 0, integer_Y + 0);
    f64 v2 = SmoothedNoise(i, integer_X + 1, integer_Y + 0);
    f64 v3 = SmoothedNoise(i, integer_X + 0, integer_Y + 1);
    f64 v4 = SmoothedNoise(i, integer_X + 1, integer_Y + 1);

    f64 i1 = CosInterpolate(v1, v2, fractional_X);
    f64 i2 = CosInterpolate(v3, v4, fractional_X);
    return CosInterpolate(i1, i2, fractional_Y);
}
//endregion




//region Wind Noise

f32 NoiseGenerator::SineWindValue(const std::vector<WindWave>& waves, f32 x, f32 y) {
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

void NoiseGenerator::GenerateTilingWindMap(
        vector2Int textureSize,
        Texture& texture,
        const std::vector<TilingWave>& waves)
{
    texture.FreeData();
    texture.SetSize(textureSize.x, textureSize.y);
    f32* dataPtr = new f32[textureSize.x * textureSize.y];
    i32 hi = 0;
    for (i32 y = 0; y < textureSize.y; y++) {
        for (i32 x = 0; x < textureSize.x; x++) {
            dataPtr[hi++] = TiledWindValue(x, y, textureSize.x, textureSize.y, waves);
        }
    }
    texture.SetSingleChannelFloatDataOfFormat(dataPtr, textureSize.x, textureSize.y, Texture::TEX_FORMAT_R32);
}

f32 NoiseGenerator::TiledWindValue(i32 x, i32 y, i32 width, i32 height, const std::vector<TilingWave>& waves) {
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


void NoiseGenerator::GenerateWindMap(Texture& texture, const std::vector<WindWave>& waves) {
    texture.FreeData();
    imax size = texture.height * texture.width;
    f32* dataPtr = new f32[size];
    i32 hi = 0;
    for (i32 y = 0; y < texture.height; y++) {
        for (i32 x = 0; x < texture.width; x++) {
            dataPtr[hi++] = SineWindValue(waves, x, y);
        }
    }
    texture.SetSingleChannelFloatDataOfFormat(dataPtr, texture.width, texture.height, Texture::TEX_FORMAT_R32);
}

//endregion




// region General Noise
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
        f64 n = SmoothNoise4Tap((primeIdx + i) % MAX_PRIME_IDX, x / frequency, y / frequency);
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
        total += SmoothNoise4Tap((primeIdx + i) % MAX_PRIME_IDX, x / frequency, y / frequency) * amplitude;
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


f64 NoiseGenerator::LayerNoise2D(i32 primeIdx, f64 x, f64 y, std::vector<NoiseLayer>& layers) {
    f64 total = 0;
    imax size = layers.size();
    for (imax i = 0; i < size; i++) {
        float w = layers[i].frequency;
        float shift = layers[i].weight;
        total += SmoothNoise4Tap(primeIdx, (x+shift) * w, (y+shift) * w) * layers[i].amplitude;
    }
    return total;
}
//endregion





bool NoiseGenerator::GenerateTerrainHeightMap(TerrainHeightData& data, TerrainConfig& config) {
    if (data.sizeY == 0 && data.sizeX == 0) {
        std::cerr << "[noise generator] size is 0" << std::endl;
        return false;
    }
    data.data.clear();
    const i32 arrayLen = data.sizeY * data.sizeX;
    data.data.assign(arrayLen, 0.0f);
    data.slopes.assign(arrayLen, 0.0f);
    data.erosion.assign(arrayLen, 0.0f);
    data.riverMask.assign(arrayLen, 0.0f);

    GenerateHeightForCoordinatesInRange(data, config, data.windowMinX, data.windowMaxX, data.windowMinY, data.windowMaxY);
    data.isGenerated = true;
    return true;
}


void NoiseGenerator::GenerateHeightForCoordinatesInRange(TerrainHeightData& hData, TerrainConfig& config,
    int xMin, int xMax, int yMin, int yMax){

    switch (TERRAIN_NOISE_TYPE) {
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

        case TerrainHeightData::TYPE_PERLIN_LAYERED: {
            // std:: cout << "  ---  Layers count:   " << config.noiseLayers.size() << "   ---   " << std::endl;
            f64 maxHeight = 1.0;
            for (auto& layer : config.terrainHeightNoiseLayers) {
                if (abs(layer.amplitude) >= maxHeight)
                    maxHeight = abs(layer.amplitude);
                // maxHeight += abs(layer.amplitude);
            }

            for (i32 y = yMin; y <= yMax; y++) {
                i32 bufferY = TrueMod(y, hData.sizeY);
                i32 startIdx = bufferY * hData.sizeX;
                for (i32 x = xMin; x <= xMax; x++) {
                    i32 bufferX = TrueMod(x, hData.sizeX);
                    hData.data[startIdx + bufferX] = (f32)LayerNoise2D(config.seed, x, y, config.terrainHeightNoiseLayers) / maxHeight;
                    hData.slopes[startIdx + bufferX] = 0.0;
                }
            }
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
        case TerrainHeightData::TYPE_MINECRAFT:
            for (i32 y = yMin; y <= yMax; ++y) {
                const i32 bufferY = TrueMod(y, hData.sizeY);
                const i32 startIdx = bufferY * hData.sizeX;

                for (i32 x = xMin; x <= xMax; ++x) {
                    const i32 idx = startIdx + TrueMod(x, hData.sizeX);
                    TerrainSample sample{};
                    EvaluateMinecraftTerrain(sample, config.seed, x, y, config);

                    hData.data[idx]      = sample.height01;
                    hData.erosion[idx]   = sample.erosion01;
                    hData.riverMask[idx] = sample.riverMask;
                }
            }
            for (i32 y = yMin; y <= yMax; ++y) {
                const i32 bufferY = TrueMod(y, hData.sizeY);
                const i32 startIdx = bufferY * hData.sizeX;

                for (i32 x = xMin; x <= xMax; ++x) {
                    const i32 idx = startIdx + TrueMod(x, hData.sizeX);
                    hData.slopes[idx] = ComputeLocalSlope(hData, x, y, config.heightScale);
                }
            }
            break;
    }
}




static constexpr i32 SEED_OFFSET_CONTINENT  = 0;
static constexpr i32 SEED_OFFSET_EROSION    = 2;
static constexpr i32 SEED_OFFSET_RIVER      = 4;
static constexpr i32 SEED_OFFSET_WARP_X     = 6;
static constexpr i32 SEED_OFFSET_WARP_Y     = 8;
static constexpr i32 SEED_OFFSET_DETAIL     = 9;



static f32 SampleNormalizedLayeredNoise(i32 basePrimeIdx, f64 x, f64 y, const std::vector<NoiseLayer>& layers) {
    if (layers.empty()) {
        return 0.5f;
    }
    f64 total = 0.0;
    f64 sumAbsAmp = 0.0;
    for (imax i = 0; i < static_cast<imax>(layers.size()); ++i) {
        const i32 layerPrime = TrueMod(basePrimeIdx + static_cast<i32>(i), MAX_PRIME_IDX);
        const f64 freq = layers[i].frequency;
        const f64 shift = layers[i].weight;
        const f64 amp = layers[i].amplitude;

        // Shift in noise space rather than world space so small shifts stay meaningful at low frequency
        const f64 sx = x * freq + shift;
        const f64 sy = y * freq + shift * (-1.231f); // shift a little bit

        total += SmoothNoise4Tap(layerPrime, sx, sy) * amp;
        sumAbsAmp += std::abs(amp);
    }

    if (sumAbsAmp <= 0.0) {
        return 0.5f;
    }

    const f32 normalized = static_cast<f32>(total / sumAbsAmp); // [-1, 1], clustered near 0
    const f32 stretched = std::clamp(normalized * 1.75f, -1.0f, 1.0f);
    return (stretched + 1.0f) * 0.5f; // True [0, 1]
}



static f32 Smoothstep(f32 edge0, f32 edge1, f32 x) {
    const f32 t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}


// Evaluates a sorted piecewise spline with smoothstep transitions between control points
template <size_t N>
static f32 EvalSpline(f32 x, const SplinePoint (&pts)[N]) {
    if (x <= pts[0].input) return pts[0].output;
    if (x >= pts[N - 1].input) return pts[N - 1].output;

    for (size_t i = 0; i < N - 1; ++i) {
        if (x <= pts[i + 1].input) {
            const f32 t = Smoothstep(pts[i].input, pts[i + 1].input, x);
            return pts[i].output + t * (pts[i + 1].output - pts[i].output);
        }
    }
    return pts[N - 1].output;
}



// Normalized multi-octave fBm in [-1, 1] space
static f32 SampleFbmSigned(i32 baseSeed, f64 x, f64 y, f64 baseFreq, i32 octaves, f32 persistence) {
    f64 total = 0.0;
    f64 sumAmp = 0.0;
    f64 freq = baseFreq;
    f64 amp = 1.0;

    for (i32 i = 0; i < octaves; ++i) {
        const i32 primeIdx = TrueMod(baseSeed + i, MAX_PRIME_IDX);
        total += SmoothNoise4Tap(primeIdx, x * freq, y * freq) * amp;
        sumAmp += amp;
        freq *= 2.0;
        amp *= persistence;
    }

    const f32 normalized = (sumAmp > 0.0) ? static_cast<f32>(total / sumAmp) : 0.0f;
    return std::clamp(normalized * 1.75f, -1.0f, 1.0f);
}



void NoiseGenerator::EvaluateMinecraftTerrain(TerrainSample& sample, i32 seed, f64 x, f64 y, const TerrainConfig& config) {
    static constexpr SplinePoint CONTINENT_SPLINE[] = {
        { -1.00f, 0.06f }, // Deep lake / ocean floor
        { -0.48f, 0.14f }, // Shallow basin
        { -0.32f, 0.25f }, // Waterline (matches WATER_LEVEL_NORM)
        { -0.22f, 0.30f }, // Plains edge
        {  0.35f, 0.34f }, // Wide, flat plains plateau
        {  0.58f, 0.46f }, // Foothills rise
        {  1.00f, 0.56f }, // Highland plateau
    };
    static constexpr SplinePoint EROSION_TO_MOUNTAIN_AMP[] = {
        { -1.00f, 1.00f }, // Dramatic mountain ranges
        { -0.35f, 0.72f }, // Rugged highlands
        { -0.05f, 0.18f }, // Rolling hills transition
        {  0.25f, 0.03f }, // Flat plains
        {  1.00f, 0.00f }, // Basin / swamp flats
    };

    const f32 c = SampleFbmSigned(seed + SEED_OFFSET_CONTINENT, x, y, 0.0009, 4, 0.45f);
    const f32 e = SampleFbmSigned(seed + SEED_OFFSET_EROSION,   x, y, 0.0014, 3, 0.45f);

    // Domain-warped watershed noise for rivers between mountains and on plains  (zero-crossings)
    const f64 warpX = SampleFbmSigned(seed + SEED_OFFSET_WARP_X, x, y, config.RIVER_WARP_FREQ, 2, 0.5f) * config.RIVER_WARP_STRENGTH;
    const f64 warpY = SampleFbmSigned(seed + SEED_OFFSET_WARP_Y, x, y, config.RIVER_WARP_FREQ, 2, 0.5f) * config.RIVER_WARP_STRENGTH;
    const f32 riverNoise = SampleFbmSigned(seed + SEED_OFFSET_RIVER, x + warpX, y + warpY, 0.0016, 2, 0.35f);
    const f32 absRiverNoise = std::abs(riverNoise);

    const f32 baseHeight = EvalSpline(c, CONTINENT_SPLINE);
    const f32 mountainAmp = EvalSpline(e, EROSION_TO_MOUNTAIN_AMP);

    const f32 watershedRidge = Smoothstep(0.12f, 0.78f, absRiverNoise);
    const f32 ridgeDetail = static_cast<f32>(RidgedNoise_2D(seed + SEED_OFFSET_DETAIL, 0.5f, x * 0.45, y * 0.45, 5));
    const f32 plainsDetail = SampleFbmSigned(seed + SEED_OFFSET_DETAIL, x, y, 0.008, 3, 0.45f);

    // Only apply mountains above shoreline; keep lakes smooth underwater
    const f32 landMask = Smoothstep(config.WATER_LEVEL_NORM - 0.02f, config.WATER_LEVEL_NORM + 0.06f, baseHeight);
    f32 height = baseHeight
        + landMask * mountainAmp * watershedRidge * (0.28f + 0.72f * ridgeDetail) * config.MAX_MOUNTAIN_BOOST
        + landMask * (1.0f - mountainAmp) * plainsDetail * config.PLAINS_DETAIL_AMP;

    // Carve rivers along abs(w) == 0
    // Widen rivers in flat plains and narrow in mountains
    const f32 widthScale = 0.75f + 0.55f * (1.0f - mountainAmp);
    const f32 riverMask = 1.0f - Smoothstep(config.RIVER_HALF_WIDTH * widthScale, config.RIVER_BANK_WIDTH * widthScale, absRiverNoise);
    if (height > config.RIVER_BED_HEIGHT) {
        height = height + (config.RIVER_BED_HEIGHT - height) * riverMask;
    }

    // TerrainSample sample{};
    sample.height01  = std::clamp(height, 0.0f, 1.0f);
    sample.erosion01 = (e + 1.0f) * 0.5f;
    sample.riverMask = riverMask;
    sample.continent = c;
    // return sample;
}



f32 NoiseGenerator::ComputeLocalSlope(const TerrainHeightData& hMap, i32 x, i32 y, f32 heightScale) {
    if (hMap.data.empty() || hMap.sizeX <= 0 || hMap.sizeY <= 0) {
        return 0.0f;
    }

    const bool hasWindow = (hMap.windowMaxX > hMap.windowMinX) && (hMap.windowMaxY > hMap.windowMinY);
    const i32 xL = hasWindow ? (std::max)(x - 1, hMap.windowMinX) : (x - 1);
    const i32 xR = hasWindow ? (std::min)(x + 1, hMap.windowMaxX) : (x + 1);
    const i32 yD = hasWindow ? (std::max)(y - 1, hMap.windowMinY) : (y - 1);
    const i32 yU = hasWindow ? (std::min)(y + 1, hMap.windowMaxY) : (y + 1);

    const i32 cx = TrueMod(x, hMap.sizeX);
    const i32 cy = TrueMod(y, hMap.sizeY);
    const f32 dxSpan = static_cast<f32>((std::max)(xR - xL, 1));
    const f32 dySpan = static_cast<f32>((std::max)(yU - yD, 1));

    const f32 hL = hMap.data[cy * hMap.sizeX + TrueMod(xL, hMap.sizeX)] * heightScale;
    const f32 hR = hMap.data[cy * hMap.sizeX + TrueMod(xR, hMap.sizeX)] * heightScale;
    const f32 hD = hMap.data[TrueMod(yD, hMap.sizeY) * hMap.sizeX + cx] * heightScale;
    const f32 hU = hMap.data[TrueMod(yU, hMap.sizeY) * hMap.sizeX + cx] * heightScale;

    const f32 dhdx = (hR - hL) / dxSpan;
    const f32 dhdz = (hU - hD) / dySpan;
    return std::sqrt(dhdx * dhdx + dhdz * dhdz);
}



u8 NoiseGenerator::ClassifyBiomeFromTerrain(
    const TerrainHeightData& data,
    i32 dataIdx,
    f32 effectiveTemp,
    f32 moisture,
    const TerrainConfig& config){

    // Bodies of water and shorelines
    if (data.riverMask[dataIdx] >= config.RIVER_BIOME_THRESHOLD ||
        data.data[dataIdx] <= config.WATER_LEVEL_NORM + config.SHORE_HEIGHT_MARGIN_NORM) {
        return BiomData::BIOM_RiverSand;
    }
    f32 hVis = data.data[dataIdx] * config.heightScale;

    // High mountain peaks
    if (hVis >= config.peakLevel) {
        if (data.slopes[dataIdx] >= config.rockSteepness || (moisture <= config.moistureDry && effectiveTemp > config.temperatureCold)) {
            return BiomData::BIOM_Rock;
        }
        return BiomData::BIOM_Snow;
    }

    // Steep cliffs
    if (data.slopes[dataIdx] >= config.rockSteepness) {
        return BiomData::BIOM_Rock;
    }

    // Mountain biome (low erosion + elevated terrain)
    if (data.erosion[dataIdx] < config.EROSION_MOUNTAIN_MAX && hVis >= config.elevatedLevel) {
        if (effectiveTemp < config.temperatureCold) {
            return (moisture <= config.moistureDry) ? BiomData::BIOM_Tundra : BiomData::BIOM_Snow;
        }
        if (effectiveTemp < config.temperatureHot) {
            return (moisture <= config.moistureDry) ? BiomData::BIOM_Tundra : BiomData::BIOM_Pine;
        }
        return (moisture <= config.moistureDry) ? BiomData::BIOM_Rock : BiomData::BIOM_Savanna;
    }

    // Plains & lowlands (Whittaker temperature x moisture classification)
    if (effectiveTemp < config.temperatureCold) {
        if (moisture <= config.moistureDry)    return BiomData::BIOM_Tundra;
        if (moisture <= config.moistureNormal) return BiomData::BIOM_Pine;
        return BiomData::BIOM_Snow;
    }
    if (effectiveTemp < config.temperatureNormal) {
        // Keep flat plains grassy/forested; transition higher hills into pine
        if (data.erosion[dataIdx] >= config.EROSION_PLAINS_MIN) {
            return (moisture <= config.moistureNormal) ? BiomData::BIOM_Grass : BiomData::BIOM_Forest;
        }
        if (moisture <= config.moistureDry)    return BiomData::BIOM_Grass;
        if (moisture <= config.moistureNormal) return BiomData::BIOM_Forest;
        return BiomData::BIOM_Pine;
    }

    if (effectiveTemp < config.temperatureHot) {
        if (moisture <= config.moistureDry)    return BiomData::BIOM_Savanna;
        if (moisture <= config.moistureNormal) return BiomData::BIOM_Forest;
        return BiomData::BIOM_Rainforest;
    }

    // Hot climate
    if (moisture <= config.moistureDry)    return BiomData::BIOM_Desert;
    if (moisture <= config.moistureNormal) return BiomData::BIOM_Savanna;
    return BiomData::BIOM_Rainforest;
}




void NoiseGenerator::GenerateBiomsInRange(
    BiomData& data,
    TerrainHeightData& hMap,
    const TerrainConfig& config,
    i32 xMin, i32 xMax, i32 yMin, i32 yMax)
{
    if (data.sizeY == 0 || data.sizeX == 0) {
        std::cerr << "[NoiseGenerator] Error, biome size is 0" << std::endl;
        return;
    }

    const i32 len = data.sizeX * data.sizeY;
    if (static_cast<i32>(data.temperature.size()) != len) data.temperature.resize(len, 0.0f);
    if (static_cast<i32>(data.moisture.size()) != len)    data.moisture.resize(len, 0.0f);
    if (static_cast<i32>(data.biomMap.size()) != len)     data.biomMap.resize(len, 0.0f);


    const f32 waterLevelVis = config.WATER_LEVEL_NORM * config.heightScale;
    const f32 elevRange = (std::max)(config.peakLevel - waterLevelVis, 1.0f);

    for (i32 y = yMin; y <= yMax; ++y) {
        const i32 bufferY = TrueMod(y, data.sizeY);
        const i32 startIdx = bufferY * data.sizeX;

        for (i32 x = xMin; x <= xMax; ++x) {
            const i32 i = startIdx + TrueMod(x, data.sizeX);
            // TerrainSample sample = EvaluateMinecraftTerrain(config.seed, x, y, config);
            // sample.height01 = std::clamp(hMap.data[i], 0.0f, 1.0f);

            const f32 hVis = hMap.data[i] * config.heightScale;

            const f32 temp01 = SampleNormalizedLayeredNoise(
                config.seed + config.TEMP_SEED_OFFSET, x, y, config.temperatureNoiseLayers);
            const f32 moisture = SampleNormalizedLayeredNoise(
                config.seed + config.MOISTURE_SEED_OFFSET, x, y, config.moistureNoiseLayers);

            const f32 baseTemp = config.TEMP_MIN_CELSIUS + temp01 * (config.TEMP_MAX_CELSIUS - config.TEMP_MIN_CELSIUS);
            const f32 elev01 = std::clamp((hVis - waterLevelVis) / elevRange, 0.0f, 1.0f);
            const f32 effectiveTemp = baseTemp - elev01 * config.ALTITUDE_COOLING_C;

            data.temperature[i] = effectiveTemp;
            data.moisture[i] = moisture;
            data.biomMap[i] = static_cast<f32>(ClassifyBiomeFromTerrain(hMap, i, effectiveTemp, moisture, config));
        }
    }

    data.isGenerated = true;
}






