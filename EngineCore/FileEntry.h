#pragma once
#include <vector>

struct FileEntry {
    std::string name;
    std::string path;
};

struct ShaderEntry {
    std::string name;
    std::string path;
    std::vector<std::string> defines;
};