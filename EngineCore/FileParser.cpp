#include "FileParser.h"
#include <sstream>
#include <fstream>
#include <iostream>
#include <algorithm>
#include "Utils.h"
#include "toml.hpp"
#include "TerrainHeightData.h"


void FileParser::VectorToGLM2(std::vector<f32> vec, vec2 outVec) {
    for (i32 i = 0; i < vec.size() && i < 2; i++) {
        outVec[i] = vec[i];
    }
}

void FileParser::VectorToGLM3(std::vector<f32> vec, vec3 outVec) {
    for (i32 i = 0; i < vec.size() && i < 3; i++) {
        outVec[i] = vec[i];
    }
}

void FileParser::VectorToGLM4(std::vector<f32> vec, vec4 outVec) {
    for (i32 i = 0; i < vec.size() && i < 4; i++) {
        outVec[i] = vec[i];
    }
}


std::string_view FileParser::CleanString(std::string_view s) {
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string_view::npos) return "";
    auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}



bool FileParser::ParseFileKeyValue(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open())
        return false;

    std::string line;
    while (std::getline(file, line)) {
        std::string_view sv = CleanString(line);
        if (sv.empty() || sv.starts_with('#') || sv.starts_with("//")) {
            continue;
        }

        auto commentPos = sv.find("//");
        if (commentPos != std::string_view::npos) {
            sv = CleanString(sv.substr(0, commentPos));
        }

        auto hashPos = sv.find('#');
        if (hashPos != std::string_view::npos) {
            sv = CleanString(sv.substr(0, hashPos));
        }

        auto delimPos = sv.find('=');
        if (delimPos == std::string_view::npos)
            continue;

        std::string_view key = CleanString(sv.substr(0, delimPos));
        std::string_view valueStr = CleanString(sv.substr(delimPos + 1));

        tokens[std::string(key)] = ParseValue(valueStr);
    }
    return true;
}


bool FileParser::ParseFileList(std::vector<FileEntry>& outList, const std::string& filePath)
{
    if (!ParseFileKeyValue(filePath)) {
        return false;
    }
    for (auto& token : tokens) {
        if (const std::string* str = std::get_if<std::string>(&token.second)) {
            outList.push_back(FileEntry {token.first, *str});
        }
    }
    return true;
}



std::optional<ParseValue> FileParser::get(const std::string& key) const {
    if (auto it = tokens.find(key); it != tokens.end()) {
        return it->second;
    }
    return std::nullopt;
}

ParseValue FileParser::ParseValue(std::string_view sv) {
    if (sv == "true" || sv == "True") return true;
    if (sv == "false" || sv == "False") return false;

    if (sv.starts_with('"') && sv.ends_with('"')) {
        return std::string(sv.substr(1, sv.length() - 2));
    }

    if ((sv.starts_with('[') && sv.ends_with(']')) ||
        (sv.starts_with('(') && sv.ends_with(')'))) {
        std::vector<f32> vec;

        std::string_view inner = sv.substr(1, sv.length() - 2);
        std::string innerStr(inner);
        std::ranges::replace(innerStr, ',', ' ');

        std::stringstream ss(innerStr);
        f32 val;
        while (ss >> val) {
            vec.push_back(val);
        }

        return vec;
    }

    try {
        std::string s(sv);
        std::size_t pos;

        if (sv.find('.') != std::string_view::npos || sv.ends_with('f')) {
            return std::stof(s, &pos);
        } else {
            return std::stoi(s, &pos);
        }
    } catch (...) {
        return std::string(sv);
    }
}




void FileParser::ParseSettings(ProjectSettings& outSettings)
{
    {
        auto val = getAs<f32>("Camera_Move_Speed");
        if (val.has_value()) { outSettings.EditorCamera_Move_Speed = val.value(); }
    }
    {
        auto val = getAs<f32>("Camera_Rotation_Speed");
        if (val.has_value()) { outSettings.EditorCamera_Rotation_Speed = val.value(); }
    }
}



