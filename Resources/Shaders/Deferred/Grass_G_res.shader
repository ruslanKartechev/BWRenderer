#version 460 core
#define BILLBOARD_MODE 0 // 0=full, 1=partial (limited)
///section Vertex

struct GrassInstance{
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
out vec3 v_normal;
out vec3 v_color;
out vec3 FragPos;
out flat int type;


layout(binding = 0) uniform sampler2D _WindMap;
uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;
uniform vec4 _GlobalTime; // x - time, y - deltaTime
uniform vec4 _TerrainSize;
uniform vec3 _CameraPosition;
uniform vec4 _GrassColor1;
uniform vec4 _GrassColor2;


const int TYPE_GRASS = 1;
const int TYPE_FLOWER_1 = 2;
const int TYPE_FLOWER_2 = 3;
const int TYPE_FLOWER_3 = 4;
// Height Calculations
const float GRASS_BASE_HEIGHT = 1.0;
const float FLOWER_HEIGHT = 1.1;
// Wind
const float WindScrollSpeed = 15;
const float WIND_STRENGTH = 1.1;
// Billboarding
const float MAX_BB_ANGLE = 15; // maximum billboarding andle (limited rotation towards the camera)

// Terrain Height Calculations
const float HeightPower = 3.0;
const float PI = 3.14159265359;
const float HALF_PI = 1.57079632679; // 90 degrees


vec3 RotateY(vec3 position, float angle){
    float c = cos(angle); // Angle (around Y)
    float s = sin(angle); // Angle (around Y)
    vec3 rotatedPos = position;
    rotatedPos.x = (position.x * c) - (position.z * s);
    rotatedPos.z = (position.x * s) + (position.z * c);
    return rotatedPos;
}

vec3 EvaluateBezier(vec3 p0, vec3 p1, vec3 p2, float t) {
    float u = 1.0 - t;
    return (u * u * p0) + (2.0 * u * t * p1) + (t * t * p2);
}

vec2 GetWindUV(vec3 worldPos, vec2 windDir){
    const float divider = 100;
    vec2 pos = vec2(worldPos.x, worldPos.z) + windDir * (WindScrollSpeed * _GlobalTime.x);
    pos = vec2(pos.x / divider,   pos.y / divider);
    return pos;
}


void main() {

    v_uv = uv;
    bool isFlowerHead = bool(v_uv.x >= 10.0);
    vec4 posData = instances[gl_InstanceID + gl_BaseInstance].posAndScale;
    vec4 otherData = instances[gl_InstanceID + gl_BaseInstance].data;

    // Angle
    // Type
    // Color Variation
    // Height Varitation

    type = int(otherData.y);
    v_color = mix(_GrassColor1.rgb, _GrassColor2.rgb, otherData.w);

    vec3 origin = posData.xyz;
    vec3 scale = vec3(posData.w, 1.0, 1.0);
    float bladeHeight = GRASS_BASE_HEIGHT;
    float height01 = fract(uv.y);
    if(uv.y == 1 || isFlowerHead){
        height01 = 1;
    }
    if(type > 1 || isFlowerHead){
        bladeHeight = FLOWER_HEIGHT;
    }


    float finalRotation = 0.0;
    #if BILLBOARD_MODE == 1 // Limited Billboarding
    float baseAngle = otherData.x;
    float maxRad = MAX_BB_ANGLE * PI / 180.0;
    vec2 toCamera = _CameraPosition.xz - origin.xz;
    float bbAngle = atan(toCamera.x, toCamera.y);
    float diffFront = mod((baseAngle - bbAngle) + PI, 2.0 * PI) - PI;
    if (abs(diffFront) <= HALF_PI) {
        float clampedDiff = clamp(diffFront, -maxRad, maxRad);
        finalRotation = baseAngle + clampedDiff;
    }
    else {
        float backBaseAngle = baseAngle + PI;
        float diffBack = mod((backBaseAngle-bbAngle) + PI, 2.0 * PI) - PI;
        float clampedDiff = clamp(diffBack, -maxRad, maxRad);
    }
    #endif


    #if BILLBOARD_MODE == 0   //Full billboarding
    vec2 toCamera = _CameraPosition.xz - origin.xz;
    float bbAngle = 2 * PI - atan(toCamera.x, toCamera.y);
    finalRotation = bbAngle + otherData.x;
    #endif

    // Swaying in the wind
    const float WIND_Y_P2_OFFSET = 0.95;
    const float WIND_MIN_POINT_STR = 0.25;
    float actualHeight = bladeHeight + otherData.z;

    vec2 windDirXZ = vec2(0.7, 0.7);
    float windStrength = texture(_WindMap, GetWindUV(origin, windDirXZ) ).r * WIND_STRENGTH;
    vec2 maxWindOffset = windDirXZ * mix(0.5, 1.0, windStrength / 2.0);


    vec3 p0 = vec3(0.0, 0.0, 0.0);
    vec3 p1 = vec3(0.0, actualHeight * WIND_Y_P2_OFFSET, 0.0);
    vec3 p2 = vec3(0.0, actualHeight, 0.0);

    vec3 p1bent = vec3(maxWindOffset.x * WIND_MIN_POINT_STR,
    actualHeight * WIND_Y_P2_OFFSET,
    maxWindOffset.y * WIND_MIN_POINT_STR);

    vec3 p2bent = vec3(maxWindOffset.x,
    actualHeight,
    maxWindOffset.y);

    vec3 straightPos = EvaluateBezier(p0, p1, p2, height01);
    vec3 bentPos = EvaluateBezier(p0, p1bent, p2bent, height01);
    vec3 windVertOffset = bentPos - straightPos;


    // Combining the vertex position
    vec3 localPos = position * vec3(posData.w, actualHeight / bladeHeight, 1.0);
    localPos = RotateY(localPos, finalRotation);
    vec3 worldPos = origin + (localPos + windVertOffset);

    vec3 up = vec3(0.0, 1.0, 0.0);
    v_normal = up;


    FragPos = worldPos;
    worldPos = worldPos + _CameraPosition * 2 - _CameraPosition * 2;
    gl_Position = (MATRIX_PROJECTION * MATRIX_VIEW) * vec4(worldPos, 1.0);

}
///endsection




///section Fragment
layout(location = 0) out vec4 gAlbedoSmoothness;
layout(location = 1) out vec4 gNormal;

layout(binding = 1) uniform sampler2D _COLOR_MAP;

in vec2 v_uv;
in vec3 v_normal;
in vec3 v_color;
in flat int type;

uniform float _SMOOTHNESS;

const int MAX_TYPES = 4;


vec2 TileUV(vec2 uv){
    int idx = clamp(type - 1, 0, MAX_TYPES-1);
    int cellPerRow = MAX_TYPES / 2;

    float col = float(idx % cellPerRow); // X
    float row = float(idx / cellPerRow); // Y
    //    row = 1.0 - row;
    float x = fract(uv.x) / cellPerRow;
    float y = fract(uv.y) / cellPerRow;
    return vec2(x,y) + (vec2(col, row) * 0.5);
}

float Square(float v){
    return v * v;
}

void main(){
    vec3 finalColor = vec3(1.0,1.0,1.0);
    bool isFlowerHead = bool(v_uv.x >= 10.0);
    if(isFlowerHead)
    {
        vec2 uv = TileUV(v_uv);
        finalColor = texture(_COLOR_MAP, vec2(uv.x, 1.0 - uv.y)).rgb;
    }
    else
    {
        float darkParam = v_uv.y + 0.1;
        finalColor = darkParam * v_color;
    }
    gAlbedoSmoothness = vec4(finalColor, 0.1);
    gNormal = vec4(v_normal, 1.0);
}
///endsection