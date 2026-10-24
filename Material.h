#pragma once
#include <string>
#include <vector>
#include "Handle.h"
#include "MyTypes.h"
#include "vector4.h"
#include "RenderMode.h"

struct NameBindingPair {
    Handle assetHandle;
    i32 binding {0};

    NameBindingPair(Handle assetHandle, i32 binding) {
        this->assetHandle = assetHandle;
        this->binding = binding;
    }
};


using NameFloatPair = std::pair<std::string, f32>;

using NameVectorPair = std::pair<std::string, vector4>;

using ShaderUniformLocation = u32;

struct MaterialTextureProp {
    Handle texHandle;
    i32 layoutIndex;

    MaterialTextureProp() {
        texHandle = {0,0};
        layoutIndex = {0};
    }

    MaterialTextureProp(Handle handle, i32 layoutIdx) {
        texHandle = Handle(handle);
        layoutIndex = layoutIdx;
    }
};



class Material {
public:
    // definition
    std::string shaderName;
    std::vector<NameFloatPair> floatsDefinitions;
    std::vector<NameVectorPair> vectorsDefinitions;
    std::vector<std::pair< std::string, NameBindingPair > > texturesDefinitions;

    // runtime
    Handle shaderHandle;
    std::vector<std::pair<ShaderUniformLocation, float>> floats;
    std::vector<std::pair<ShaderUniformLocation, vector4>> vectors;
    std::vector<std::pair<ShaderUniformLocation, MaterialTextureProp>> textures;

    bool didInit = false;
    bool writeDepth = true;
    bool passCameraPosition = false;
    bool passTime = false;

    RenderMode renderMode = RenderMode::Opaque;

    void SetFloatDefinition(const std::string& name, float value);

    void SetVectorDefinition(const std::string& name, vector4 value);

    void SetTextureDefinition(const std::string& propertyName, Handle handle, i32 binding);

    void SetTextureData(ShaderUniformLocation uniformLoc, Handle textureHandle, i32 layoutIndex);

};