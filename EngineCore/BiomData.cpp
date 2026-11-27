//
// Created by user on 9/21/2026.
//

#include "BiomData.h"
#include "Utils.h"


f32 BiomData::GetMoisture(i32 x, i32 y) {
    i32 bufferY = TrueMod(y, sizeY);
    i32 bufferX = bufferY * sizeX + TrueMod(x, sizeX);
    return moisture[bufferX];
}

void BiomData::SetMoisture(i32 x, i32 y, f32 val) {
    i32 bufferY = TrueMod(y, sizeY);
    i32 bufferX = bufferY * sizeX + TrueMod(x, sizeX);
    moisture[bufferX] = val;
}


f32 BiomData::GetTemperature(i32 x, i32 y) {
    i32 bufferY = TrueMod(y, sizeY);
    i32 bufferX = bufferY * sizeX + TrueMod(x, sizeX);
    return temperature[bufferX];
}

void BiomData::SetTemperature(i32 x, i32 y, f32 val) {
    i32 bufferY = TrueMod(y, sizeY);
    i32 bufferX = bufferY * sizeX + TrueMod(x, sizeX);
    temperature[bufferX] = val;
}


i16 BiomData::GetBiomType(i32 x, i32 y) {
    i32 bufferY = TrueMod(y, sizeY);
    i32 bufferX = bufferY * sizeX + TrueMod(x, sizeX);
    return biomMap[bufferX];
}

void BiomData::OverrideBiom(i32 x, i32 y, i16 biom) {
    i32 bufferY = TrueMod(y, sizeY);
    i32 bufferX = bufferY * sizeX + TrueMod(x, sizeX);
    biomMap[bufferX] = biom;
}


bool BiomData::FreeData() {
    if (!temperature.empty()) {
        temperature.clear();
        moisture.clear();
        return true;
    }
    return false;
}