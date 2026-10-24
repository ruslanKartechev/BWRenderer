#include "VegetationGenerator.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstring>
const f32 PI = 3.14159265359f;

void VegetationGenerator::GenerateGrassBlade(Mesh& outMesh,  GrassGenConfig& config)
{
    constexpr i32 MIN_STEPS = 3;
    config.stepsCount = std::clamp(config.stepsCount, MIN_STEPS, 1024*1024);
    // X,Y,Z, U,V
    outMesh.stride = 5;
    outMesh.startIndexVertex = 0;
    outMesh.startIndexUV = 3;
    // unused
    outMesh.startIndexNormals = -1;
    outMesh.startIndexColor = -1;
    outMesh.startIndexTangent = -1;

    outMesh.vertexDataCount = (config.stepsCount * 2 - 1 ) * outMesh.stride;
    outMesh.indexCount = (config.stepsCount * 2 - 1) * 3;
    outMesh.vertexData = new f32[outMesh.vertexDataCount];
    outMesh.indexData = new i32[outMesh.indexCount];
    // vertices
    i32 vertIdx = 0;
    f32 hw = config.width * 0.5f;
    f32 uMin = -hw / config.height;
    f32 uMax = -uMin;
    i32 step = 0;
    for (; step < config.stepsCount-1; step++) {
        f32 v = (f32)step / (f32)(config.stepsCount-1); // 0-1 height
        f32 y = v * config.height;
        f32 x = std::lerp(config.widthBase, config.width, (f32)step / (config.stepsCount-1));
        // Left vertex
        {
            outMesh.vertexData[vertIdx + 0] = -x;
            outMesh.vertexData[vertIdx + 1] = y;
            outMesh.vertexData[vertIdx + 2] = 0;
            outMesh.vertexData[vertIdx + 3] = uMin;
            outMesh.vertexData[vertIdx + 4] = v;
            vertIdx += outMesh.stride;
        }
        // Right vertex
        {
            outMesh.vertexData[vertIdx + 0] = x;
            outMesh.vertexData[vertIdx + 1] = y;
            outMesh.vertexData[vertIdx + 2] = 0;
            outMesh.vertexData[vertIdx + 3] = uMax;
            outMesh.vertexData[vertIdx + 4] = v;
            vertIdx += outMesh.stride;
        }
    }
    // Top vertex (only one at the last layer)
    {
        outMesh.vertexData[vertIdx + 0] = std::lerp(-hw, +hw, config.topPointXLerp);
        outMesh.vertexData[vertIdx + 1] = config.height;
        outMesh.vertexData[vertIdx + 2] = 0.0f;
        outMesh.vertexData[vertIdx + 3] = 0.0f;
        outMesh.vertexData[vertIdx + 4] = 1.0f;
    }

    vertIdx = 0;
    step = 1;
    for (; step < config.stepsCount-1; step++) {
        outMesh.indexData[vertIdx++] = (step-1) * 2; // bottom left
        outMesh.indexData[vertIdx++] = step * 2 + 1; // top right
        outMesh.indexData[vertIdx++] = step * 2; // top left

        outMesh.indexData[vertIdx++] = (step-1) * 2; // bottom left
        outMesh.indexData[vertIdx++] = (step-1) * 2 + 1; // bottom right
        outMesh.indexData[vertIdx++] = step * 2 + 1; // top right
    }
    step = config.stepsCount-1;
    outMesh.indexData[vertIdx++] = (step-1) * 2;
    outMesh.indexData[vertIdx++] = (step-1) * 2 + 1;
    outMesh.indexData[vertIdx++] = step * 2;
}


// Matches vertex data stride
struct GrassVertex {
    f32 x, y, z;
    f32 u, v;
    f32 nx, ny, nz;
};


// 29 Vertices * 8 Floats (Stride) = 232 Floats
const i32 TULIP_VERTEX_DATA_SIZE = 232;
const i32 TULIP_INDEX_DATA_SIZE = 78;