bool FileParser::ReadFileContent(const std::string& path, std::string& outContent) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }
    outContent.reserve(1024);
    std::string line;
    while (std::getline(file, line)) {
        std::string_view sv = CleanString(line);
        if (sv.empty()) {
            continue;
        }
        outContent.append(sv);
        outContent.append("\n");
    }
    return true;
}


bool FileParser::ParseSettings(const std::string& content, ProjectSettings& outSettings) {
    if (content.length() == 0) {
        return false;
    }
    try {
        toml::table table = toml::parse(content);
        if (table.contains("EditorCamera")) {
            outSettings.EditorCamera_Move_Speed = table["EditorCamera"]["Move_Speed"].value_or<f32>(1.0);
            outSettings.EditorCamera_Rotation_Speed = table["EditorCamera"]["Rotation_Speed"].value_or<f32>(1.0);
            outSettings.EditorCamera_FOV = table["EditorCamera"]["FOV"].value_or<i32>(60);
        }
        if (table.contains("Window")) {
            outSettings.Window_Fullscreen = table["Window"]["Fullscreen"].value_or<bool>(false);
            outSettings.Window_StartWidth = table["Window"]["StartWidth"].value_or<f32>(256);
            outSettings.Window_StartHeight = table["Window"]["StartHeight"].value_or<i32>(256);
        }
    }
    catch (const toml::parse_error& err)
    {
        std::cerr << err << std::endl;
        return false;
    }
    return true;
}


bool FileParser::ParseGraphicsSettings(const std::string& content, GraphicsSettings& outSettings) {

    if (content.length() == 0) {
        return false;
    }
    try {
        toml::table table = toml::parse(content);

        outSettings.GammaCorrectionOn = table["GammaCorrectionOn"].value_or<bool>(true);
        outSettings.GammaValue = table["GammaValue"].value_or<f32>(1.0);

        outSettings.ShadowsOn = table["ShadowsOn"].value_or<bool>(true);
        outSettings.SkyboxOn = table["SkyboxOn"].value_or<bool>(true);

        outSettings.ForceSceneColorOverride = table["ForceSceneColorOverride"].value_or<bool>(false);
        outSettings.Direct_Light_Color = ReadVectorFromToml(table, "Direct_Light_Color");
        outSettings.Ambient_Light_Color = ReadVectorFromToml(table, "Ambient_Light_Color");

        if (table.contains("PostProcess")) {
            outSettings.PostProcess_On = table["PostProcess"]["On"].value_or<bool>(false);
            outSettings.PostProcess_SSR = table["PostProcess"]["SSR"].value_or<bool>(false);
            outSettings.PostProcess_Bloom = table["PostProcess"]["Bloom"].value_or<bool>(false);
            outSettings.PostProcess_DOF = table["PostProcess"]["DOF"].value_or<bool>(false);
            outSettings.PostProcess_SSAO = table["PostProcess"]["SSAO"].value_or<bool>(false);
            outSettings.PostProcess_ToneMapping = table["PostProcess"]["ToneMapping"].value_or<bool>(false);
            outSettings.PostProcess_BW = table["PostProcess"]["BW"].value_or<bool>(false);
        }

    }
    catch (const toml::parse_error& err)
    {
        std::cerr << err << std::endl;
        return false;
    }
    return true;
}



bool FileParser::ParseShaderCompileList(const std::string& content, std::vector<ShaderEntry>& outList) {
    if (content.empty()) {
        return false;
    }

    try {
        toml::table root = toml::parse(content);
        outList.clear();
        outList.reserve(root.size());

        for (auto&& [key, val] : root) {
            const toml::table* tbl = val.as_table();
            if (tbl == nullptr) {
                continue;
            }

            ShaderEntry entry;
            entry.name = (*tbl)["name"].value_or(std::string{});
            if (entry.name.empty()) {
                entry.name = std::string(key.str());
            }


            entry.path = (*tbl)["path"].value_or(std::string{});
            if (entry.path.empty()) {
                std::cerr << "[FileParser] Shader entry '" << entry.name << "' is missing a path." << std::endl;
                continue;
            }

            if (const toml::array* definesArr = (*tbl)["defines"].as_array()) {
                entry.defines.reserve(definesArr->size());
                for (const auto& defNode : *definesArr) {
                    if (auto defStr = defNode.value<std::string>()) {
                        std::string_view cleaned = CleanString(*defStr);
                        if (!cleaned.empty()) {
                            entry.defines.emplace_back(cleaned);
                        }
                    }
                }
            }

            outList.emplace_back(std::move(entry));
        }
    }
    catch (const toml::parse_error& err) {
        std::cerr << "[FileParser] ShadersList parse error: " << err << std::endl;
        return false;
    }

    return true;
}


