#include "VegetationGenerator.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstring>

constexpr f32 PI = 3.14159265359f;
// 29 Vertices * 8 Floats (Stride) = 232 Floats
constexpr i32 TULIP_VERTEX_DATA_SIZE = 232;
constexpr i32 TULIP_INDEX_DATA_SIZE = 78;
constexpr i32 STRIDE = 8;

constexpr f32 TULIP_VERTEX_DATA[TULIP_VERTEX_DATA_SIZE] = {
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


struct GrassVertex {
    f32 x, y, z; // positions
    f32 u, v; // uvs
    // f32 nx, ny, nz; // normals
};

// Not In Use
void VegetationGenerator::GenerateGrassBlade(Mesh& outMesh, GrassGenerationArgs& config)
{
    constexpr i32 MIN_STEPS = 3;
    config.stepsCount = std::clamp(config.stepsCount, MIN_STEPS, 1024 * 1024);
    // X,Y,Z,    U,V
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
    // f32 uMin = -hw / config.height;
    // f32 uMax = -uMin;
    constexpr f32 uMin = 0.0f;
    constexpr f32 uMax = 1.0f;

    i32 step = 0;
    for (; step < config.stepsCount - 1; step++) {
        f32 v = (f32)step / (f32)(config.stepsCount-1); // 0-1 height
        f32 y = v * config.height;
        f32 x = std::lerp(config.widthBase, config.width, (f32)step / (config.stepsCount - 1));
        // printf("---- uv.V %f  (%d)  \n", v, step );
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
        outMesh.vertexData[vertIdx + 0] = std::lerp(-hw, hw, config.topPointXLerp);
        outMesh.vertexData[vertIdx + 1] = config.height;
        outMesh.vertexData[vertIdx + 2] = 0.0f;
        outMesh.vertexData[vertIdx + 3] = std::lerp(uMin, uMax, config.topPointXLerp);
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




void VegetationGenerator::GenerateGrassTufts(Mesh& mesh, const GrassGenerationArgs& config) {
    std::vector<GrassVertex> verts {};
    std::vector<i32> indices;

    const i32 stemCount = 4;
    const f32 PI = 3.14159265359f;
    const f32 tiltStrength = 0.25f; // How far the blades bow outward
    verts.reserve(32);
    for (i32 i = 0; i < stemCount; i++) {
        // Rotate each blade by 120 degrees (if stemCount is 3) to form a circle
        f32 yaw = (f32)i * (2.0f * PI / (f32)stemCount);
        f32 cosYaw = cosf(yaw);
        f32 sinYaw = sinf(yaw);

        i32 prevLeft = -1;
        i32 prevRight = -1;

        const f32 offset = 0.1f;
        f32 ox = -0.0f * cosYaw - offset * sinYaw;
        f32 oz = -0.0f * sinYaw + offset * cosYaw;

        for (i32 s = 0; s < config.stepsCount; s++) {
            f32 v = (f32)s / (f32)config.stepsCount;
            f32 currentHeight = v * config.height;

            // Quadratic outward curve along local Z
            f32 localZ = (v * v) * tiltStrength;
            f32 currentWidth = config.width * (1.0f - (v * config.topPointXLerp));
            f32 halfWidth = currentWidth * 0.5f;
            // Rotation
            f32 lx = ox + -halfWidth * cosYaw - localZ * sinYaw;
            f32 ly = currentHeight;
            f32 lz = oz + -halfWidth * sinYaw + localZ * cosYaw;

            f32 rx = ox + halfWidth * cosYaw - localZ * sinYaw;
            f32 ry = currentHeight;
            f32 rz = oz + halfWidth * sinYaw + localZ * cosYaw;

            i32 curLeft = (i32)verts.size(); // left verts
            verts.push_back({lx, ly, lz,  0.0f, v});

            i32 curRight = (i32)verts.size(); // right verts
            verts.push_back({rx, ry, rz,  1.0f, v});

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

        f32 tipX = ox + -tipLocalZ * sinYaw;
        f32 tipY = tipHeight;
        f32 tipZ = oz + tipLocalZ * cosYaw;

        i32 tipIndex = (i32)verts.size();
        // UV
        verts.push_back({tipX, tipY, tipZ, 0.5f, 1.0f});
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


// Helper function: Builds a stem and two curved leaves (UV U in [0, 1])
static void BuildStemAndLeaves(std::vector<GrassVertex>& verts, std::vector<i32>& indices, f32 stemHeight, f32 stemWidth) {
    f32 hw = stemWidth * 0.5f;
    // --- CROSSED QUAD STEM ---
    i32 bIdx = (i32)verts.size();
    // Quad 1 (Z-axis plane)
    verts.push_back({-hw, 0.0f, 0.0f,        0.0f, 0.0f}); // 0
    verts.push_back({ hw, 0.0f, 0.0f,        1.0f, 0.0f}); // 1
    verts.push_back({-hw, stemHeight, 0.0f,  0.0f, 1.0f}); // 2
    verts.push_back({ hw, stemHeight, 0.0f,  1.0f, 1.0f}); // 3
    // Quad 2 (X-axis plane)
    verts.push_back({0.0f, 0.0f, -hw,        0.0f, 0.0f}); // 4
    verts.push_back({0.0f, 0.0f,  hw,        1.0f, 0.0f}); // 5
    verts.push_back({0.0f, stemHeight, -hw,  0.0f, 1.0f}); // 6
    verts.push_back({0.0f, stemHeight,  hw,  1.0f, 1.0f}); // 7
    // Stem Triangles
    indices.push_back(bIdx + 0); indices.push_back(bIdx + 3); indices.push_back(bIdx + 2);
    indices.push_back(bIdx + 0); indices.push_back(bIdx + 1); indices.push_back(bIdx + 3);
    indices.push_back(bIdx + 4); indices.push_back(bIdx + 7); indices.push_back(bIdx + 6);
    indices.push_back(bIdx + 4); indices.push_back(bIdx + 5); indices.push_back(bIdx + 7);

    // i32 leaf1Base = (i32)verts.size();
    // f32 l1Y = stemHeight * 0.25f;
    // verts.push_back({ 0.00f, l1Y + 0.00f, 0.00f,   0.5f, 0.0f,  0.0f, 1.0f, 0.0f}); // 0: Root
    // verts.push_back({ 0.12f, l1Y + 0.15f, 0.04f,   0.0f, 0.5f,  0.0f, 1.0f, 0.0f}); // 1: Mid Left
    // verts.push_back({ 0.08f, l1Y + 0.15f,-0.04f,   1.0f, 0.5f,  0.0f, 1.0f, 0.0f}); // 2: Mid Right
    // verts.push_back({ 0.22f, l1Y + 0.35f, 0.00f,   0.5f, 1.0f,  0.0f, 1.0f, 0.0f}); // 3: Tip
    //
    // indices.push_back(leaf1Base + 0); indices.push_back(leaf1Base + 1); indices.push_back(leaf1Base + 2);
    // indices.push_back(leaf1Base + 1); indices.push_back(leaf1Base + 3); indices.push_back(leaf1Base + 2);
    //
    // i32 leaf2Base = (i32)verts.size();
    // f32 l2Y = stemHeight * 0.40f;
    // verts.push_back({ 0.00f, l2Y + 0.00f, 0.00f,   0.5f, 0.0f,  0.0f, 1.0f, 0.0f}); // 0: Root
    // verts.push_back({-0.12f, l2Y + 0.15f, 0.04f,   0.0f, 0.5f,  0.0f, 1.0f, 0.0f}); // 1: Mid Left
    // verts.push_back({-0.08f, l2Y + 0.15f,-0.04f,   1.0f, 0.5f,  0.0f, 1.0f, 0.0f}); // 2: Mid Right
    // verts.push_back({-0.22f, l2Y + 0.35f, 0.00f,   0.5f, 1.0f,  0.0f, 1.0f, 0.0f}); // 3: Tip
    //
    // indices.push_back(leaf2Base + 0); indices.push_back(leaf2Base + 2); indices.push_back(leaf2Base + 1);
    // indices.push_back(leaf2Base + 1); indices.push_back(leaf2Base + 2); indices.push_back(leaf2Base + 3);
}



// Convertx a vector of packed 'GrassVertex' into raw openGL data format
static void CreateFinalMeshData(Mesh& mesh, const std::vector<GrassVertex>& verts, const std::vector<i32>& indices) {
    mesh.vertexDataCount = (i32)verts.size() * 8;
    mesh.indexCount = (i32)indices.size();
    mesh.stride = STRIDE;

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



void VegetationGenerator::GenerateDaisy(Mesh& mesh, const GrassGenerationArgs& config) {
    std::vector<GrassVertex> verts;
    std::vector<i32> indices;

    const f32 stemHeight = config.height;
    BuildStemAndLeaves(verts, indices, stemHeight, 0.02f);

    // Central Disks (yellow) uv.x=11.5
    f32 discY = stemHeight;
    f32 discRadius = 0.05f;
    i32 discCenterIdx = (i32)verts.size();
    verts.push_back({0.0f, discY + 0.01f, 0.0f,  10.5f, 0.5f});

    const i32 discSegments = 12;
    i32 discRingBase = (i32)verts.size();
    for (i32 i = 0; i < discSegments; i++) {
        f32 rad = (f32)i * (2.0f * PI / (f32)discSegments);
        f32 dx = cosf(rad) * discRadius;
        f32 dz = sinf(rad) * discRadius;
        verts.push_back({dx, discY, dz,    10.5f, 0.0f});

        i32 next = (i + 1) % discSegments;
        indices.push_back(discCenterIdx);
        indices.push_back(discRingBase + i);
        indices.push_back(discRingBase + next);
    }

    // DAISY PETALS (white) uv.x=11.5
    const i32 petalCount = 14;
    const f32 petalLength = 0.18f;
    const f32 petalWidth = 0.035f;

    for (i32 i = 0; i < petalCount; i++) {
        f32 angle = (f32)i * (2.0f * PI / (f32)petalCount);
        f32 ca = cosf(angle);
        f32 sa = sinf(angle);
        // Petal base near disc edge
        f32 bx = ca * (discRadius * 0.8f);
        f32 bz = sa * (discRadius * 0.8f);
        // Tangent vector for width expansion
        f32 tx = -sa * (petalWidth * 0.5f);
        f32 tz =  ca * (petalWidth * 0.5f);
        // Petal tip curving slightly upwards
        f32 tipX = ca * (discRadius + petalLength);
        f32 tipZ = sa * (discRadius + petalLength);
        f32 tipY = discY + 0.03f;
        i32 pBase = (i32)verts.size();
        // Base Left / Right
        verts.push_back({bx - tx, discY, bz - tz,  11.5f, 0.0f}); // 0
        verts.push_back({bx + tx, discY, bz + tz,  11.5f, 0.0f}); // 1
        // Mid Left / Right
        f32 mx = (bx + tipX) * 0.5f;
        f32 mz = (bz + tipZ) * 0.5f;
        verts.push_back({mx - tx * 1.2f, discY + 0.015f, mz - tz * 1.2f,  11.5f, 0.5f}); // 2
        verts.push_back({mx + tx * 1.2f, discY + 0.015f, mz + tz * 1.2f,  11.5f, 0.5f}); // 3
        // Tip
        verts.push_back({tipX, tipY, tipZ,  11.5f, 1.0f}); // 4

        // Triangles
        indices.push_back(pBase + 0); indices.push_back(pBase + 3); indices.push_back(pBase + 2);
        indices.push_back(pBase + 0); indices.push_back(pBase + 1); indices.push_back(pBase + 3);
        indices.push_back(pBase + 2); indices.push_back(pBase + 3); indices.push_back(pBase + 4);
    }

    CreateFinalMeshData(mesh, verts, indices);
}

void VegetationGenerator::GenerateTulip(Mesh& mesh, const GrassGenerationArgs& config) {
    std::vector<GrassVertex> verts;
    std::vector<i32> indices;

    f32 stemHeight = config.height;
    BuildStemAndLeaves(verts, indices, stemHeight, config.widthBase);

    // --- ACTUAL TULIP CUP PETALS (U = 10.5) ---
    // 6 Petals total (3 inner layer, 3 outer layer at 60 degrees)
    const i32 petalCount = 6;
    const f32 petalHeight = 0.225f;

    for (i32 i = 0; i < petalCount; i++) {
        f32 baseAngle = (f32)i * (2.0f * PI / (f32)petalCount);
        bool isOuter = (i % 2 == 0);

        f32 radiusOffset = isOuter ? 0.01f : 0.0f;
        f32 ca = cosf(baseAngle);
        f32 sa = sinf(baseAngle);

        f32 halfW = 0.06f;
        f32 tx = -sa * halfW;
        f32 tz =  ca * halfW;

        i32 pBase = (i32)verts.size();

        // Level 0: Cup Base
        f32 y0 = stemHeight;
        f32 r0 = 0.02f + radiusOffset;
        verts.push_back({ca * r0 - tx * 0.4f, y0, sa * r0 - tz * 0.4f,  10.5f, 0.0f});
        verts.push_back({ca * r0 + tx * 0.4f, y0, sa * r0 + tz * 0.4f,  10.5f, 0.0f});

        // Level 1: Belly (Bulging outward)
        f32 y1 = stemHeight + petalHeight * 0.45f;
        f32 r1 = 0.11f + radiusOffset;
        verts.push_back({ca * r1 - tx * 1.1f, y1, sa * r1 - tz * 1.1f,  10.5f, 0.45f});
        verts.push_back({ca * r1 + tx * 1.1f, y1, sa * r1 + tz * 1.1f,  10.5f, 0.45f});

        // Level 2: Rim (Tapering slightly inward)
        f32 y2 = stemHeight + petalHeight * 0.85f;
        f32 r2 = 0.08f + radiusOffset;
        verts.push_back({ca * r2 - tx, y2, sa * r2 - tz,  10.5f, 0.85f});
        verts.push_back({ca * r2 + tx, y2, sa * r2 + tz,  10.5f, 0.85f});

        // Level 3: Tip Point
        f32 y3 = stemHeight + petalHeight;
        f32 r3 = 0.05f + radiusOffset;
        verts.push_back({ca * r3, y3, sa * r3,  10.5f, 1.0f});

        // Quads and Tip Triangles
        indices.push_back(pBase + 0); indices.push_back(pBase + 3); indices.push_back(pBase + 2);
        indices.push_back(pBase + 0); indices.push_back(pBase + 1); indices.push_back(pBase + 3);

        indices.push_back(pBase + 2); indices.push_back(pBase + 5); indices.push_back(pBase + 4);
        indices.push_back(pBase + 2); indices.push_back(pBase + 3); indices.push_back(pBase + 5);

        indices.push_back(pBase + 4); indices.push_back(pBase + 5); indices.push_back(pBase + 6);
    }
    CreateFinalMeshData(mesh, verts, indices);
}

void VegetationGenerator::GenerateRose(Mesh& mesh, const GrassGenerationArgs& config) {
    std::vector<GrassVertex> verts;
    std::vector<i32> indices;

    const f32 stemHeight = config.height;
    BuildStemAndLeaves(verts, indices, stemHeight, 0.025f);

    // ROSE BLOOM (U = 10.5)
    // 3 Layers - Inner Core (tight), Middle Layer, Outer Layer (outwards bending)
    struct RoseLayer {
        i32 count;
        f32 radius;
        f32 height;
        f32 width;
        f32 flareOut;
    };

    RoseLayer layers[3] = {
        { 3, 0.03f, 0.20f, 0.05f, -0.01f }, // Inner Tight Core
        { 4, 0.06f, 0.18f, 0.08f,  0.03f }, // Mid Curved Layer
        { 5, 0.09f, 0.15f, 0.11f,  0.07f }  // Outer Flared Layer
    };
    f32 angleOffset = 0.0f;

    for (i32 l = 0; l < 3; l++)
    {
        RoseLayer& layer = layers[l];
        for (i32 i = 0; i < layer.count; i++)
        {
            f32 angle = angleOffset + (f32)i * (2.0f * PI / (f32)layer.count);
            f32 ca = cosf(angle);
            f32 sa = sinf(angle);

            f32 halfW = layer.width * 0.5f;
            f32 tx = -sa * halfW;
            f32 tz =  ca * halfW;

            i32 pBase = (i32)verts.size();

            // Petal Base
            f32 y0 = stemHeight;
            f32 r0 = layer.radius * 0.4f;
            verts.push_back({ca * r0 - tx * 0.5f, y0, sa * r0 - tz * 0.5f,  10.5f, 0.0f}); // 0
            verts.push_back({ca * r0 + tx * 0.5f, y0, sa * r0 + tz * 0.5f,  10.5f, 0.0f}); // 1

            // Petal Mid
            f32 y1 = stemHeight + layer.height * 0.5f;
            f32 r1 = layer.radius;
            verts.push_back({ca * r1 - tx, y1, sa * r1 - tz,  10.5f, 0.5f}); // 2
            verts.push_back({ca * r1 + tx, y1, sa * r1 + tz,  10.5f, 0.5f}); // 3

            // Petal Tip (Flaring outward depending on layer)
            f32 y2 = stemHeight + layer.height;
            f32 r2 = layer.radius + layer.flareOut;
            verts.push_back({ca * r2 - tx * 0.8f, y2, sa * r2 - tz * 0.8f,  10.5f, 1.0f}); // 4
            verts.push_back({ca * r2 + tx * 0.8f, y2, sa * r2 + tz * 0.8f,  10.5f, 1.0f}); // 5

            // Triangles
            indices.push_back(pBase + 0); indices.push_back(pBase + 3); indices.push_back(pBase + 2);
            indices.push_back(pBase + 0); indices.push_back(pBase + 1); indices.push_back(pBase + 3);
            indices.push_back(pBase + 2); indices.push_back(pBase + 5); indices.push_back(pBase + 4);
            indices.push_back(pBase + 2); indices.push_back(pBase + 3); indices.push_back(pBase + 5);

            // Shift spiral angle for the next layer
            angleOffset += 0.5f;
        }
    }
    CreateFinalMeshData(mesh, verts, indices);
}


void VegetationGenerator::GenerateProceduralFlower(Mesh& mesh, const GrassGenerationArgs& config) {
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
        verts.push_back({-halfWidth, h, zCurve, 0.0f, v});
        i32 curRight = (i32)verts.size();
        verts.push_back({halfWidth, h, zCurve, 1.0f, v});
        if (s > 0) {
            indices.push_back(prevLeft); indices.push_back(prevRight); indices.push_back(curLeft);
            indices.push_back(prevRight); indices.push_back(curRight); indices.push_back(curLeft);
        }
        prevLeft = curLeft; prevRight = curRight;
    }
    f32 tipY = config.height;
    f32 tipZ = stemTilt;
    i32 stemTipIdx = (i32)verts.size();
    verts.push_back({0.0f, tipY, tipZ, 0.5f, 1.0f});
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
        verts.push_back({fx, fy, tipZ + fz, u, v});
        if (i > 0) {
            indices.push_back(stemTipIdx);
            indices.push_back(flowerStartIdx + i);
            indices.push_back(flowerStartIdx + i - 1);
        }
    }

    CreateFinalMeshData(mesh, verts, indices);
}




static inline u8 PackNormalChannel(f32 n) {
    const f32 encoded = std::clamp(n * 0.5f + 0.5f, 0.0f, 1.0f);
    return static_cast<u8>(std::lround(encoded * 255.0f));
}

static inline void WriteUnitNormal(u8* dataPtr, i32 pixelIdx, f32 nx, f32 ny, f32 nz) {
    const f32 len = std::sqrt(nx * nx + ny * ny + nz * nz);
    const f32 invLen = (len > 1e-6f) ? (1.0f / len) : 1.0f;
    const i32 offset = pixelIdx * 3;
    dataPtr[offset + 0] = PackNormalChannel(nx * invLen);
    dataPtr[offset + 1] = PackNormalChannel(ny * invLen);
    dataPtr[offset + 2] = PackNormalChannel(nz * invLen);
}



void VegetationGenerator::GenerateBladeNormalMap(Texture& texture,
                                                    const i32 size,
                                                    const f32 tipTiltDeg,
                                                    const f32 edgeCurveDeg){
    if (size <= 0)
    {
        return;
    }

    constexpr i32 CHANNELS = 3; // Normal map 3 channels
    constexpr f32 DEG_TO_RAD = 3.14159265359f / 180.0f;
    constexpr f32 MAX_ANGLE_DEG = 85.0f;

    const f32 edgeCurveRad = std::clamp(edgeCurveDeg, 0.0f, MAX_ANGLE_DEG) * DEG_TO_RAD;
    const f32 tipTiltRad   = std::clamp(tipTiltDeg, -MAX_ANGLE_DEG, MAX_ANGLE_DEG) * DEG_TO_RAD;
    const f32 invMax       = (size > 1) ? (1.0f / static_cast<f32>(size - 1)) : 0.0f;

    const i32 vecLen = size * size * CHANNELS;
    u8* dataPtr = new u8[vecLen];

    auto PackChannel = [](f32 n) -> u8 {
        const f32 encoded = std::clamp(n * 0.5f + 0.5f, 0.0f, 1.0f);
        return static_cast<u8>(std::lround(encoded * 255.0f));
    };

    for (i32 y = 0; y < size; y++) {
        const f32 v = static_cast<f32>(y) * invMax; // 0 = base, 1 = tip
        const f32 pitch    = v * tipTiltRad;        // Gradual upward bend toward tip
        const f32 sinPitch = std::sin(pitch);
        const f32 cosPitch = std::cos(pitch);

        const i32 rowOffset = y * size;
        for (i32 x = 0; x < size; x++) {
            const f32 u      = static_cast<f32>(x) * invMax; // 0-1 left-right
            const f32 across = u * 2.0f - 1.0f;              // [-1, 1]
            const f32 yaw    = across * edgeCurveRad;
            const f32 sinYaw = std::sin(yaw);
            const f32 cosYaw = std::cos(yaw);
            // Guaranteed unit length: sin²(yaw) + cos²(yaw)*(sin²(pitch) + cos²(pitch)) == 1
            const f32 nx = sinYaw;
            const f32 ny = cosYaw * sinPitch;
            const f32 nz = cosYaw * cosPitch;
            const i32 iidx = (rowOffset + x) * CHANNELS;
            dataPtr[iidx + 0] = PackChannel(nx);
            dataPtr[iidx + 1] = PackChannel(ny);
            dataPtr[iidx + 2] = PackChannel(nz);
        }
    }

    texture.SetMultiChannelDataOfFormat(dataPtr, CHANNELS, size, size, Texture::TEX_FORMAT_NORMAL_RGB8);
}







void VegetationGenerator::GenerateTulipNormalMap(const GrassGenerationArgs& /*config*/,
                                                 Texture& texture,
                                                 const i32 size,
                                                 const f32 curvature) {
    if (size <= 0) {
        return;
    }

    constexpr i32 CHANNELS = 3;
    const f32 strength = std::clamp(curvature, 0.0f, 3.0f);
    const f32 invMax   = (size > 1) ? (1.0f / static_cast<f32>(size - 1)) : 0.0f;

    u8* dataPtr = new u8[static_cast<size_t>(size) * size * CHANNELS];

    for (i32 y = 0; y < size; y++) {
        const f32 v = static_cast<f32>(y) * invMax; // 0 = cup base, 1 = petal tip
        const f32 bellyWeight = std::sin(v * PI);
        const f32 tipT = std::clamp((v - 0.78f) / 0.22f, 0.0f, 1.0f);
        const f32 baseNy = (v - 0.45f) * 1.45f + 0.25f * tipT * tipT;

        const i32 rowOffset = y * size;
        for (i32 x = 0; x < size; x++) {
            const f32 u = static_cast<f32>(x) * invMax;
            const f32 across = u * 2.0f - 1.0f; // [-1, 1]
            const f32 cupNx  = across * (0.65f + 0.55f * bellyWeight);
            const f32 veinNx = 0.08f * std::sin(across * 6.0f * PI) * bellyWeight;

            const f32 nx = (cupNx + veinNx) * strength;
            const f32 ny = baseNy * strength;
            WriteUnitNormal(dataPtr, rowOffset + x, nx, ny, 1.0f);
        }
    }

    texture.SetMultiChannelDataOfFormat(dataPtr, CHANNELS, size, size, Texture::TEX_FORMAT_NORMAL_RGB8);
}

void VegetationGenerator::GenerateRoseNormalMap(const GrassGenerationArgs& /*config*/,
                                                Texture& texture,
                                                const i32 size,
                                                const f32 curvature) {
    if (size <= 0) {
        return;
    }

    constexpr i32 CHANNELS = 3;
    const f32 strength = std::clamp(curvature, 0.0f, 3.0f);
    const f32 invMax   = (size > 1) ? (1.0f / static_cast<f32>(size - 1)) : 0.0f;

    u8* dataPtr = new u8[static_cast<size_t>(size) * size * CHANNELS];

    for (i32 y = 0; y < size; y++) {
        const f32 v = static_cast<f32>(y) * invMax;
        const f32 midWeight = std::sin(v * PI);
        f32 rimWeight = std::clamp((v - 0.55f) / 0.45f, 0.0f, 1.0f);
        rimWeight *= rimWeight;

        const f32 baseNy = (v - 0.35f) * 0.65f + 0.75f * rimWeight;

        const i32 rowOffset = y * size;
        for (i32 x = 0; x < size; x++) {
            const f32 u = static_cast<f32>(x) * invMax;
            const f32 across = u * 2.0f - 1.0f;

            // Fanning micro-veins from petal base + soft edge ruffling along the flared rim
            const f32 fanAngle = std::atan2(across, v + 0.15f);
            const f32 veinNx   = 0.12f * std::sin(fanAngle * 14.0f) * midWeight;
            const f32 ruffleNx = 0.18f * std::sin(across * 3.0f * PI) * rimWeight;
            const f32 ruffleNy = 0.10f * std::cos(across * 3.0f * PI) * rimWeight;

            const f32 cupNx = across * (0.45f + 0.35f * midWeight);

            const f32 nx = (cupNx + veinNx + ruffleNx) * strength;
            const f32 ny = (baseNy + ruffleNy) * strength;
            WriteUnitNormal(dataPtr, rowOffset + x, nx, ny, 1.0f);
        }
    }

    texture.SetMultiChannelDataOfFormat(dataPtr, CHANNELS, size, size, Texture::TEX_FORMAT_NORMAL_RGB8);
}

void VegetationGenerator::GenerateDaisyNormalMap(const GrassGenerationArgs& config,
                                                 Texture& texture,
                                                 const i32 size,
                                                 const f32 curvature) {
    if (size <= 0) {
        return;
    }

    constexpr i32 CHANNELS = 3;
    const f32 strength = std::clamp(curvature, 0.0f, 3.0f);
    const f32 invMax   = (size > 1) ? (1.0f / static_cast<f32>(size - 1)) : 0.0f;

    u8* dataPtr = new u8[static_cast<size_t>(size) * size * CHANNELS];

    for (i32 y = 0; y < size; y++) {
        const f32 v = static_cast<f32>(y) * invMax;
        const f32 midWeight = std::sin(v * PI);
        const f32 tipTaper  = 1.0f - 0.4f * v * v;
        const f32 baseNy = (v - 0.25f) * 0.55f + 0.35f * v * v;

        const i32 rowOffset = y * size;
        for (i32 x = 0; x < size; x++) {
            const f32 u = static_cast<f32>(x) * invMax;
            const f32 across = u * 2.0f - 1.0f;

            // Rounded narrow ray petal + dual parallel grooves
            const f32 roundNx = across * 0.75f * tipTaper;
            const f32 ribNx   = 0.22f * std::sin(across * 2.0f * PI) * midWeight;

            const f32 nx = (roundNx + ribNx) * strength;
            const f32 ny = baseNy * strength;
            WriteUnitNormal(dataPtr, rowOffset + x, nx, ny, 2.0f);
        }
    }

    texture.SetMultiChannelDataOfFormat(dataPtr, CHANNELS, size, size, Texture::TEX_FORMAT_NORMAL_RGB8);
}

