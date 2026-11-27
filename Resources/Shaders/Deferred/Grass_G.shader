#version 460 core
///section Vertex


#define BILLBOARD_MODE 1 // 0=full, 1=partial (limited)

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
out vec3 v_normal;
out vec3 v_color;
out vec3 FragPos;
out flat int type;

layout(binding = 0) uniform sampler2D _WindMap;
uniform mat4 MATRIX_VIEW;
uniform mat4 MATRIX_PROJECTION;
uniform vec4 _GlobalTime;
uniform vec4 _TerrainSize;
uniform vec3 _CameraPosition;
uniform vec4 _GrassColor1;
uniform vec4 _GrassColor2;

const int TYPE_GRASS = 1;
const int TYPE_FLOWER_1 = 2;
const int TYPE_FLOWER_2 = 3;
const int TYPE_FLOWER_3 = 4;

const float GRASS_BASE_HEIGHT = 1.0;
const float FLOWER_HEIGHT = 1.1;
const float FLOWER_UV_THRESHOLD = 10.0;

const float WIND_SCROLL_SPEED = 20.0;
const float WIND_STRENGTH = 1.5;
const float WIND_UV_DIVIDER = 100.0;
const float WIND_Y_P2_OFFSET = 0.95;
const float WIND_BEND_STR_MIN = 0.25;
const float WIND_OFFSET_MIN = 0.5;
const float WIND_OFFSET_MAX = 1.0;
const vec2 WIND_DIR_XZ = vec2(0.7, 0.7);

const float MAX_BB_ANGLE = 0.0;
const float PI = 3.14159265359;
const float TWO_PI = 6.28318530718;
const float HALF_PI = 1.57079632679;
const float DEG_TO_RAD = PI / 180.0;

const vec3 WORLD_UP = vec3(0.0, 1.0, 0.0);
const vec3 LOCAL_RIGHT = vec3(1.0, 0.0, 0.0);
const float BEZIER_DERIV_SCALE = 2.0;
const float BEND_NORMAL_STRENGTH = 0.55;
const float NORMAL_FADE_START = 15.0;
const float NORMAL_FADE_END = 45.0;
const float BLADE_ROUNDNESS = 0.125; // biasing normal to the side

vec3 RotateY(vec3 pos, float angle) {
    float c = cos(angle);
    float s = sin(angle);
    return vec3(pos.x * c - pos.z * s, pos.y, pos.x * s + pos.z * c);
}

vec3 EvaluateBezier(vec3 p0, vec3 p1, vec3 p2, float t) {
    float u = 1.0 - t;
    return (u * u * p0) + (2.0 * u * t * p1) + (t * t * p2);
}

vec3 EvaluateBezierTangent(vec3 p0, vec3 p1, vec3 p2, float t) {
    float u = 1.0 - t;
    return BEZIER_DERIV_SCALE * (u * (p1 - p0) + t * (p2 - p1));
}

vec2 GetWindUV(vec3 worldPos, vec2 windDir) {
    vec2 pos = worldPos.xz + windDir * (WIND_SCROLL_SPEED * _GlobalTime.x);
    return pos / WIND_UV_DIVIDER;
}

