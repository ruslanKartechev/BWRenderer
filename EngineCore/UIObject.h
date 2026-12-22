#pragma once
#include "RenderMesh.h"
#include "cglm/cglm.h"

class UIObject {

public:
    Handle hMaterial;
    Handle hMainTex;

    vec2 position;
    vec2 size;
    float rotation = 0.0;
    float shadeTint = 1.0;

    GLuint vao;
    GLuint vbo;
    GLuint ebo;
    u32 flags = 0; // 0 - non-allocated, allocated otherwise

};

