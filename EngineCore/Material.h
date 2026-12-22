#pragma once
#include <string>
#include <vector>
#include "Handle.h"
#include "MyTypes.h"
#include "vector4.h"
#include "RenderMode.h"
#include "TextureDefinition.h"



struct HandleBindingPair {
    Handle assetHandle;
    i32 binding {0};

    HandleBindingPair(Handle assetHandle, i32 binding) {
        this->assetHandle = assetHandle;
        this->binding = binding;
    }

    HandleBindingPair() {
        assetHandle = {0,0};
        binding = {0};
    }
};


using NameHandleBinding = std::pair< std::string, HandleBindingPair >;

using NameFloatPair = std::pair<std::string, f32>;

using NameVectorPair = std::pair<std::string, vector4>;

using ShaderLoc = u32;



class Material {
public:
    // definition
    std::string name;
    std::string shaderName;
    std::vector<NameFloatPair> floatsDefinitions;
    std::vector<NameVectorPair> vectorsDefinitions;
    std::vector<NameHandleBinding> textureHandleDefinition;
    std::vector<TextureDefinition> textureRawDefinitions;

    // runtime
    Handle shaderHandle;
    std::vector<std::pair<ShaderLoc, float>> floats;
    std::vector<std::pair<ShaderLoc, vector4>> vectors;
    std::vector<std::pair<ShaderLoc, HandleBindingPair>> textures;

    bool didInit = false;
    bool writeDepth = true;
    bool passCameraPosition = false;
    bool passTime = false;
    bool passSkybox = false;
    u32 skyboxBinding = 4;

    RenderMode renderMode = RenderMode::Opaque;

    void SetFloatDefinition(const std::string& name, float value);
    void SetVectorDefinition(const std::string& name, vector4 value);

    void SetTextureDefinitionHandle(const std::string& propertyName, Handle handle, i32 binding);
    void SetTextureDefinitionRaw(const TextureDefinition& definition);
    void SetTextureData(ShaderLoc uniformLoc, Handle textureHandle, i32 binding);

    // Returns true if the property is defined, false otherwise
    bool ContainsTextureDefinition(const std::string& propertyName) const;

    // Returns true if a new property has been added. False if it already exists
    bool AddTextureDefinitionIfNone(const std::string& propertyName, Handle handle, i32 binding);

    Handle TryFindTextureDefinitionHandle(const char* name) const;
};