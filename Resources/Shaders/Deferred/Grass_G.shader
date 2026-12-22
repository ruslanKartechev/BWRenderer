#version 460 core

///section Vertex
#define BILLBOARD_MODE 1 // 0=full, 1=partial (limited)
#define EDGE_ON_THICK

struct GrassInstance {
    // (x,y,z), Width-Scale
    vec4 posAndScale;
    // IndividualYAngle, GrassOrFlowerType, HeightVariation, ColorVariation
    vec4 data;
};

layout(std430, binding = 0) buffer InstanceBuffer {
    GrassInstance instances[];
};

layout (location = 0) in vec3 position;
layout (location = 1) in vec2 uv;

out vec2 v_uv;
out vec3 v_tangent;   // +U
out vec3 v_bitangent; // +V
out vec3 v_normal;    // +Z
out float v_grassColor;
out vec3 FragPos;
out flat int v_flowerType;

//region Textures
layout(binding = 0) uniform sampler2D _WIND_MAP;
//endregion

//region Uniforms
uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;
uniform vec4 _GlobalTime;
uniform vec3 _CameraPosition;

// Angle(Radians), WorldSizeTiling, WindScrollSpeed, StrengthMultiplier
uniform vec4 WIND_CONFIG = vec4(.5, 1, 25.0, 2.0);

// Offset_1,  Offset_2, LerpMin, LerpMax
uniform vec4 WIND_OFFSETS = vec4(1.0, 1.0, 0.0, 1.0);

// GrassBaseHeight, FlowerBaseHeight, FLOWER_WIND_MULT, RotationVariation
uniform vec4 HEIGHT_SETTINGS = vec4(1.0, 1.5, 0.0, 0.0);

// THICKING_SETTINGS.x, THICKING_SETTINGS.y, IndividualBendingOffsetMultiplier, 0.0
uniform vec4 THICKING_SETTINGS = vec4(0.85, 1.2, 15.0, 0);
//endregion



//region Constants
const int TYPE_GRASS = 1;
const int TYPE_FLOWER_1 = 2;
const int TYPE_FLOWER_2 = 3;
const int TYPE_FLOWER_3 = 4;

const float FLOWER_UV_THRESHOLD = 10.0;

const float WIND_UV_DIVIDER = 100.0;
const float WIND_Y_BEZ = 0.65;
const float WIND_BEND_STR_MIN = 0.346;

const float PI = 3.14159265359;
const float TWO_PI = 6.28318530718;
const float HALF_PI = 1.57079632679;
const float DEG_TO_RAD = PI / 180.0;

const vec3 WORLD_UP = vec3(0.0, 1.0, 0.0);
const vec3 LOCAL_RIGHT = vec3(1.0, 0.0, 0.0);
//endregion

struct BendingResult {
    vec3 displacement;
    vec3 tangent;
};




vec3 RotateY(vec3 pos, float angle) {
    float c = cos(angle);
    float s = sin(angle);
    return vec3(pos.x * c - pos.z * s, pos.y, pos.x * s + pos.z * c);
}

// Singularity-free shortest-arc rotation mapping WORLD_UP (0, 1, 0) -> unit targetUp
vec3 RotateFromUp(vec3 v, vec3 targetUp) {
    float c = targetUp.y; // dot(WORLD_UP, targetUp)
    if (c < -0.9999) {
        return vec3(v.x, -v.y, -v.z);
    }
    vec3 k = vec3(targetUp.z, 0.0, -targetUp.x); // cross(WORLD_UP, targetUp)
    return v * c + cross(k, v) + k * (dot(k, v) / (1.0 + c));
}

vec3 EvaluateBezier(vec3 p0, vec3 p1, vec3 p2, float t) {
    float u = 1.0 - t;
    return (u * u * p0) + (2.0 * u * t * p1) + (t * t * p2);
}

vec3 EvaluateBezierTangent(vec3 p0, vec3 p1, vec3 p2, float t) {
    float u = 1.0 - t;
    return 2.0 * (u * (p1 - p0) + t * (p2 - p1));
}

