#include "FileParser.h"
#include <sstream>
#include <fstream>
#include <iostream>
#include <algorithm>
#include "Utils.h"
#include "toml.hpp"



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
        std::vector<float> vec;

        std::string_view inner = sv.substr(1, sv.length() - 2);
        std::string innerStr(inner);
        std::ranges::replace(innerStr, ',', ' ');

        std::stringstream ss(innerStr);
        float val;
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
        auto val = getAs<float>("Camera_Move_Speed");
        if (val.has_value()) { outSettings.EditorCamera_Move_Speed = val.value(); }
    }
    {
        auto val = getAs<float>("Camera_Rotation_Speed");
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
        outSettings.GammaValue = table["GammaValue"].value_or<float>(1.0);

        outSettings.ShadowsOn = table["ShadowsOn"].value_or<bool>(true);
        outSettings.SkyboxOn = table["SkyboxOn"].value_or<bool>(true);

        outSettings.Ambient_Light_Brightness = table["Ambient_Light_Brightness"].value_or<bool>(true);
        outSettings.Direct_Light_Intensity = table["Direct_Light_Intensity"].value_or<float>(1.0);
        outSettings.ForceSceneColorOverride = table["ForceSceneColorOverride"].value_or<bool>(false);
        outSettings.Ambient_Light_Color = ReadColorFromToml(table, "Ambient_Light_Color");
        outSettings.Direct_Light_Color = ReadColorFromToml(table, "Direct_Light_Color");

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

bool FileParser::ParseMaterial(const std::string& content, Material& outSettings) {

    return true;
}

bool FileParser::ParseShaderCompileList(const std::string& content, std::vector<FileEntry>& outList) {
    return true;

}


#ifdef Game_TerrainConfig

bool FileParser::ParseTerrainConfig(const std::string& content, TerrainConfig& outConfig) {
    if (content.length() == 0) {
        return false;
    }
    try {
        toml::table table = toml::parse(content);
        outConfig.LODS = table["LODS"].value_or<int>(3);

        outConfig.peakLevel = table["peakLevel"].value_or<float>(1.0f);
        outConfig.elevatedLevel = table["elevatedLevel"].value_or<float>(1.0f);
        outConfig.waterLevel = table["waterLevel"].value_or<float>(1.0f);

        outConfig.octaves = table["octaves"].value_or<int>(4);
        outConfig.persistence = table["persistence"].value_or<float>(1.0f);
        outConfig.seed = table["seed"].value_or<int>(1);
        outConfig.erosionFactor = table["erosionFactor"].value_or<float>(1.0f);
        outConfig.rockSteepness = table["rockSteepness"].value_or<float>(1.0f);

        outConfig.temperatureCold = table["temperatureCold"].value_or<float>(1.0f);
        outConfig.temperatureNormal = table["temperatureNormal"].value_or<float>(1.0f);
        outConfig.temperatureHot = table["temperatureHot"].value_or<float>(1.0f);

        outConfig.moistureDry = table["moistureDry"].value_or<float>(1.0f);
        outConfig.moistureNormal = table["moistureNormal"].value_or<float>(1.0f);
        outConfig.moistureWet = table["moistureWet"].value_or<float>(1.0f);

        const char* tempMapName = "TemperatureMap";
        const char* moistMapName = "MoistureMap";

        if (table.contains(tempMapName)) {
            outConfig.temperatureMapOctaves = table[tempMapName]["temperatureMapOctaves"].value_or<int>(4);
            outConfig.temperatureMapPersistence = table[tempMapName]["temperatureMapPersistence"].value_or<float>(1.0f);
            outConfig.temperatureMapSeed = table[tempMapName]["temperatureMapSeed"].value_or<float>(1.0f);
            // auto vv = ReadVectorFromToml(table, "temperatureOffset");
            // SET_VEC2(outConfig.temperatureOffset, vv.x, vv.y);
        }
        if (table.contains(moistMapName)) {
            outConfig.moistureMapOctaves = table[moistMapName]["moistureMapOctaves"].value_or<int>(4);
            outConfig.moistureMapPersistence = table[moistMapName]["moistureMapPersistence"].value_or<float>(1.0f);
            outConfig.moistureMapSeed = table[moistMapName]["moistureMapSeed"].value_or<float>(1.0f);
            // auto vv = ReadVectorFromToml(table, "moistureOffset");
            // SET_VEC2(outConfig.moistureOffset, vv.x, vv.y);
        }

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


