#pragma once
#define GAME_WIND_CONFIG_H

#include "NoiseTypes.h"
struct WindSettings {

    std::vector<TilingWave> waves {};
    i32 size {0};
};