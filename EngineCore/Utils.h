#pragma once
#include <string>
#include "vector4.h"

#include "MyTypes.h"

#define BOOL_TO_STR_IN_PLACE(bool_var) (bool_var?"True":"False")
#define PRINT_ERROR(str) {std::cout << "[Error] : " << str << std::endl;}
#define PRINT_ERROR2(str, content) {std::cout << "[Error] : " << str << " " << content << std::endl;}

#define PRINT_LINE(str) {std::cout << str << std::endl;}

#define SET_VEC4(vector, x, y, z, w) vector[0] = x; vector[1] = y; vector[2] = z; vector[3] = w;
#define SET_VEC3(vector, x, y, z) vector[0] = x; vector[1] = y; vector[2] = z;
#define SET_VEC2(vector, x, y) vector[0] = x; vector[1] = y;

f32 SmoothStep(f32 edge0, f32 edge1, f32 x);

int TrueMod(int coord, int size);

std::string wchar_to_string(const wchar_t* wide_c_str);

bool iequals(std::string_view a, std::string_view b);

vector4 HexStrToRGBA(std::string hex);

vector4 IntVectorToColor(vector4Int vec);

vector4 VectorToNormalizedColor(vector4 vec);

void CopyVector4IntoGLM4(const vector4& vecSrc, vec4 vecDest);

void CopyVector4IntoGLM3(const vector4& vecSrc, vec3 vecDest);

void CopyVector4IntoGLM2(const vector4& vecSrc, vec2 vecDest);

