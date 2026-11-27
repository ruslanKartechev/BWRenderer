#pragma once
#include "glad/glad.h"
#include "Handle.h"

struct RenderMesh {
    Handle hMesh;
    Handle hMaterial;
    GLuint vao;
    GLuint vbo;
    GLuint ebo;
};
