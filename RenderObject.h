#pragma once
#include "RenderMesh.h"
#include "SlotsMap.h"
#include <string>

class ObjectDefinition {
public:
    std::string name = {};
    std::vector<MeshHandle> Meshes = {};
    std::vector<MaterialHandle> Materials = {}; // TODO: implement material parsing from FBX

};

class RenderObject {
public:
    std::vector<RenderMesh> renderMeshes {};
    Handle hTransform;
    std::string name;

    void SetName(const char* name);

    void AppendNewMeshAndShader(const Handle& meshHandle, const Handle& shaderHandle);

    void SetMaterialAll(const Handle& handle);
};

