#include "RenderObject.h"


void RenderObject::SetName(const char* name)
{
    this->name = name;
}

void RenderObject::SetMaterialAll(const Handle& handle) {
    for (auto& submesh : renderMeshes) {
        submesh.hMaterial = handle;
    }
}


void RenderObject::AppendNewMeshAndShader(const Handle& meshHandle, const Handle& shaderHandle) {
    auto size = renderMeshes.size();
    renderMeshes.resize(size + 1);
    renderMeshes[size].hMesh = meshHandle;
    renderMeshes[size].hMaterial = shaderHandle;
}
