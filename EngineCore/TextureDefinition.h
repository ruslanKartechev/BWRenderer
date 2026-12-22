#pragma once
#include "Texture.h"
#include <filesystem>

struct TextureDefinition {
    std::string propertyName {};
    std::filesystem::path path {};
    std::vector<std::filesystem::path> arrayPaths {};

    i32 binding {0};
    i32 format;


    TextureDefinition(const std::string& name, const std::string& path, i32 binding) {
        this->propertyName = std::string(name);
        this->path = std::filesystem::path(path);
        this->binding = binding;
        format = Texture::TEX_FORMAT_SRGB8_A8;
    }

    TextureDefinition(const std::string& name, const std::string& path, i32 binding, i32 textureFormat) {
        this->propertyName = std::string(name);
        this->path = std::filesystem::path(path);
        this->binding = binding;
        arrayPaths = {};
        format = textureFormat;
    }

    TextureDefinition(const std::string& name, const std::vector<std::string>& paths, i32 binding, i32 textureFormat) {
        this->propertyName = name;
        arrayPaths.reserve(paths.size());
        for (const auto& str : paths) {
            arrayPaths.emplace_back(str);
        }

        this->binding = binding;
        format = textureFormat;
    }

    TextureDefinition(const TextureDefinition& other) {
        this->propertyName = std::string(other.propertyName);
        this->path = std::filesystem::path(other.path);
        arrayPaths = std::vector(other.arrayPaths);
        this->binding = other.binding;
        format = other.format;
    }

    void Copy(const TextureDefinition& other) {
        path = std::filesystem::path(other.path);
        arrayPaths = std::vector(other.arrayPaths);
        binding = other.binding;
        format = other.format;
    }
};