void main() {
    v_uv = uv;
    bool isFlowerHead = bool(v_uv.x >= FLOWER_UV_THRESHOLD);
    vec4 posData = instances[gl_InstanceID + gl_BaseInstance].posAndScale;
    vec4 otherData = instances[gl_InstanceID + gl_BaseInstance].data;

    type = int(otherData.y);
    v_color = mix(_GrassColor1.rgb, _GrassColor2.rgb, otherData.w);

    vec3 origin = posData.xyz;
    float width = posData.w;
    float bladeHeight = (type > TYPE_GRASS || isFlowerHead) ? FLOWER_HEIGHT : GRASS_BASE_HEIGHT;
    float height01 = (uv.y == 1.0 || isFlowerHead) ? 1.0 : fract(uv.y);

    vec2 toCamera = _CameraPosition.xz - origin.xz;
    float finalRotation = otherData.x;

#if (BILLBOARD_MODE == 1)

    float baseAngle = otherData.x;
    float maxRad = MAX_BB_ANGLE * DEG_TO_RAD;
    float bbAngle = atan(toCamera.x, toCamera.y);
    float diffFront = mod((baseAngle - bbAngle) + PI, TWO_PI) - PI;
    if (abs(diffFront) <= HALF_PI) {
        float clampedDiff = clamp(diffFront, -maxRad, maxRad);
        finalRotation = baseAngle + clampedDiff;
    } else {
        float backBaseAngle = baseAngle + PI;
        float diffBack = mod((backBaseAngle - bbAngle) + PI, TWO_PI) - PI;
        float clampedDiff = clamp(diffBack, -maxRad, maxRad);
        finalRotation = backBaseAngle + clampedDiff;
    }

#elif (BILLBOARD_MODE == 0)

    float bbAngle = TWO_PI - atan(toCamera.x, toCamera.y);
    finalRotation = bbAngle + otherData.x;

#endif

    float actualHeight = bladeHeight + otherData.z;
    float windStrength = texture(_WindMap, GetWindUV(origin, WIND_DIR_XZ)).r * WIND_STRENGTH;
    vec2 maxWindOffset = WIND_DIR_XZ * mix(WIND_OFFSET_MIN, WIND_OFFSET_MAX, windStrength) ;
//    maxWindOffset = vec2(0.0, 0.0);

    vec3 p0 = vec3(0.0);
    vec3 p1 = vec3(0.0, actualHeight * WIND_Y_P2_OFFSET, 0.0);
    vec3 p2 = vec3(0.0, actualHeight, 0.0);
    vec3 p1bent = vec3(maxWindOffset.x * WIND_BEND_STR_MIN,
                        actualHeight * WIND_Y_P2_OFFSET,
                        maxWindOffset.y * WIND_BEND_STR_MIN);
    vec3 p2bent = vec3(maxWindOffset.x, actualHeight, maxWindOffset.y);

    vec3 straightPos = EvaluateBezier(p0, p1, p2, height01);
    vec3 bentPos = EvaluateBezier(p0, p1bent, p2bent, height01);
    vec3 windVertOffset = bentPos - straightPos;

    vec3 localPos = position * vec3(width, actualHeight / bladeHeight, 1.0); // none-uniform scaling on X and Y
    localPos = RotateY(localPos, finalRotation);
    vec3 worldPos = origin + localPos + windVertOffset;

    if (isFlowerHead) {
        v_normal = WORLD_UP;
    } else {
        vec3 bladeRight = RotateY(LOCAL_RIGHT, finalRotation);
        vec3 tangent = normalize(EvaluateBezierTangent(p0, p1bent, p2bent, height01));
        vec3 faceNormal = -cross(bladeRight, tangent); // Use cross(tangent, bladeRight) whenn quad's front face is -Z (towards camera)
        vec3 orthNormal = cross(tangent, faceNormal);
        float sideMult = clamp(uv.x, 0.0, 1.0) * 2.0 - 1.0;
        float edgeTilt = sideMult * BLADE_ROUNDNESS * 0.0;
        v_normal = normalize(faceNormal + edgeTilt * orthNormal);
    }

    FragPos = worldPos;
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
const float FLOWER_UV_THRESHOLD = 10.0;
const float TRANSLUCENT_MIN = 0.8;
const float TRANSLUCENT_MAX = 1.0;
const float NORMAL_UP_BIAS = 0.125; // biasing normal upwards

vec2 TileUV(vec2 uv) {
    int idx = clamp(type - 1, 0, MAX_TYPES - 1);
    int cellPerRow = MAX_TYPES / 2;
    float col = float(idx % cellPerRow);
    float row = float(idx / cellPerRow);
    float x = fract(uv.x) / float(cellPerRow);
    float y = fract(uv.y) / float(cellPerRow);
    return vec2(x, y) + vec2(col, row) * 0.5;
}

float Square(float v) {
    return v * v;
}

void main() {
    vec3 finalColor = vec3(1.0);
    bool isFlowerHead = bool(v_uv.x >= FLOWER_UV_THRESHOLD);
    if (isFlowerHead) {
        vec2 uv = TileUV(v_uv);
        finalColor = texture(_COLOR_MAP, vec2(uv.x, 1.0 - uv.y)).rgb;
    } else {
        float ao = 1 - pow(1 - v_uv.y, 2);
        finalColor = ao * v_color;
    }

    vec3 N = v_normal;
     if(!gl_FrontFacing){
         N = -N;
     }
    vec3 upBias = vec3(0.0, NORMAL_UP_BIAS, 0.0);
    N += upBias;

    gAlbedoSmoothness = vec4(finalColor, _SMOOTHNESS);
    float translucency = mix(TRANSLUCENT_MIN, TRANSLUCENT_MAX, v_uv.y);
    gNormal = vec4(normalize(N), translucency);
}
///endsection