#pragma once
#include <vector>
#include <iostream>

#include <string>
#include "RenderObject.h"
#include "cglm/cglm.h"
#include "Mesh.h"


struct InstanceEntry {
    mat4 modelMatrix;
};


struct InstanceBuffer {

    std::string name {};


    u32 glArrayObject {0};
    std::vector<InstanceEntry> entries = {};
    RenderMesh renderData {};
    bool isDirty;
    bool positionOnly;
    bool active {true};
};


struct DrawIndirectCommand {
    u32 count;          // Index count
    u32 instanceCount;  // Atomic counter
    u32 firstIndex;
    u32 baseVertex;
    u32 baseInstance;
};



struct VegetationBuffer {
    std::string name {"none"};

    GLuint instancesSSBO {0};
    GLuint indirectCommandBuffer {0};

    u32 vegetationType {0};
    u32 generation {0};
    bool active {true};

    MaterialHandle computeMaterial {};
    CombinedMesh combinedMesh {};
    MaterialHandle renderMaterial;

    TextureHandle windMapHandle {};
    TextureHandle normalsHandle {};

    GLuint vao;
    GLuint vbo;
    GLuint ebo;

    ivec3 dispatchSize {64, 64, 1};


};