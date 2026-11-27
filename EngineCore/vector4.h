#pragma once
#include <ostream>

struct vector4 {
    float x;
    float y;
    float z;
    float w;

    vector4() {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 0.0f;
    }


    vector4(float x, float y) {
        this->x = x;
        this->y = y;
        this->z = 0.0f;
        this->w = 0.0f;
    }

    vector4(float x, float y, float z) {
        this->x = x;
        this->y = y;
        this->z = z;
        this->w = 0.0f;
    }

    vector4(float x, float y, float z, float w) {
        this->x = x;
        this->y = y;
        this->z = z;
        this->w = w;
    }

    friend std::ostream& operator<<(std::ostream& os, const vector4& v) {
        return os << '[' << v.x << ", " << v.y << ", " << v.z << ", " << v.w << ']';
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