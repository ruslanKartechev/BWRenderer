#include "Utils.h"
#include <algorithm>
#include <filesystem>

f32 SmoothStep(f32 edge0, f32 edge1, f32 x) {
    f32 t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}


int TrueMod(int coord, int size) {
    int shiftedValue = coord + (size / 2);
    return (shiftedValue % size + size) % size;
}

bool iequals(std::string_view a, std::string_view b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(),
        [](unsigned char c1, unsigned char c2) {
            return std::tolower(c1) == std::tolower(c2);
        });
}

std::string wchar_to_string(const wchar_t* wide_str) {
    // if (!wide_c_str)
    //     return "";
    // size_t converted_chars = 0;
    // size_t err  = wcstombs_s(&converted_chars, nullptr, wide_c_str, 0);
    // if (err != 0 || converted_chars == 0) {
    //     return ""; // Failed to convert ..
    // }
    // std::string result(converted_chars-1, '\0');
    // err = wcstombs_s(&converted_chars, &result[0], converted_chars, wide_c_str, _TRUNCATE);
    // if (err != 0) {
    //     return ""; // Conversion failed
    // }
    // return result;
    return std::filesystem::path(wide_str).string();
}

vector4 HexStrToRGBA(std::string hex) {
    if (!hex.empty() && hex[0] == '#') {
        hex.erase(0, 1);
    }
    if (hex.length() == 3) {
        hex = {hex[0], hex[0], hex[1], hex[1], hex[2], hex[2]};
    }
    if (hex.length() == 8) {

        float r = (float)std::stoi(hex.substr(0, 2), nullptr, 16) / 255.0f;
        float g = (float)std::stoi(hex.substr(2, 2), nullptr, 16) / 255.0f;
        float b = (float)std::stoi(hex.substr(4, 2), nullptr, 16) / 255.0f;
        float a = (float)std::stoi(hex.substr(6, 2), nullptr, 16) / 255.0f;
        return vector4{r, g, b, a};
    }
    else if (hex.length() == 6) {

        float r = (float)std::stoi(hex.substr(0, 2), nullptr, 16) / 255.0f;
        float g = (float)std::stoi(hex.substr(2, 2), nullptr, 16) / 255.0f;
        float b = (float)std::stoi(hex.substr(4, 2), nullptr, 16) / 255.0f;
        return vector4{r, g, b, 1.0};
    }
    throw std::invalid_argument("Invalid hex color format");

}


vector4 IntVectorToColor(vector4Int vec) {
    return vector4((float)vec.x / 255.0f, (float)vec.y / 255.0f, (float)vec.z / 255.0f, (float)vec.w / 255.0f);
}


vector4 VectorToNormalizedColor(vector4 vec) {
    return vector4(vec.x / 255.0f, vec.y / 255.0f, vec.z / 255.0f, vec.w / 255.0f);
}


void CopyVector4IntoGLM4(const vector4& vecSrc, vec4 vecDest) {
    vecDest[0] = vecSrc.x;
    vecDest[1] = vecSrc.y;
    vecDest[2] = vecSrc.z;
    vecDest[3] = vecSrc.w;
}

void CopyVector4IntoGLM3(const vector4& vecSrc, vec3 vecDest) {
    vecDest[0] = vecSrc.x;
    vecDest[1] = vecSrc.y;
    vecDest[2] = vecSrc.z;
}

void CopyVector4IntoGLM2(const vector4& vecSrc, vec2 vecDest) {
    vecDest[0] = vecSrc.x;
    vecDest[1] = vecSrc.y;
}







