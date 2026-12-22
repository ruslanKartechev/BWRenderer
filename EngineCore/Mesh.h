#pragma once
#include <string>
#include "MyTypes.h"
#include <vector>


struct Mesh{
    std::string name = {};

    f32* vertexData = nullptr;
    i32* indexData = nullptr;

    i32 vertexDataCount;
    i32 indexCount;

    i32 stride;
    i32 startIndexVertex = 0;
    i32 startIndexUV = 0;
    i32 startIndexColor = 0;
    i32 startIndexNormals = 0;
    i32 startIndexTangent = 0;
};

struct CombinedMeshIndexPair{
    u32 vertexStartIdx;
    u32 indexStartIdx;
    u32 indexCount;

};


struct CombinedMesh{
    Mesh mesh {};
    // Index Data per individual mesh (shifted w.r.t. global counter).
    std::vector<CombinedMeshIndexPair> subMeshes {};
};




void Mesh_Print(Mesh& mesh);

void Mesh_DefaultSphere(Mesh& mesh);

void Mesh_DefaultCapsule(Mesh& mesh);

void Mesh_DefaultPlane(Mesh& mesh);

void Mesh_DefaultQuad(Mesh& mesh);

void Mesh_DefaultDonut(Mesh& mesh);

void Mesh_DefaultPyramid(Mesh& mesh);

void Mesh_DefaultCube(Mesh& mesh);

void Mesh_Clear(Mesh& mesh);

void Mesh_DefaultCutCone(Mesh& mesh);


CombinedMeshIndexPair Mesh_AddIntoCombined(CombinedMesh& uberMesh,
 const Mesh& addedMesh);


