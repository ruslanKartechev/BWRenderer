#pragma once

#include "string"
#include "cglm/cglm.h"
#include "MyTypes.h"
#include "vector4.h"

struct ProjectSettings {
    static std::string RootAbsPath;
    static std::string ResourcesAbsPath;
    f32 EditorCamera_Move_Speed;
    f32 EditorCamera_Rotation_Speed;
    i32 EditorCamera_FOV;


    bool Window_Fullscreen;
    i32 Window_StartWidth;
    i32 Window_StartHeight;
};

