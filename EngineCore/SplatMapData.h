#pragma once
#include "MyTypes.h"
#include <vector>

struct SplatMapData {
    i32 sizeX;
    i32 sizeY;
    /// How many 'channels' are used to denote different weights
    /// Defaults to 4
    i32 stride = 4;

    /// Array of bytes containing weights
    std::vector<u8> data = {};

    bool isGenerated;

    void Clear() {
        if (!data.empty()) {
            data.clear();
            isGenerated = false;
        }
    }
};

