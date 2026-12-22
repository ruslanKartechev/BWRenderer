#pragma once
#include "MyTypes.h"
#include <fstream>

struct vector4 {
    f32 x;
    f32 y;
    f32 z;
    f32 w;

    vector4() {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 0.0f;
    }


    vector4(f32 x, f32 y) {
        this->x = x;
        this->y = y;
        this->z = 0.0f;
        this->w = 0.0f;
    }

    vector4(f32 x, f32 y, f32 z) {
        this->x = x;
        this->y = y;
        this->z = z;
        this->w = 0.0f;
    }

    vector4(f32 x, f32 y, f32 z, f32 w) {
        this->x = x;
        this->y = y;
        this->z = z;
        this->w = w;
    }

    friend std::ostream& operator<<(std::ostream& os, const vector4& v) {
        return os << '[' << v.x << ", " << v.y << ", " << v.z << ", " << v.w << ']';
    }


    void SetColorRGB01(f32 r, f32 g, f32 b) {

    }
    void SetColorRGB255(i32 r, i32 g, i32 b) {

    }
};

struct vector4Int {
    int x;
    int y;
    int z;
    int w;

    vector4Int() {
        x = 0;
        y = 0;
        z = 0;
        w = 0;
    }


    vector4Int(int x, int y) {
        this->x = x;
        this->y = y;
        this->z = 0;
        this->w = 0;
    }

    vector4Int(int x, int y, int z) {
        this->x = x;
        this->y = y;
        this->z = z;
        this->w = 0;
    }

    vector4Int(int x, int y, int z, int w) {
        this->x = x;
        this->y = y;
        this->z = z;
        this->w = w;
    }

    friend std::ostream& operator<<(std::ostream& os, const vector4Int& v) {
        return os << '[' << v.x << ", " << v.y << ", " << v.z << ", " << v.w << ']';
    }
};




struct vector3 {
    f32 x;
    f32 y;
    f32 z;

    vector3() {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
    }

    vector3(f32 x, f32 y) {
        this->x = x;
        this->y = y;
        this->z = 0.0f;
    }

    vector3(f32 x, f32 y, f32 z) {
        this->x = x;
        this->y = y;
        this->z = z;
    }

    friend std::ostream& operator<<(std::ostream& os, const vector3& v) {
        return os << '[' << v.x << ", " << v.y << ", " << v.z << ']';
    }
};


struct vector3Int {
    int x;
    int y;
    int z;

    vector3Int() {
        x = 0;
        y = 0;
        z = 0;
    }

    vector3Int(int x, int y) {
        this->x = x;
        this->y = y;
        this->z = 0;
    }

    vector3Int(int x, int y, int z) {
        this->x = x;
        this->y = y;
        this->z = z;
    }

    friend std::ostream& operator<<(std::ostream& os, const vector3Int& v) {
        return os << '[' << v.x << ", " << v.y << ", " << v.z << ']';
    }
};





struct vector2 {
    f32 x;
    f32 y;

    vector2() {
        x = 0.0f;
        y = 0.0f;
    }

    vector2(f32 x, f32 y) {
        this->x = x;
        this->y = y;
    }

    friend std::ostream& operator<<(std::ostream& os, const vector2& v) {
        return os << '[' << v.x << ", " << v.y << ", " << ']';
    }
};


struct vector2Int {
    int x;
    int y;

    vector2Int() {
        x = 0;
        y = 0;
    }

    vector2Int(int x, int y) {
        this->x = x;
        this->y = y;
    }

    friend std::ostream& operator<<(std::ostream& os, const vector2Int& v) {
        return os << '[' << v.x << ", " << v.y << ", " << ']';
    }
};