vec2 GetWindWithOffsetUV(vec3 worldPos, vec2 windDir, float shift) {
    vec2 pos = worldPos.xz + abs(windDir) * (WIND_CONFIG.y * WIND_CONFIG.z * _GlobalTime.x + shift);
    return pos / WIND_CONFIG.y;
}


BendingResult CalculateWindBentPosition(float height01,
                                        float actualHeight,
                                        vec2 windOffset1,
                                        vec2 windOffset2)
{
    vec2 off1 = windOffset1 * WIND_BEND_STR_MIN;
    vec2 off2 = windOffset2;
    float h1 = actualHeight * WIND_Y_BEZ;
    float h2 = actualHeight;

    float len1 = length(off1);
    float maxLen1 = h1;
    if (len1 > maxLen1) {
        off1 *= (maxLen1 / len1);
        len1 = maxLen1;
    }

    float len2 = length(off2);
    float maxLen2 = h2;
    if (len2 > maxLen2) {
        off2 *= (maxLen2 / len2);
        len2 = maxLen2;
    }
    float y1 = sqrt(max(h1 * h1 - len1 * len1, 0.01));
    float y2 = sqrt(max(h2 * h2 - len2 * len2, 0.01));

    vec3 p0 = vec3(0.0);
    vec3 p1bent = vec3(off1.x, y1, off1.y);
    vec3 p2bent = vec3(off2.x, y2, off2.y);

    vec3 straightPos = EvaluateBezier(p0,
                                      vec3(0.0, actualHeight * WIND_Y_BEZ, 0.0),
                                      vec3(0.0, actualHeight, 0.0),
                                      height01);
    vec3 bentPos = EvaluateBezier(p0, p1bent, p2bent, height01);
    vec3 windVertOffset = bentPos - straightPos;
    vec3 rawTangent = EvaluateBezierTangent(p0, p1bent, p2bent, height01);
    vec3 tangent = (length(rawTangent) > 0.0001) ? normalize(rawTangent) : WORLD_UP;
    return BendingResult(windVertOffset, tangent);
}


vec3 EdgeOnThickening(vec3 pos, vec3 localPos, vec3 origin, float finalRotation){
    if(THICKING_SETTINGS.x <= 0.0){
        return pos;
    }
    vec2 toCamera = _CameraPosition.xz - origin.xz;
    float toCamXZLen = length(toCamera);
    if (toCamXZLen > 0.001) {
        vec3 bladeRight    = RotateY(LOCAL_RIGHT, finalRotation);
        vec2 toCamXZ       = toCamera / toCamXZLen;
        vec2 screenRightXZ = vec2(toCamXZ.y, -toCamXZ.x);
        float rightDot = dot(bladeRight.xz, screenRightXZ);
        float sideSign = (rightDot >= 0.0) ? 1.0 : -1.0;
        float camDist3D = max(length(_CameraPosition - origin), 0.001);
        float viewUp    = abs(_CameraPosition.y - origin.y) / camDist3D;
        float pitchFade = 1.0 - smoothstep(0.6, 0.92, viewUp);
        float edgeFactor = pow(1.0 - abs(rightDot), THICKING_SETTINGS.y) * THICKING_SETTINGS.x * pitchFade;
        pos.xz += screenRightXZ * (localPos.x * sideSign * edgeFactor);
    }
    return pos;
}




