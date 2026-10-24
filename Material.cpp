#include "Material.h"
#include <algorithm>
#include <iostream>

void Material::SetFloatDefinition(const std::string& name, float value) {
    for (auto& pair : floatsDefinitions) {
        if (name.compare(pair.first) == 0) {
            pair.second = value;
            return;
        }
    }
    floatsDefinitions.emplace_back(name, value);
}

void Material::SetVectorDefinition(const std::string& name, vector4 value) {
    for (auto& pair : vectorsDefinitions) {
        if (name.compare(pair.first) == 0) {
            pair.second = value;
            return;
        }
    }
    vectorsDefinitions.emplace_back(name, value);
}


void Material::SetTextureDefinition(const std::string& propertyName, Handle handle, i32 binding) {
    for (auto& pair : texturesDefinitions) {
        if (propertyName.compare(pair.first) == 0) {
            pair.second = NameBindingPair(handle, binding);
            return;
        }
    }
    texturesDefinitions.emplace_back(propertyName, NameBindingPair{handle, binding});
}



void Material::SetTextureData(ShaderUniformLocation uniformLoc, Handle textureHandle, i32 layoutIndex) {
    auto& data = textures.emplace_back();
    data.first = uniformLoc;
    data.second.texHandle = textureHandle;
    data.second.layoutIndex = layoutIndex;
}

