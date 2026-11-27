#pragma once
#include "MyTypes.h"
#include "Mesh.h"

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

    static void GenerateTree(Mesh& outMesh, GrassGenerationArgs& config);

    static void GenerateBush(Mesh& outMesh, GrassGenerationArgs& config);

    static void GenerateProceduralFlower(Mesh& mesh, const GrassGenerationArgs& config);

    static void GenerateDaisy(Mesh& mesh, const GrassGenerationArgs& config);

    static void GenerateRose(Mesh& mesh, const GrassGenerationArgs& config);

    static void GenerateTulip(Mesh& mesh, const GrassGenerationArgs& config);


};