bool FileParser::ParseMaterial(const std::string& content, Material& mat) {
    if (content.empty()) {
        return false;
    }
    try {
        toml::table root = toml::parse(content);
        // 1. Main properties
        if (root.contains("Shader"))
            mat.shaderName = root["Shader"].value_or(std::string{});
        if (root.contains("WriteDepth"))
            mat.writeDepth = root["WriteDepth"].value_or(true);
        if (root.contains("PassTime"))
            mat.passTime = root["PassTime"].value_or(false);
        if (root.contains("PassCameraPosition"))
            mat.passCameraPosition = root["PassCameraPosition"].value_or(false);
        if (root.contains("RenderMode")) {
            mat.renderMode = static_cast<RenderMode>(root["RenderMode"].value_or(0));
        }

        if (root.contains("passSkybox")) {
            mat.passSkybox = static_cast<bool>(root["passSkybox"].value_or(false));
        }
        if (root.contains("skyboxBinding")) {
            mat.skyboxBinding = static_cast<i32>(root["skyboxBinding"].value_or(-1));
        }

        // 2. Floats
        if (auto* floats = root["Floats"].as_table()) {
            for (auto&& [key, val] : *floats) {
                if (auto f = val.value<f32>()) {
                    mat.SetFloatDefinition(std::string(key.str()), *f);
                }
            }
        }
        // 3. Vectors
        if (auto* vectors = root["Vectors"].as_table()) {
            for (auto&& [key, val] : *vectors) {
                if (auto* arr = val.as_array()) {
                    const vector4 vec = ReadTomlVector(arr);
                    mat.SetVectorDefinition(std::string(key.str()), vec);
                }
            }
        }

        // 4. Textures
        if (auto* textures = root["Textures"].as_table()) {
            for (auto&& [key, val] : *textures) {
                if (auto* tex = val.as_table()) {
                    std::string uniformName = std::string(key.str());
                    std::string path = (*tex)["name"].value_or(std::string{});
                    i32 binding = (*tex)["binding"].value_or(0);

                    i32 format = Texture::TEX_FORMAT_SRGB8_A8;
                    if (tex->contains("format"))
                    {
                        if ((*tex)["format"].is_string())
                        {
                            format = Texture::StringToFormat((*tex)["format"].as_string()->value_or(""));
                        }
                        else if ((*tex)["format"].is_integer())
                        {
                            format  = (*tex)["format"].value_or(Texture::TEX_FORMAT_SRGB8_A8);
                        }
                    }

                    // Tiling (x, y) and offset (z, w)
                    vector4 tilingOffset { 1.0f, 1.0f, 0.0f, 0.0f };
                    if (auto* tiling = (*tex)["tiling"].as_array()) {
                        if (tiling->size() > 0) tilingOffset.x = (*tiling)[0].value_or(1.0f);
                        if (tiling->size() > 1) tilingOffset.y = (*tiling)[1].value_or(1.0f);
                    }
                    if (auto* offset = (*tex)["offset"].as_array()) {
                        if (offset->size() > 0) tilingOffset.z = (*offset)[0].value_or(0.0f);
                        if (offset->size() > 1) tilingOffset.w = (*offset)[1].value_or(0.0f);
                    }
                    mat.SetTextureDefinitionRaw(TextureDefinition(uniformName, path, binding, format));
                    mat.SetVectorDefinition(uniformName + "_ST", tilingOffset);
                }
            }
        }


        // 4. TextureArray
        if (auto* texArrays = root["TextureArrays"].as_table()) {
            for (auto&& [key, val] : *texArrays) {
                if (auto* tex = val.as_table()) {
                    std::string uniformName = std::string(key.str());
                    i32 binding = (*tex)["binding"].value_or(0);
                    i32 format = (*tex)["format"].value_or(Texture::TEX_FORMAT_SRGB8_A8);

                    vector4 tilingOffset { 1.0f, 1.0f, 0.0f, 0.0f };
                    if (auto* tiling = (*tex)["tiling"].as_array()) {
                        if (tiling->size() > 0) tilingOffset.x = (*tiling)[0].value_or(1.0f);
                        if (tiling->size() > 1) tilingOffset.y = (*tiling)[1].value_or(1.0f);
                    }
                    if (auto* offset = (*tex)["offset"].as_array()) {
                        if (offset->size() > 0) tilingOffset.z = (*offset)[0].value_or(0.0f);
                        if (offset->size() > 1) tilingOffset.w = (*offset)[1].value_or(0.0f);
                    }
                    mat.SetVectorDefinition(uniformName + "_ST", tilingOffset);

                    std::vector<std::string> paths {};
                    auto textures = (*tex)["textures"].as_array();
                    if (!!textures) {
                        paths.reserve(textures->size());
                        for (auto& t : *textures) {
                            if (!t.is_string()) {
                                continue;
                            }
                            std::string fileName = t.as_string()->value_or("");
                            if (fileName.empty() == false) {
                                paths.emplace_back(fileName);
                            }
                            else {
                                std::cerr<<"[parser] empty filename inside texture array!" <<std::endl;
                            }
                        }
                    }
                    else {
                        std::cerr << "FAILED TO PARSE TEXTURES !!!" << std::endl;
                        continue;
                    }

                    mat.SetTextureDefinitionRaw(TextureDefinition(uniformName, paths, binding, format));
                }
            }
        }

    }
    catch (const toml::parse_error& err)
    {
        std::cerr << err << std::endl;
        return false;
    }
    return true;
}




