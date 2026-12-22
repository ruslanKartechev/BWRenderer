#pragma once

#include "MyTypes.h"

struct TilingWave {
    int nx;          // Number of times repeated on X axis
    int ny;          // Number of times repeated on Y axis
    float amplitude;
    float phase;
};

struct WindWave {
    float dirX, dirY;  // Direction
    float frequency;   // Lower frq. = longer waves
    float amplitude;   // Force amplitude
    float phase;       // random starting point (phi param)
};

struct NoiseGrad {
    f64 val;
    f64 dx;
    f64 dy;
};