const f32 TULIP_VERTEX_DATA[TULIP_VERTEX_DATA_SIZE] = {
    // STEM (Crossed Quad, Y: 0.0 to 0.7)
    // X       Y       Z         U      V       NX    NY    NZ
     0.00f,  0.00f, -0.02f,    0.0f,  0.0f,   0.0f, 1.0f, 0.0f, // 0: Base
     0.00f,  0.00f,  0.02f,    1.0f,  0.0f,   0.0f, 1.0f, 0.0f, // 1: Base
    -0.02f,  0.00f,  0.00f,    0.0f,  0.0f,   0.0f, 1.0f, 0.0f, // 2: Base
     0.02f,  0.00f,  0.00f,    1.0f,  0.0f,   0.0f, 1.0f, 0.0f, // 3: Base
     0.00f,  0.70f, -0.02f,    0.0f,  0.7f,   0.0f, 1.0f, 0.0f, // 4: Top
     0.00f,  0.70f,  0.02f,    1.0f,  0.7f,   0.0f, 1.0f, 0.0f, // 5: Top
    -0.02f,  0.70f,  0.00f,    0.0f,  0.7f,   0.0f, 1.0f, 0.0f, // 6: Top
     0.02f,  0.70f,  0.00f,    1.0f,  0.7f,   0.0f, 1.0f, 0.0f, // 7: Top
    // LEAF 1 (Right wrapping, Y: 0.1 to 0.6)
     0.00f,  0.10f,  0.00f,    0.5f,  0.1f,   0.0f, 1.0f, 0.0f, // 8: Root
     0.15f,  0.30f,  0.05f,    0.0f,  0.4f,   0.0f, 1.0f, 0.0f, // 9: Mid Right
     0.08f,  0.30f, -0.05f,    1.0f,  0.4f,   0.0f, 1.0f, 0.0f, // 10: Mid Left
     0.25f,  0.60f,  0.00f,    0.5f,  0.7f,   0.0f, 1.0f, 0.0f, // 11: Tip
    // LEAF 2 (Left wrapping, Y: 0.25 to 0.8)
     0.00f,  0.25f,  0.00f,    0.5f,  0.25f,  0.0f, 1.0f, 0.0f, // 12: Root
    -0.15f,  0.50f,  0.05f,    0.0f,  0.60f,  0.0f, 1.0f, 0.0f, // 13: Mid Left
    -0.08f,  0.50f, -0.05f,    1.0f,  0.60f,  0.0f, 1.0f, 0.0f, // 14: Mid Right
    -0.30f,  0.80f,  0.00f,    0.5f,  0.90f,  0.0f, 1.0f, 0.0f, // 15: Tip
    // FLOWER CUP (Base Y: 0.7, Mid Y: 0.85, Top Y: 1.0)
    // Notice U is set to 10.5 to trigger your Fragment Shader logic
     0.00f,  0.70f,  0.00f,   10.5f,  0.7f,   0.0f, 1.0f, 0.0f, // 16: Base Center
     // Mid Ring (Wide radius to create the bowl)
     0.10f,  0.85f,  0.00f,   10.5f,  0.85f,  0.0f, 1.0f, 0.0f, // 17
     0.05f,  0.85f,  0.08f,   10.5f,  0.85f,  0.0f, 1.0f, 0.0f, // 18
    -0.05f,  0.85f,  0.08f,   10.5f,  0.85f,  0.0f, 1.0f, 0.0f, // 19
    -0.10f,  0.85f,  0.00f,   10.5f,  0.85f,  0.0f, 1.0f, 0.0f, // 20
    -0.05f,  0.85f, -0.08f,   10.5f,  0.85f,  0.0f, 1.0f, 0.0f, // 21
     0.05f,  0.85f, -0.08f,   10.5f,  0.85f,  0.0f, 1.0f, 0.0f, // 22
     // Top Ring (Tapered inward and slightly jagged for organic realism)
     0.06f,  1.00f,  0.00f,   10.5f,  1.0f,   0.0f, 1.0f, 0.0f, // 23
     0.03f,  0.98f,  0.05f,   10.5f,  0.98f,  0.0f, 1.0f, 0.0f, // 24
    -0.03f,  1.02f,  0.05f,   10.5f,  1.02f,  0.0f, 1.0f, 0.0f, // 25
    -0.06f,  0.99f,  0.00f,   10.5f,  0.99f,  0.0f, 1.0f, 0.0f, // 26
    -0.03f,  0.97f, -0.05f,   10.5f,  0.97f,  0.0f, 1.0f, 0.0f, // 27
     0.03f,  1.01f, -0.05f,   10.5f,  1.01f,  0.0f, 1.0f, 0.0f  // 28
};