#ifdef GAME_GAMEVEGETATIONCONFIG_H
bool FileParser::ParseVegetationConfig(const std::string& content, GameVegetationConfig& outConfig) {
  if (content.empty()) {
        return false;
    }
    try {
        toml::table table = toml::parse(content);
        outConfig.grassDensity = table["grassDensity"].value_or<i32>(1);
        outConfig.clusteringPullStr = table["clusteringPullStr"].value_or<f32>(0.0);
        outConfig.clusteringVoronoiFreq = table["clusteringVoronoiFreq"].value_or<f32>(0.0);
        outConfig.placementGridJitter = table["placementGridJitter"].value_or<f32>(0.0);
        outConfig.grassCullingRadius = table["grassCullingRadius"].value_or<f32>(0.0);

    }
    catch (const toml::parse_error& err)
    {
        std::cerr << err << std::endl;
        return false;
    }
    return true;
}
#endif

static void ParseNoiseLayers(toml::table& table, const char* fieldName, std::vector<TilingWave>& layers) {
    if (table.contains(fieldName)) {
        layers.clear();
        auto& array = *table[fieldName].as_array();
        layers.reserve(array.size());
        for (auto& entry : array) {
            auto& vec = *entry.as_array();
            switch (vec.size()) {
                default:
                    layers.emplace_back( 0.0, 0.0, 0.0, 0.0);
                    break;
                case 1:
                    layers.emplace_back( vec[0].value_or<float>(0.0), 0.0, 0.0, 0.0);
                    break;
                case 2:
                    layers.emplace_back( vec[0].value_or<float>(0.0), vec[1].value_or<float>(0.0), 0.0, 0.0);
                    break;
                case 3:
                    layers.emplace_back( vec[0].value_or<float>(0.0), vec[1].value_or<float>(0.0), vec[2].value_or<float>(0.0), 0.0);
                    break;
                case 4:
                    layers.emplace_back(
                        static_cast<i32>(  vec[0].value_or<float>(0.0)  ),
                        static_cast<i32>(  vec[1].value_or<float>(0.0)  ),
                        vec[2].value_or<float>(0.0),
                        vec[3].value_or<float>(0.0));
                    break;

            }

        }
    }
}

