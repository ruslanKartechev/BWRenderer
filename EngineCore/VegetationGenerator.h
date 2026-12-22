#pragma once
#include "MyTypes.h"
#include "Mesh.h"
#include "Texture.h"

struct GrassGenerationArgs {
    f32 height;
    f32 width; // width at the top
    f32 widthBase; // width at the very bottom

    i32 stepsCount;
    f32 topSectionHeight;
    f32 topPointXLerp;
};


class VegetationGenerator {

public:
    static void GenerateGrassBlade(Mesh& outMesh, GrassGenerationArgs& config);

    static void GenerateGrassTufts(Mesh& mesh, const GrassGenerationArgs& config);

    static void GenerateProceduralFlower(Mesh& mesh, const GrassGenerationArgs& config);

    // Flower-head generation
    static void GenerateDaisy(Mesh& mesh, const GrassGenerationArgs& config);
    static void GenerateRose(Mesh& mesh, const GrassGenerationArgs& config);
    static void GenerateTulip(Mesh& mesh, const GrassGenerationArgs& config);

    // Flower-head Normal Map Generation
    static void GenerateDaisyNormalMap(const GrassGenerationArgs& config, Texture& texture, i32 size, f32 curvature);
    static void GenerateRoseNormalMap(const GrassGenerationArgs& config, Texture& texture, i32 size, f32 curvature);
    static void GenerateTulipNormalMap(const GrassGenerationArgs& config, Texture& texture, i32 size, f32 curvature);

    static void GenerateBladeNormalMap(
        Texture& texture,
        i32 size,
        f32 tipTiltDeg = 20.0f,  // Upward tilt at the blade tip (degrees)
        f32 edgeCurveDeg = 40.0f // Horizontal rounding at left/right edges (degrees)
    );
};