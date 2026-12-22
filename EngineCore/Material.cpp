#include "Material.h"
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


void Material::SetTextureDefinitionHandle(const std::string& propertyName, Handle handle, i32 binding) {
    for (auto& pair : textureHandleDefinition) {
        if (propertyName == pair.first) {
            pair.second = HandleBindingPair(handle, binding);
            return;
        }
    }
    textureHandleDefinition.emplace_back(propertyName, HandleBindingPair{handle, binding});
}


void Material::SetTextureDefinitionRaw(const TextureDefinition& definition) {
    for (auto& def : textureRawDefinitions) {
        if (def.propertyName.compare(definition.propertyName) == 0) {
            def.Copy(definition);
            return;
        }
    }
    textureRawDefinitions.emplace_back((definition));
}


void Material::SetTextureData(ShaderLoc uniformLoc, Handle textureHandle, i32 binding) {
    auto& data = textures.emplace_back();
    data.first = uniformLoc;
    data.second.assetHandle = textureHandle;
    data.second.binding = binding;
}


bool Material::ContainsTextureDefinition(const std::string& propertyName) const {
    for (const auto& pair : textureHandleDefinition) {
        if (propertyName == pair.first) {
            return true;
        }
    }
    return false;
}

bool Material::AddTextureDefinitionIfNone(const std::string& propertyName, Handle handle, i32 binding) {
    for (const auto& pair : textureHandleDefinition) {
        if (propertyName == pair.first) {
            return false;
        }
    }
    // std::cout << "[material] added new prop-name " << propertyName<<"  ("<<handle.index<<"  "<< handle.generation<<")"<< std::endl;
    textureHandleDefinition.emplace_back(propertyName, HandleBindingPair{handle, binding});
    return true;
}

Handle Material::TryFindTextureDefinitionHandle(const char* name) const {
    for (const auto& pair : textureHandleDefinition) {
        if (name == pair.first) {
            return pair.second.assetHandle;
        }
    }
    return Handle(0,0);
}