static void ParseNoiseLayers(toml::table& table, const char* fieldName, std::vector<NoiseLayer>& layers) {
    if (table.contains(fieldName)) {
        layers.clear();
        auto& array = *table[fieldName].as_array();
        layers.reserve(array.size());
        for (auto& entry : array) {
            auto& vec = *entry.as_array();
            layers.emplace_back(
                vec[0].value_or<float>(0.0),
                vec[1].value_or<float>(0.0),
                vec[2].value_or<float>(0.0));
        }
    }
}

#ifdef GAME_TERRAIN_CONFIG_H
bool FileParser::ParseTerrainConfig(const std::string& content, TerrainConfig& outConfig) {
    if (content.empty()) {
        return false;
    }
    try {
        toml::table table = toml::parse(content);
        outConfig.LODS = table["LODS"].value_or<int>(3);
        outConfig.EROSION_PLAINS_MIN = table["EROSION_PLAINS_MIN"].value_or<f32>(1.0f);

        outConfig.heightScale = table["heightScale"].value_or<f32>(1.0f);

        outConfig.peakLevel = table["peakLevel"].value_or<f32>(1.0f);
        outConfig.elevatedLevel = table["elevatedLevel"].value_or<f32>(1.0f);
        outConfig.waterLevel = table["waterLevel"].value_or<f32>(1.0f);

        outConfig.octaves = table["octaves"].value_or<int>(4);
        outConfig.persistence = table["persistence"].value_or<f32>(1.0f);
        outConfig.seed = table["seed"].value_or<int>(1);
        outConfig.erosionFactor = table["erosionFactor"].value_or<f32>(1.0f);
        outConfig.rockSteepness = table["rockSteepness"].value_or<f32>(1.0f);

        outConfig.temperatureCold = table["temperatureCold"].value_or<f32>(1.0f);
        outConfig.temperatureNormal = table["temperatureNormal"].value_or<f32>(1.0f);
        outConfig.temperatureHot = table["temperatureHot"].value_or<f32>(1.0f);

        outConfig.moistureDry = table["moistureDry"].value_or<f32>(1.0f);
        outConfig.moistureNormal = table["moistureNormal"].value_or<f32>(1.0f);
        outConfig.moistureWet = table["moistureWet"].value_or<f32>(1.0f);

        outConfig.dirty = table["dirty"].value_or<bool>(false);
        outConfig.fixTerrain = table["fixTerrain"].value_or<bool>(false);
        outConfig.fixTexture = table["fixTexture"].value_or<bool>(false);

        outConfig.TEMP_SEED_OFFSET = table["TEMP_SEED_OFFSET"].value_or<i32>(1.0f);
        outConfig.MOISTURE_SEED_OFFSET = table["MOISTURE_SEED_OFFSET"].value_or<i32>(1.0f);

        outConfig.TEMP_MIN_CELSIUS = table["TEMP_MIN_CELSIUS"].value_or<f32>(1.0f);
        outConfig.TEMP_MAX_CELSIUS = table["TEMP_MAX_CELSIUS"].value_or<f32>(1.0f);
        outConfig.ALTITUDE_COOLING_C = table["ALTITUDE_COOLING_C"].value_or<f32>(1.0f);
        outConfig.SMOOTH_NOISE_GAIN = table["SMOOTH_NOISE_GAIN"].value_or<f32>(1.0f);
        outConfig.WATER_LEVEL_NORM = table["WATER_LEVEL_NORM"].value_or<f32>(1.0f);
        outConfig.RIVER_BED_HEIGHT = table["RIVER_BED_HEIGHT"].value_or<f32>(1.0f);
        outConfig.RIVER_HALF_WIDTH = table["RIVER_HALF_WIDTH"].value_or<f32>(1.0f);
        outConfig.RIVER_BANK_WIDTH = table["RIVER_BANK_WIDTH"].value_or<f32>(1.0f);
        outConfig.RIVER_WARP_FREQ = table["RIVER_WARP_FREQ"].value_or<f32>(1.0f);
        outConfig.RIVER_WARP_STRENGTH = table["RIVER_WARP_STRENGTH"].value_or<f32>(1.0f);
        outConfig.MAX_MOUNTAIN_BOOST = table["MAX_MOUNTAIN_BOOST"].value_or<f32>(1.0f);
        outConfig.PLAINS_DETAIL_AMP = table["PLAINS_DETAIL_AMP"].value_or<f32>(1.0f);
        outConfig.RIVER_BIOME_THRESHOLD = table["RIVER_BIOME_THRESHOLD"].value_or<f32>(1.0f);
        outConfig.SHORE_HEIGHT_MARGIN_NORM = table["SHORE_HEIGHT_MARGIN_NORM"].value_or<f32>(1.0f);
        outConfig.EROSION_MOUNTAIN_MAX = table["EROSION_MOUNTAIN_MAX"].value_or<f32>(1.0f);
        outConfig.EROSION_PLAINS_MIN = table["EROSION_PLAINS_MIN"].value_or<f32>(1.0f);


        ParseNoiseLayers(table, "terrainHeightNoiseLayers", outConfig.terrainHeightNoiseLayers);
        ParseNoiseLayers(table, "temperatureNoiseLayers", outConfig.temperatureNoiseLayers);
        ParseNoiseLayers(table, "moistureNoiseLayers", outConfig.moistureNoiseLayers);
    }
    catch (const toml::parse_error& err)
    {
        std::cerr << err << std::endl;
        return false;
    }
    return true;
}
#endif