void main() {
    v_uv = uv;

    vec4 posData = instances[gl_InstanceID + gl_BaseInstance].posAndScale;
    vec4 otherData = instances[gl_InstanceID + gl_BaseInstance].data;

    v_flowerType = int(otherData.y);
    v_grassColor = otherData.w;
    float individVariation = otherData.w;
    float finalRotation = otherData.x + individVariation * HEIGHT_SETTINGS.w;
    bool isFlowerHead = bool(uv.x >= FLOWER_UV_THRESHOLD);
    bool isGrass = bool(v_flowerType <= TYPE_GRASS);

    vec3 origin = posData.xyz;
    float width = posData.w;
    float height01 = (uv.y == 1.0 || isFlowerHead) ? 1.0 : fract(uv.y);

    vec2 toCamera = _CameraPosition.xz - origin.xz;

    float windAngle = WIND_CONFIG.x;
    vec2 windDir = RotateY(vec3(0.0, 0.0, 1.0), windAngle).xz;

    float actualHeight = isGrass ? HEIGHT_SETTINGS.x : HEIGHT_SETTINGS.y;
    float windMult     = isGrass ? 1.0 : HEIGHT_SETTINGS.z;

    vec2 windUv1 = GetWindWithOffsetUV(origin, windDir, WIND_OFFSETS.x + individVariation * THICKING_SETTINGS.z);
    vec2 windUv2 = GetWindWithOffsetUV(origin, windDir, WIND_OFFSETS.y + individVariation * THICKING_SETTINGS.z);
    float v1 = mix(WIND_OFFSETS.z, WIND_OFFSETS.w, texture(_WIND_MAP, windUv1).r);
    float v2 = mix(WIND_OFFSETS.z, WIND_OFFSETS.w, texture(_WIND_MAP, windUv2).r);
    vec2 windOffset1 = windDir * v1 * WIND_CONFIG.w * windMult;
    vec2 windOffset2 = windDir * v2 * WIND_CONFIG.w * windMult;
    BendingResult bendRes = CalculateWindBentPosition(height01, actualHeight, windOffset1, windOffset2);


    vec3 pos;
    if (isGrass)
    {
        pos = position * vec3(width, actualHeight, 1.0);
    }
    else if (isFlowerHead)
    {
        // Keep 3D flower head uniformly proportioned (no non-uniform X width stretch)
        pos = position * vec3(HEIGHT_SETTINGS.y);
    }
    else
    {
        pos = position * vec3(width, HEIGHT_SETTINGS.y, 1.0);
    }

    vec3 localPos = pos;
    pos = RotateY(pos, finalRotation);
    if (isFlowerHead) // Rotate flower head to look in the stem windDir
    {
        vec3 stemPivot  = vec3(0.0, actualHeight, 0.0);
        vec3 headOffset = RotateFromUp(pos - stemPivot, bendRes.tangent);
        pos = stemPivot + headOffset + origin + bendRes.displacement;

        vec3 headUp = bendRes.tangent;
        v_tangent = RotateFromUp(RotateY(LOCAL_RIGHT, finalRotation), headUp);
        v_bitangent = RotateFromUp(RotateY(vec3(0.0, 0.0, 1.0), finalRotation), headUp);
        v_normal = headUp;
    }
    else
    {
        #ifdef EDGE_ON_THICK
        pos = EdgeOnThickening(pos, localPos, origin, finalRotation);
        #endif
        pos = pos + origin + bendRes.displacement;

        vec3 B = bendRes.tangent;
        vec3 bladeRight = RotateY(LOCAL_RIGHT, windAngle);

        vec3 rawN = cross(bladeRight, B);
        vec3 N = (length(rawN) > 0.0001) ? normalize(rawN) : normalize(cross(bladeRight, WORLD_UP));
        vec3 T = normalize(cross(B, N)); // Strictly orthogonal to B and N, aligned with bladeRight
        v_tangent   = T;
        v_bitangent = B;
        v_normal    = N;
    }

    FragPos = pos;
    gl_Position = (MATRIX_PROJECTION * MATRIX_VIEW) * vec4(pos, 1.0);
}
///endsection







///section Fragment
layout(location = 0) out vec4 gAlbedoSmoothness;
layout(location = 1) out vec4 gNormal;
layout(location = 2) out vec4 gORM; // R = AO, G = Roughness, B = Metallic, A = SSR Power

layout(binding = 1) uniform sampler2D _NORMALS_ATLAS;
layout(binding = 2) uniform sampler2D _COLOR_MAP;
layout(binding = 3) uniform sampler2D _COLOR_MAP_GRASS;

in vec2 v_uv;
in vec3 v_tangent;
in vec3 v_bitangent;
in vec3 v_normal;
in float v_grassColor;
in vec3 FragPos;
in flat int v_flowerType;

uniform vec3 _CameraPosition;
uniform float _SMOOTHNESS;
uniform float NORMAL_MAP_STRENGTH = 1.0;

