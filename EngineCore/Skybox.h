#pragma once
#include "RenderMesh.h"
#include "glad/glad.h"

struct Skybox {
    RenderMesh renderData;
    TextureHandle textureHandle;
};
