#pragma once
#include "ProjectSettings.h"
#include <string>
#include <string_view>
#include <vector>
#include <variant>
#include <unordered_map>
#include "GraphicsSettings.h"
#include "FileEntry.h"
#include "MyTypes.h"
#include "Material.h"
#include "toml.hpp"
#include "TerrainConfig.h"
#include "GameVegetationConfig.h"
#include "WindSettings.h"

struct GameVegetationConfig;
using ParseValue = std::variant<bool, int, float, std::vector<float>, std::string>;

template<class... Ts>
struct overloaded : Ts... {using Ts::operator()...;};



class FileParser {
public:

    //region TODO: REMOVE the old custom settings key-valye parser
    void ParseSettings(ProjectSettings& outSettings);
    bool ParseFileKeyValue(const std::string& filepath);
    bool ParseFileList(std::vector<FileEntry>& outList, const std::string& filepath);
    //endregion


//region Utility
    static std::string_view CleanString(std::string_view s);

    static void VectorToGLM2(std::vector<f32> vec, vec2 outVec);

    static void VectorToGLM3(std::vector<f32> vec, vec3 outVec);

    static void VectorToGLM4(std::vector<f32> vec, vec4 outVec);
//endregion


    /// Reads the file at given path and copies the content into the given 'outContent' string
    static bool ReadFileContent(const std::string& path, std::string& outContent);


    static bool ParseSettings(const std::string& content, ProjectSettings& outSettings);
    static bool ParseGraphicsSettings(const std::string& content, GraphicsSettings& outSettings);

    static bool ParseShaderCompileList(const std::string& content, std::vector<ShaderEntry>& outList);
    static bool ParseMaterial(const std::string& content, Material& material);

#ifdef GAME_TERRAIN_CONFIG_H
    static bool ParseTerrainConfig(const std::string& content, TerrainConfig& outConfig);
#endif

#ifdef GAME_GAMEVEGETATIONCONFIG_H
    static bool ParseVegetationConfig(const std::string& content, GameVegetationConfig& outConfig);
#endif

#ifdef GAME_WIND_CONFIG_H
    static bool ParseWindConfig(const std::string& content, WindSettings& outConfig);
#endif

    static vector4Int ReadVectorIntFromToml(toml::table& table, const char* name);
    static vector4 ReadVectorFromToml(toml::table& table, const char* name);
    static vector4 ReadColorFromToml(toml::table& table, const char* name);


    std::optional<ParseValue> get(const std::string& key) const;

    const std::unordered_map<std::string, ParseValue>& getAllTokens() const {
        return tokens;
    }

    template<typename T>
    std::optional<T> getAs(const std::string& key) const {
        auto it = tokens.find(key);
        if (it != tokens.end()) {
            if (const T* val = std::get_if<T>(&(it -> second))) {
                return *val;
            }
        }
        return std::nullopt;
    }

private:
    std::unordered_map<std::string, ParseValue> tokens;

    static ParseValue ParseValue(std::string_view sv);
    static vector4 ReadTomlVector(toml::array* array);

};