#ifdef GAME_WIND_CONFIG_H
bool FileParser::ParseWindConfig(const std::string& content, WindSettings& outConfig) {
    if (content.empty()) {
        return false;
    }
    try {
        toml::table table = toml::parse(content);
        outConfig.size = table["textureSize"].value_or<i32>(0);
        ParseNoiseLayers(table, "waves", outConfig.waves);


    }
    catch (const toml::parse_error& err)
    {
        std::cerr << err << std::endl;
        return false;
    }
    return true;
}
#endif



vector4Int FileParser::ReadVectorIntFromToml(toml::table& table, const char* name) {
    vector4Int output {};
    if (!table.contains(name)) {
        return output;
    }
    auto numbers = table[name];
    if (!!numbers) {
        if (numbers[0].is_integer()) {
            toml::array* array = numbers.as_array();
            imax size = array->size();
            if (size > 0) output.x = (*array)[0].value_or(0);
            if (size > 1) output.y = (*array)[1].value_or(0);
            if (size > 2) output.z = (*array)[2].value_or(0);
            if (size > 3) output.w = (*array)[3].value_or(0);
        }
    }
    return output;
}




vector4 FileParser::ReadTomlVector(toml::array* array) {
    vector4 output {};
    imax size = array->size();
    if (array[0].is_integer()) {
        if (size > 0) output.x = (*array)[0].value_or(0);
        if (size > 1) output.y = (*array)[1].value_or(0);
        if (size > 2) output.z = (*array)[2].value_or(0);
        if (size > 3) output.w = (*array)[3].value_or(0);
    }
    else {
        if (size > 0) output.x = (*array)[0].value_or(0.0f);
        if (size > 1) output.y = (*array)[1].value_or(0.0f);
        if (size > 2) output.z = (*array)[2].value_or(0.0f);
        if (size > 3) output.w = (*array)[3].value_or(0.0f);
    }
    return output;
}


vector4 FileParser::ReadVectorFromToml(toml::table& table, const char* name) {
    vector4 output {};
    if (!table.contains(name)) {
        return output;
    }
    auto numbers = table[name];
    if (!!numbers) {
        toml::array* array = numbers.as_array();
        imax size = array->size();
        if (size > 0) output.x = (*array)[0].value_or(0.0f);
        if (size > 1) output.y = (*array)[1].value_or(0.0f);
        if (size > 2) output.z = (*array)[2].value_or(0.0f);
        if (size > 3) output.w = (*array)[3].value_or(0.0f);
    }
    return output;
}




vector4 FileParser::ReadColorFromToml(toml::table& table, const char* name) {
    vector4Int output = ReadVectorIntFromToml(table, name);
    return IntVectorToColor(output);
}