// 78 Indices (26 Triangles)
const u32 TULIP_INDEX_DATA[] = {
    // Stem (Crossed quads)
    0, 1, 5,   0, 5, 4,
    2, 3, 7,   2, 7, 6,
    // Leaf 1
    8, 9, 10,  9, 11, 10,
    // Leaf 2
    12, 13, 14, 13, 15, 14,
    // Flower Cup Bottom (Triangle fan from base to mid ring)
    16, 17, 18,  16, 18, 19,  16, 19, 20,
    16, 20, 21,  16, 21, 22,  16, 22, 17,
    // Flower Cup Walls (Quads connecting mid ring to top ring)
    17, 23, 24,  17, 24, 18,
    18, 24, 25,  18, 25, 19,
    19, 25, 26,  19, 26, 20,
    20, 26, 27,  20, 27, 21,
    21, 27, 28,  21, 28, 22,
    22, 28, 23,  22, 23, 17
};



void VegetationGenerator::GenerateGrassTufts(Mesh& mesh, const GrassGenConfig& config) {
    std::vector<GrassVertex> verts {};
    std::vector<i32> indices;

    const i32 stemCount = 4;
    const f32 PI = 3.14159265359f;
    const f32 tiltStrength = 0.25f; // How far the blades bow outward
    verts.reserve(32);
    for (i32 i = 0; i < stemCount; i++) {
        // Rotate each blade by 120 degrees (if stemCount is 3) to fan them in a circle
        f32 yaw = (f32)i * (2.0f * PI / (f32)stemCount);
        f32 cosYaw = cosf(yaw);
        f32 sinYaw = sinf(yaw);

        i32 prevLeft = -1;
        i32 prevRight = -1;

        for (i32 s = 0; s < config.stepsCount; s++) {
            f32 v = (f32)s / (f32)config.stepsCount;
            f32 currentHeight = v * config.height;

            // Quadratic outward curve along local Z
            f32 localZ = (v * v) * tiltStrength;
            // Taper
            f32 currentWidth = config.width * (1.0f - (v * config.topPointXLerp));
            f32 halfWidth = currentWidth * 0.5f;

            // Rotation
            f32 lx = -halfWidth * cosYaw - localZ * sinYaw;
            f32 ly = currentHeight;
            f32 lz = -halfWidth * sinYaw + localZ * cosYaw;

            f32 rx = halfWidth * cosYaw - localZ * sinYaw;
            f32 ry = currentHeight;
            f32 rz = halfWidth * sinYaw + localZ * cosYaw;

            i32 curLeft = (i32)verts.size(); // left verts
            verts.push_back({lx, ly, lz,  0.0f, v,  0.0f, 1.0f, 0.0f});

            i32 curRight = (i32)verts.size(); // right verts
            verts.push_back({rx, ry, rz,  1.0f, v,  0.0f, 1.0f, 0.0f});

            if (s > 0) {
                indices.push_back(prevLeft); indices.push_back(prevRight); indices.push_back(curLeft);
                indices.push_back(prevRight); indices.push_back(curRight); indices.push_back(curLeft);
            }

            prevLeft = curLeft;
            prevRight = curRight;
        }

        // Last layer (pointy)
        f32 tipHeight = config.height;
        f32 tipLocalZ = tiltStrength;

        f32 tipX = -tipLocalZ * sinYaw;
        f32 tipY = tipHeight;
        f32 tipZ = tipLocalZ * cosYaw;

        i32 tipIndex = (i32)verts.size();
        // UV
        verts.push_back({tipX, tipY, tipZ, 0.5f, 1.0f, 0.0f, 1.0f, 0.0f});
        // last triangle
        indices.push_back(prevLeft);
        indices.push_back(prevRight);
        indices.push_back(tipIndex);
    }

    // Setup mesh
    mesh.vertexDataCount = (i32)verts.size() * 8;
    mesh.indexCount = (i32)indices.size();
    mesh.stride = 8;

    mesh.vertexData = new f32[mesh.vertexDataCount];
    memcpy(mesh.vertexData, verts.data(), mesh.vertexDataCount * sizeof(f32));

    mesh.indexData = new i32[mesh.indexCount];
    memcpy(mesh.indexData, indices.data(), mesh.indexCount * sizeof(i32));

    // Wire up attribute pointers to match GL_AllocateGraphicsMesh offsets
    mesh.startIndexVertex = 0;
    mesh.startIndexUV = 3;
    mesh.startIndexNormals = 5;
    mesh.startIndexColor = -1;
    mesh.startIndexTangent = -1;
}


void VegetationGenerator::GenerateDaisy(Mesh& mesh, const GrassGenConfig& config) {
}

