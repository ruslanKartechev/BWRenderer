#pragma once
#include "MyTypes.h"

//region Texture NAMES (not IDs)
inline const char* TEX_NAME_DEFAULT_NORMAL = "default_normal";
inline const char* TEX_NAME_DEFAULT_WHITE = "default_white";
inline const char* TEX_NAME_DEFAULT_ORM = "default_orm";
//endregion



//region Texture IDS (property names in the shader)
inline const char* ID_MAIN_TEXTURE = "mainTex";
inline const char* ID_DEPTH_TEX = "u_DepthTex";
inline const char* ID_COLOR_TEX = "u_ColorTex";
inline const char* ID_NORMALS_TEX = "u_NormalTex";

inline const char* ID_BASE_MAP = "_BASE_MAP";
inline const char* ID_NORMAL_MAP = "_NORMAL_MAP";
inline const char* ID_ORM_MAP = "_ORM_MAP";

inline const char* ID_AO_MAP = "_AO_MAP";
inline const char* ID_ROUGHNESS_MAP = "_ROUGHNESS_MAP";
inline const char* ID_METALLIC_MAP = "_METALLIC_MAP";

inline const char* ID_COLORMAP = "_COLOR_MAP";
inline const char* ID_WIND_MAP = "_WIND_MAP";
//endregion



//region Shader-Names
inline const char* Shader_Skybox = "SKYBOX";
inline const char* Shader_DefaultForward = "Default3D";
inline const char* Shader_DefaultDeferredG = "Deferred_G_3D";
inline const char* Shader_DefaultDeferredL = "Deferred_L_3D";
inline const char* Shader_Default2D = "Default2D";
//endregion




// Basic uniforms commonly used in shaders
inline const char* ID_UNIFORM_MODEL = "MATRIX_MODEL";
inline const char* ID_UNIFORM_VIEW = "MATRIX_VIEW";
inline const char* ID_UNIFORM_PROJECTION = "MATRIX_PROJECTION";
inline const char* ID_UNIFORM_PROJECTION_INVERSE = "MATRIX_INVERSE_PROJECTION";
inline const char* ID_UNIFORM_VIEW_POS = "VIEW_POS";
inline const char* ID_CameraPosition = "_CameraPosition";

inline const char* ID_GlobalTime = "_GlobalTime";
inline const char* ID_FAR_PLANE = "FAR_PLANE";
inline const char* ID_NEAR_PLANE = "NEAR_PLANE";
inline const char* ID_ALPHA_CLIP_VALUE = "_ALPHA_CLIP_VALUE";

inline const char* ID_BASE_MAP_ST = "_BASE_MAP_ST"; /// Tiling (xy) and Offset (zw)
inline const char* ID_ROUGHNESS = "_ROUGHNESS";
inline const char* ID_METALLIC = "_METALLIC";
inline const char* ID_SKYBOX_BRIGHTNESS = "_BRIGHTNESS";
inline const char* ID_SKYBOX_CUBEMAP = "_SKYBOX";
inline const char* ID_SSR_POWER = "_SSR_POWER";

inline const char* ID_POINT_LIGHTS_COUNT = "_POINT_LIGHTS_COUNT";
inline const char* ID_DIRECTIONAL_LIGHTS_COUNT = "_DIRECTIONAL_LIGHTS_COUNT";
inline const char* ID_SPOT_LIGHTS_COUNT = "_SPOT_LIGHTS_COUNT";


inline const char* ID_UNIFORM_AMBIENT_LIGHT_COLOR = "_AMBIENT_LIGHT_COLOR";
inline const char* ID_UNIFORM_AMBIENT_LIGHT_INTENSITY = "_AMBIENT_LIGHT_INTENSITY";

constexpr u32 BINDING_ALBEDO_TEXTURE = 0;
constexpr u32 BINDING_NORMAL_TEXTURE = 1;
constexpr u32 BINDING_ORM_TEXTURE = 2;
//endregion




//region Vegetation-Specific
constexpr i32 VEGETATION_GRASS = 1;
constexpr i32 VEGETATION_BUSH = 2;
constexpr i32 VEGETATION_TREE = 3;


inline const char* ID_ColorTint = "_ColorTint";
inline const char* ID_GrassColor1 = "_GrassColor1";
inline const char* ID_GrassColor2 = "_GrassColor2";
//endregion



//region Terrain-Related
inline const char* ID_TerrainSize = "_TerrainSize";
inline const char* TEX_TERRAIN_TEX_1 = "_TERRAIN_TEX_1";
inline const char* TEX_TERRAIN_TEX_2 = "_TERRAIN_TEX_2";
inline const char* TEX_TERRAIN_TEX_3 = "_TERRAIN_TEX_3";
inline const char* TEX_TERRAIN_TEX_4 = "_TERRAIN_TEX_4";
inline const char* TERRAIN_HEIGHT_SCALE = "_HEIGHT_SCALE";

//endregion


//region Default Mesh Names
inline const char* MESH_CUBE = "cube";
inline const char* MESH_SPHERE = "sphere";
inline const char* MESH_CAPSULE = "capsule";
inline const char* MESH_PLANE = "plane";
inline const char* MESH_QUAD = "quad";
inline const char* MESH_PYRAMID = "pyramid";
inline const char* MESH_DONUT = "donut";
inline const char* MESH_CUT_CONE = "cutCone";
//endregion
