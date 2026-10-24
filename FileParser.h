#pragma once
#include "ProjectSettings.h"
#include "MyTypes.h"
#include <iostream>

#include <string>
#include <string_view>
#include <vector>
#include <variant>
#include <unordered_map>
#include <algorithm>
#include "FileEntry.h"

using ParseValue = std::variant<bool, int, float, std::vector<float>, std::string>;

template<class... Ts>
struct overloaded : Ts... {using Ts::operator()...;};



class FileParser {
public:
    bool ParseFileKeyValue(const std::string& filepath);

    bool ParseFileList(std::vector<FileEntry>& outList, const std::string& filepath);

    std::optional<ParseValue> get(const std::string& key) const;

    const std::unordered_map<std::string, ParseValue>& getAllTokens() const {
        return tokens;
    }

    static std::string_view CleanString(std::string_view s);

    static void VectorToGLM2(std::vector<f32> vec, vec2 outVec);

    static void VectorToGLM3(std::vector<f32> vec, vec3 outVec);

    static void VectorToGLM4(std::vector<f32> vec, vec4 outVec);

    void ParseSettings(ProjectSettings& outSettings);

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


};