void VegetationGenerator::GenerateRose(Mesh& mesh, const GrassGenConfig& config) {
}


void VegetationGenerator::GenerateTulip(Mesh& mesh, const GrassGenConfig& config) {

    mesh.vertexDataCount = TULIP_VERTEX_DATA_SIZE;
    mesh.indexCount = TULIP_INDEX_DATA_SIZE;
    mesh.stride = 8;
    mesh.vertexData = new f32[mesh.vertexDataCount];
    memcpy(mesh.vertexData, TULIP_VERTEX_DATA, mesh.vertexDataCount * sizeof(f32));
    mesh.indexData = new i32[mesh.indexCount];
    memcpy(mesh.indexData, TULIP_INDEX_DATA, mesh.indexCount * sizeof(i32));
    mesh.startIndexVertex = 0;
    mesh.startIndexUV = 3;
    mesh.startIndexNormals = 5;
    mesh.startIndexColor = -1;
    mesh.startIndexTangent = -1;
}


void VegetationGenerator::GenerateProceduralFlower(Mesh& mesh, const GrassGenConfig& config) {
    std::vector<GrassVertex> verts;
    std::vector<i32> indices;
    f32 stemTilt = 0.2f;
    i32 prevLeft = -1, prevRight = -1;
    for (i32 s = 0; s < config.stepsCount; s++) {
        f32 v = (f32)s / (f32)config.stepsCount;
        f32 h = v * config.height;
        f32 currentWidth = config.width * (1.0f - v * 0.8f);
        f32 halfWidth = currentWidth * 0.5f;
        f32 zCurve = (v * v) * stemTilt;
        i32 curLeft = (i32)verts.size();
        verts.push_back({-halfWidth, h, zCurve,   0.0f, v,    0.0f, 1.0f, 0.0f});
        i32 curRight = (i32)verts.size();
        verts.push_back({halfWidth, h, zCurve,   1.0f, v,    0.0f, 1.0f, 0.0f});
        if (s > 0) {
            indices.push_back(prevLeft); indices.push_back(prevRight); indices.push_back(curLeft);
            indices.push_back(prevRight); indices.push_back(curRight); indices.push_back(curLeft);
        }
        prevLeft = curLeft; prevRight = curRight;
    }
    f32 tipY = config.height;
    f32 tipZ = stemTilt;
    i32 stemTipIdx = (i32)verts.size();
    verts.push_back({0.0f, tipY, tipZ,   0.5f, 1.0f,    0.0f, 1.0f, 0.0f});
    indices.push_back(prevLeft); indices.push_back(prevRight); indices.push_back(stemTipIdx);

    i32 traceSteps = 64;
    f32 flowerScale = config.width * 10.0f;
    i32 flowerStartIdx = (i32)verts.size();
    for (i32 i = 0; i <= traceSteps; i++) {
        f32 t = ((f32)i / (f32)traceSteps) * PI;
        f32 r_base = std::cos(5.0f * t);
        f32 widthPower = 0.85f;
        f32 r = (r_base > 0.0f ? 1.0f : -1.0f) * std::pow(std::abs(r_base), widthPower);

        f32 fx = std::cos(t) * r * flowerScale;
        f32 fz = std::sin(t) * r * flowerScale;
        f32 bowlHeight = std::abs(r) * flowerScale * 0.4f;
        f32 fy = tipY + bowlHeight;
        f32 u = 10.5f + fx / (flowerScale * 2.0f);
        f32 v = 0.5f + fz / (flowerScale * 2.0f);
        verts.push_back({fx, fy, tipZ + fz,   u, v,    0.0f, 1.0f, 0.0f});
        if (i > 0) {
            indices.push_back(stemTipIdx);
            indices.push_back(flowerStartIdx + i);
            indices.push_back(flowerStartIdx + i - 1);
        }
    }

    mesh.vertexDataCount = (i32)verts.size() * 8;
    mesh.indexCount = (i32)indices.size();
    mesh.stride = 8;
    mesh.vertexData = new f32[mesh.vertexDataCount];
    memcpy(mesh.vertexData, verts.data(), mesh.vertexDataCount * sizeof(f32));
    mesh.indexData = new i32[mesh.indexCount];
    memcpy(mesh.indexData, indices.data(), mesh.indexCount * sizeof(i32));
    mesh.startIndexVertex = 0;
    mesh.startIndexUV = 3;
    mesh.startIndexNormals = 5;
    mesh.startIndexColor = -1;
    mesh.startIndexTangent = -1;
}