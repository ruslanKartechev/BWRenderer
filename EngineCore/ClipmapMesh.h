#pragma once
#include "MyTypes.h"
#include "glad/glad.h"

struct ClipmapMesh {
    f32* vertexDataPtr = nullptr;
    i32* indexDataPtr = nullptr;
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    i32 vertexDataCount = 0;
    i32 indexCount = 0;
    i32 stride = 5;
    i32 sizeX = 0; // Size in world units
    i32 sizeZ = 0; // Size in world units

};
