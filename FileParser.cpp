#include "FileParser.h"
#include <sstream>
#include <fstream>
#include <stdexcept>
#include <sstream>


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
        if (delimPos == std::string_view::npos) continue;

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




void FileParser::ParseSettings(ProjectSettings& outSettings) {

    {
        auto val = getAs<std::vector<float>>("Ambient_Light_Color");
        if (val.has_value()) { VectorToGLM4(val.value(), outSettings.Ambient_Light_Color); }
    }
    {
        auto val = getAs<std::vector<float>>("Direct_Light_Color");
        if (val.has_value()) { VectorToGLM4(val.value(), outSettings.Direct_Light_Color); }
    }
    {
        auto val = getAs<float>("Ambient_Light_Brightness");
        if (val.has_value()) { outSettings.Ambient_Light_Brightness = val.value(); }
    }
    {
        auto val = getAs<float>("Direct_Light_Intensity");
        if (val.has_value()) { outSettings.Direct_Light_Intensity = val.value(); }
    }
    {
        auto val = getAs<float>("Camera_Move_Speed");
        if (val.has_value()) { outSettings.Camera_Move_Speed = val.value(); }
    }
    {
        auto val = getAs<float>("Camera_Rotation_Speed");
        if (val.has_value()) { outSettings.Camera_Rotation_Speed = val.value(); }
    }
    {
        auto val = getAs<float>("BloomExposure");
        if (val.has_value()) { outSettings.BloomExposure = val.value(); }
    }
    {
        auto val = getAs<float>("BloomThreshold");
        if (val.has_value()) { outSettings.BloomThreshold = val.value(); }
    }
    {
        auto val = getAs<float>("GammaValue");
        if (val.has_value()) { outSettings.GammaValue = val.value(); }
    }
    {
        auto val = getAs<bool>("UseGammaCorrection");
        if (val.has_value()) { outSettings.UseGammaCorrection = val.value(); }
    }
    {
        auto val = getAs<bool>("RenderShadows");
        if (val.has_value()) { outSettings.RenderShadows = val.value(); }
    }
    {
        auto val = getAs<bool>("RenderSkyBox");
        if (val.has_value()) { outSettings.RenderSkyBox = val.value(); }
    }
    {
        auto val = getAs<bool>("PostProcess");
        if (val.has_value()) { outSettings.PostProcess = val.value(); }
    }
    {
        auto val = getAs<bool>("PostProcess_SSR");
        if (val.has_value()) { outSettings.PostProcess_SSR = val.value(); }
    }
    {
        auto val = getAs<bool>("PostProcess_Bloom");
        if (val.has_value()) { outSettings.PostProcess_Bloom = val.value(); }
    }
    {
        auto val = getAs<bool>("PostProcess_DOF");
        if (val.has_value()) { outSettings.PostProcess_DOF = val.value(); }
    }

    {
        auto val = getAs<bool>("PostProcess_SSAO");
        if (val.has_value()) { outSettings.PostProcess_SSAO = val.value(); }
    }
    {
        auto val = getAs<bool>("PostProcess_ToneMapping");
        if (val.has_value()) { outSettings.PostProcess_ToneMapping = val.value(); }
    }
    {
        auto val = getAs<bool>("PostProcess_BW");
        if (val.has_value()) { outSettings.PostProcess_BW = val.value(); }
    }

}