#pragma once
#include <vector>
#include "MyTypes.h"

struct BiomData {

    static constexpr i16 BIOM_None = 0;
    static constexpr i16 BIOM_RiverSand = 1;
    static constexpr i16 BIOM_Grass = 2;
    static constexpr i16 BIOM_Forest = 3;
    static constexpr i16 BIOM_Pine = 4;
    static constexpr i16 BIOM_Rock = 5;
    static constexpr i16 BIOM_Snow = 6;
    static constexpr i16 BIOM_Desert = 7;
    static constexpr i16 BIOM_Rainforest = 8;
    static constexpr i16 BIOM_Tundra = 9;
    static constexpr i16 BIOM_Taiga = 10;
    static constexpr i16 BIOM_Savanna = 11;

    std::vector<f32> temperature {};
    std::vector<f32> moisture {};
    std::vector<i16> biomMap {};

    i32 sizeX = 0;
    i32 sizeY = 0;
    bool isGenerated = false;


    f32 GetMoisture(i32 x, i32 y) ;
    void SetMoisture(i32 x, i32 y, f32 val);

    f32 GetTemperature(i32 x, i32 y);
    void SetTemperature(i32 x, i32 y, f32 val);

    i16 GetBiomType(i32 x, i32 y);
    void OverrideBiom(i32 x, i32 y, i16 biom);

    bool FreeData();


};