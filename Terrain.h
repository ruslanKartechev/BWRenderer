#pragma once
#include "BiomData.h"
#include "MyTypes.h"
#include "RenderObject.h"
#include "Handle.h"
#include "SplatMapData.h"
#include "TerrainHeightData.h"
#include "ClipmapMesh.h"
#include "TerrainConfig.h"

class Terrain {
public:
    static constexpr f32 HeightPower = 3.0f;
    TerrainConfig config = {};

    TransformHandle hTransform = {};
    MaterialHandle hMaterial = {};

    TerrainHeightData heightData {};
    TextureHandle hHeightMap;

    SplatMapData terrainSplat {};
    TextureHandle hSplatMap;

    BiomData biomesData {};
    TextureHandle hTemperatureMap;
    TextureHandle hMoistureMap;

    TextureHandle hDebugMap;

    ClipmapMesh singleMesh = {}; // not used

    ClipmapMesh centerMesh = {};
    ClipmapMesh blockMesh = {};
    ClipmapMesh fixUpXMesh = {};
    ClipmapMesh fixUpZMesh = {};
    ClipmapMesh trimXMesh = {};
    ClipmapMesh trimZMesh = {};

    ClipmapMesh zeroAreaX1 = {};
    ClipmapMesh zeroAreaX2 = {};
    ClipmapMesh zeroAreaZ1 = {};
    ClipmapMesh zeroAreaZ2 = {};


    f32 worldSize = 256.0f;

    bool isBuilt;
    // Debugging purposes
    bool fixTerrain;
    // Debugging purposes
    bool fixTexture;

    void GenerateMeshData();
    void FreeData();
    f32 GetHeightAt(f32 x, f32 z);
    void GetVertexOriginPosition(vec3 worldPosition, vec3 outPosition);

    void CalculateDirtyStrips(i32 srcPosX, i32 srcPosY,
                            i32& deltaX, i32& deltaY,
                            i32& newMinX, i32& newMaxX,
                            i32& newMinY, i32& newMaxY);


private:

    static void GenerateGridNoUV(ClipmapMesh& mesh, int verticesX, int verticesZ, float stepX = 1, float stepZ = 1);
    static void GenerateStrip(ClipmapMesh& mesh, int length,float stepX, float stepZ, bool reversTriangles);
    void GenerateSingleGrid();

};