const float FLOWER_UV_THRESHOLD = 10.0;
const float TRANSLUCENT_MIN = 0.8;
const float TRANSLUCENT_MAX = 1.0;
const float NORMAL_UP_BIAS = 0.0;

const float NORMAL_FADE_START = 30.0;
const float NORMAL_FADE_END = 60.0;

const vec3 WORLD_UP = vec3(0.0, 1.0, 0.0);

const int MAX_TYPES = 4;
const int ATLAS_GRID = 2;


// 1-based tileType in a 2x2 grid
// (GRASS)    --- topLeft     [0.0-0.5, 0.5-1.0]
// (Flower_1) --- topRight    [0.5-1.0, 0.5-1.0]
// (Flower_2) --- bottomLeft  [0.0-0.5, 0.0-0.5]
// (Flower_3) --- bottomRight [0.5-1.0, 0.0-0.5]
vec2 TileUV(vec2 uv, int tileType) {
    int idx   = clamp(tileType - 1, 0, MAX_TYPES - 1);
    int col   = idx % ATLAS_GRID;
    int row   = idx / ATLAS_GRID;
    int glRow = (ATLAS_GRID - 1) - row;

    float localU = clamp(fract(uv.x), 0.0, 1.0);
    float localV = clamp(uv.y, 0.0, 1.0);

    const float TILE_PAD = 0.004;
    localU = mix(TILE_PAD, 1.0 - TILE_PAD, localU);
    localV = mix(TILE_PAD, 1.0 - TILE_PAD, localV);

    float cellSize = 1.0 / float(ATLAS_GRID);
    return vec2(float(col) + localU, float(glRow) + localV) * cellSize;
}



void main() {
    vec3 finalColor = vec3(1.0);
    vec3 worldNormal = WORLD_UP;
    bool isFlowerHead = bool(v_uv.x >= FLOWER_UV_THRESHOLD);
    // 2. Normalize again because of interpolation !!
    vec3 T = normalize(v_tangent);
    vec3 B = normalize(v_bitangent);
    vec3 N = normalize(v_normal);
    vec3 V = normalize(_CameraPosition - FragPos);
    vec2 tileUV = TileUV(v_uv, v_flowerType);
    vec3 mapN = texture(_NORMALS_ATLAS, tileUV).rgb * 2.0 - 1.0;

    if (isFlowerHead)
    {
        finalColor = texture(_COLOR_MAP, vec2(tileUV.x, 1.0 - tileUV.y)).rgb;
        worldNormal = normalize(T * mapN.x + B * mapN.y + N * mapN.z + WORLD_UP * NORMAL_UP_BIAS);

    }
    else
    {
        vec2 bladeUV = clamp(v_uv, 0.0, 1.0);
        float ao = 1.0 - pow(1.0 - bladeUV.y, 2.0);
        finalColor = ao * texture(_COLOR_MAP_GRASS, vec2(v_grassColor, bladeUV.y)).rgb;
//        mapN.xy *= NORMAL_MAP_STRENGTH;
//        mapN = normalize(mapN);
        // Keep bent arch normals facing the sky (+Y); only flip by view direction when nearly vertical
        if (N.y < -0.05 || (abs(N.y) <= 0.05 && dot(N, V) < 0.0)) {
            N = -N;
//            T = -T;
        }
        N = normalize(vec3(N.x, abs(N.y), N.z));
        worldNormal = normalize(T * mapN.x + B * mapN.y + N * mapN.z + WORLD_UP * NORMAL_UP_BIAS);

        // Blending the normals into the ground (just upwards)
        float camDist = distance(_CameraPosition, FragPos);
        float distFade = clamp((camDist - NORMAL_FADE_START) / (NORMAL_FADE_END - NORMAL_FADE_START), 0.0, 1.0);
        worldNormal = normalize(mix(worldNormal, WORLD_UP, distFade));
    }
    float translucency = mix(TRANSLUCENT_MIN, TRANSLUCENT_MAX, clamp(v_uv.y, 0.0, 1.0));

    gAlbedoSmoothness = vec4(finalColor, 0.0);
    gNormal = vec4(worldNormal, translucency);
    gORM = vec4(0.0, 1.0 - _SMOOTHNESS, 0.0, 0.0);
}
///endsection