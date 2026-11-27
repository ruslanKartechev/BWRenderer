#define USE_TEMPERATURE_MOISTURE_TEXTURES
#include "ScriptTerrain.h"
#include <iostream>
#include "imgui.h"
#include "../Handle.h"
#include "../Material.h"
#include "../GraphicsGL.h"
#include "../Uniforms.h"
#include "../Engine.h"

#include "../Instancing.h"
#include "../NoiseGenerator.h"
#include "../VegetationGenerator.h"
#include "../Utils.h"
#include "../MyTypes.h"
#include "cglm/cglm.h"

//region Constants
constexpr f32 LightDebugScale = .25f;
constexpr i32 NoiseSizeX = 1024;
constexpr f32 GRASS_BASE_HEIGHT = 1.0f;
constexpr f32 FLOWER_HEIGHT = 1.1f;
constexpr i32 TERRAIN_WORLD_SIZE = 512;
//endregion


static MaterialHandle h_mat_Floor;
static MaterialHandle h_mat_Table;
static MaterialHandle h_mat_Metal;
static MaterialHandle h_mat_Tree;
static MaterialHandle h_mat_Terrain;

static MeshHandle hMeshTable = {};
static MeshHandle hMeshTree = {};
static MeshHandle hMeshLamp = {};

static Handle hDebugQuadUI;

const char* noiseTexName = "terrain_height_map";
const char* splatMapTexName = "terrain_splat_map";

static TextureHandle h_sandTex;
static TextureHandle h_grassTex;
static TextureHandle h_rockTex;
static TextureHandle h_snowTex;
static TextureHandle h_flowerPalette;
static TextureHandle h_WindMap;

static Handle h_grassBuffer;
static Handle h_flowerBuffer;


static bool didGenTerrain;
static f32 terrainYPositon = 0.0f;

static i32 textureOffsetX = 0;
static i32 textureOffsetY = 0;


static std::shared_ptr<InstanceBuffer> treesInstanceBuffer = std::make_shared<InstanceBuffer>();


void LoadMaterials(AssetManager& assets) {
    // Floor
    {
        Handle handleBase{};
        Handle handleNormal{};
        Texture& tex = assets.textures.GetNewObjectAndHandle(handleBase);
        Texture& texNormal = assets.textures.GetNewObjectAndHandle(handleNormal);
        assets.LoadTextureAtPath(tex, std::filesystem::path("tile_concrete.png"), true);
        assets.LoadTextureAtPath(texNormal, std::filesystem::path("tile_concrete_normal.jpg"), true);

        auto& material = assets.materials.GetNewObjectAndHandle(h_mat_Floor);
        GL_InitMaterialParametersDefault3D(material, assets);
        constexpr float c = 0.25f;
        material.SetVectorDefinition(ID_ColorTint, {c,c,c, 1.0});
        material.SetFloatDefinition(ID_Smoothness, .5f);
        material.SetFloatDefinition(ID_SSR_POWER, 1.0f);

        material.SetTextureDefinition(ID_BASE_MAP, handleBase, 0);
        material.SetTextureDefinition(ID_NORMAL_MAP, handleNormal, 1);
        material.SetVectorDefinition(ID_BASE_MAP_TO, {8.0f, 8.0f, 0.0f, 0.0f});
        GL_InitMaterialProperties(material, assets);
    }
    // Table
    {
        Handle handleBase{};
        Handle handleNormal{};
        Texture& tex = assets.textures.GetNewObjectAndHandle(handleBase);
        Texture& texNormal = assets.textures.GetNewObjectAndHandle(handleNormal);
        assets.LoadTextureAtPath(tex, std::filesystem::path("PicnicTable_MTL_baseColor.png"), true);
        assets.LoadTextureAtPath(texNormal, std::filesystem::path("PicnicTable_MTL_normal.png"), true);


        auto& material = assets.materials.GetNewObjectAndHandle(h_mat_Table);
        GL_InitMaterialParametersDefault3D(material, assets);
        material.SetVectorDefinition(ID_ColorTint, {0.75f, 0.45f, 0.45f, 1.0});
        material.SetFloatDefinition(ID_Smoothness, .25f);

        material.SetTextureDefinition(ID_BASE_MAP, handleBase, 0);
        material.SetTextureDefinition(ID_NORMAL_MAP, handleNormal, 1);
        GL_InitMaterialProperties(material, assets);
    }
    // Metallic
    {
        std::cout << "Metallic material init" << std::endl;
        auto& material = assets.materials.GetNewObjectAndHandle(h_mat_Metal);
        GL_InitMaterialParametersDefault3D(material, assets);

        material.SetFloatDefinition(ID_Smoothness, 0.8f);

        constexpr float shade = .25f;
        material.SetVectorDefinition(ID_ColorTint, {shade, shade, shade, 1.0});
        material.SetVectorDefinition(ID_BASE_MAP_TO, {1.0f, 1.0f, 0.0f, 0.0f});
        GL_InitMaterialProperties(material, assets);
    }
    // Tree mat 1
    {
        Handle handleBase{};
        Texture& tex = assets.textures.GetNewObjectAndHandle(handleBase);
        assets.LoadTextureAtPath(tex, std::filesystem::path("TAI_Atlas_1A.tga"), true);
        auto& material = assets.materials.GetNewObjectAndHandle(h_mat_Tree);
        material.shaderName = "Tree";

        material.SetFloatDefinition(ID_ALPHA_CLIP_VALUE, .5f);
        material.SetVectorDefinition(ID_ColorTint, {0.99f, 0.99f, 0.99f, 1.0});
        material.SetTextureDefinition(ID_BASE_MAP, handleBase, 0);
        GL_InitMaterialProperties(material, assets);
    }

}


void LoadMeshes(AssetManager& assets) {
    std::vector<ObjectDefinition> definitions = {};
    // Table
    {
        definitions.clear();
        assets.LoadObjectDefinitions(std::filesystem::path("picnic_table.fbx"), definitions);
        hMeshTable = definitions[0].Meshes[0];
    }
    // Tree
    {
        definitions.clear();
        assets.LoadObjectDefinitions(std::filesystem::path("TAI_Tree_03A.fbx"), definitions);
        hMeshTree = definitions[0].Meshes[0];
    }
    // Lamp
    {
        definitions.clear();
        assets.LoadObjectDefinitions(std::filesystem::path("upd_lamp.fbx"), definitions);
        hMeshLamp = definitions[0].Meshes[0];
    }
}


Handle AddNewCustomObject_SingleMesh(std::string&& name, GameScene& scene,
                    Handle hMesh, Handle hMaterial,
                    vec3 pos, vec3 rot, vec3 scale) {

    Handle hObject = scene.NewObject_SingleSubMesh(name.c_str(), hMesh, pos, rot, scale, hMaterial);
    scene.activeWorldHandles.push_back(hObject);
    return hObject;
}


void PlaceDefaultShapes(AssetManager& assets, GameScene& scene) {
    float posGeomZ = -2.5f;
    float posGeomX = -7.0f;
    float posGeomXStep = 2.5f;
   // cube 1
    {
        vec3 pos = {posGeomX, 1.0f, posGeomZ};
        vec3 rot = {0.0f, 0.0f, 0.0f};
        vec3 scale = {1.0f, 2.0f, 1.0f};
        Handle objHandle = scene.NewObject_SingleSubMesh("Cube FL", assets.meshCube, pos, rot, scale, h_mat_Metal);
        scene.activeWorldHandles.push_back(objHandle);
    }
    posGeomX += posGeomXStep;
    // cube 2
    {
        vec3 pos = {posGeomX, 0.5f, posGeomZ};
        vec3 rot = {0.0f, 0.0f, 0.0f};
        vec3 scale = {1.0f, 1.0f, 1.0f};
        Handle objHandle = scene.NewObject_SingleSubMesh("Cube RR", assets.meshCube ,pos, rot, scale, assets.materialDefault3d);
        scene.activeWorldHandles.push_back(objHandle);
    }
    posGeomX += posGeomXStep;
    // Pyramid
    {
        vec3 pos = {posGeomX, .5f, posGeomZ};
        vec3 rot = {0.0f, 0.0f, 0.0f};
        vec3 scale = {1.0f, 1.0f, 1.0f};
        Handle objHandle = scene.NewObject_SingleSubMesh("Pyramid", assets.meshPyramid, pos, rot, scale, assets.materialDefault3d);
        scene.activeWorldHandles.push_back(objHandle);
    }
    posGeomX += posGeomXStep;
    // Sphere 1
    {
        vec3 pos = {posGeomX, .5f, posGeomZ};
        vec3 rot = {0.0f, 0.0f, 0.0f};
        vec3 scale = {1.0f, 1.0f, 1.0f};
        Handle objHandle = scene.NewObject_SingleSubMesh("Sphere", assets.meshSphere, pos, rot, scale, h_mat_Metal);
        scene.activeWorldHandles.push_back(objHandle);
    }
    posGeomX += posGeomXStep;
    // Sphere 2
    {
        vec3 pos = {posGeomX, .5f, posGeomZ};
        vec3 rot = {0.0f, 0.0f, 0.0f};
        vec3 scale = {1.0f, 1.0f, 1.0f};
        Handle objHandle = scene.NewObject_SingleSubMesh("Sphere", assets.meshSphere, pos, rot, scale, assets.materialDefault3d);
        scene.activeWorldHandles.push_back(objHandle);
    }
    posGeomX += posGeomXStep;
    // Capsule
    {
        vec3 pos = {posGeomX, 1.0f, posGeomZ};
        vec3 rot = {0.0f, 0.0f, 0.0f};
        vec3 scale = {1.0f, 1.0f, 1.0f};
        Handle objHandle = scene.NewObject_SingleSubMesh("capsule", assets.meshCapsule, pos, rot, scale, assets.materialDefault3d);
        scene.activeWorldHandles.push_back(objHandle);
    }
    posGeomX += posGeomXStep;
    // Donut
    {
        vec3 pos = {posGeomX, 1.0f, posGeomZ};
        vec3 rot = {0.0f, 0.0f, 0.0f};
        vec3 scale = {1.0f, 1.0f, 1.0f};
        Handle objHandle = scene.NewObject_SingleSubMesh("donut", assets.meshDonut, pos, rot, scale, h_mat_Metal);
        scene.activeWorldHandles.push_back(objHandle);
    }
}



void UpdateTerrainYPos(GameScene& scene) {
    Terrain& terrain = scene.terrain;
    Transform& transform = scene.transforms.GetItemRef(terrain.hTransform);
    transform.position[1] = terrainYPositon;
}



void PlaceObjectsToScene(AssetManager& assets, GameScene& scene) {
    //Floor
    {
        vec3 pos = {0.0, -1.0f, 0.0f};
        vec3 rot = {0.0f, 0.0f, 0.0f};
        vec3 scale = {32.0f, 1.0f, 32.0f};
        Handle objHandle = scene.NewObject_SingleSubMesh("FloorPlane", assets.meshCube, pos, rot, scale, h_mat_Floor);
        scene.activeWorldHandles.push_back(objHandle);
        printf("Floor \n\n");
    }
}




static void UpdateGrassPlacement(GameScene& scene, AssetManager& assets) {
    if (h_grassBuffer.IsEmpty()) {
        return;
    }
    VegetationBuffer& buffer = scene.vegetationBuffers.GetItemRef(h_grassBuffer);
    Material& compMat = assets.materials.GetItemRef(buffer.computeMaterial);
    Shader& shader = assets.shaders.GetItemRef(compMat.shaderHandle);
    Transform& camTr = scene.GetCameraTransform();
    vec3 origin {};
    scene.terrain.GetVertexOriginPosition(camTr.position, origin);
    GL_UpdateFloatProperty(shader, "_TerrainSize", scene.terrain.worldSize);
    GL_UpdateVector3Property(shader, "_TerrainOrigin", origin);

}

static void GenerateFlowersCombinedMesh(CombinedMesh& uberMesh) {
    // Grass
    {
        GrassGenerationArgs config{};
        config.height = GRASS_BASE_HEIGHT;
        config.width = 0.016f;
        config.widthBase = 0.028f;
        config.stepsCount = 5;
        config.topPointXLerp = 0.7f;
        Mesh grassMesh {};
        VegetationGenerator::GenerateGrassBlade(grassMesh, config);
        Mesh_AddIntoCombined(uberMesh, grassMesh);
    }
    // Flower 1
    {
        GrassGenerationArgs config{};
        Mesh mesh {};
        config.height = FLOWER_HEIGHT;
        VegetationGenerator::GenerateTulip(mesh, config);
        Mesh_AddIntoCombined(uberMesh, mesh);
    }
    // Flower 2
    {
        GrassGenerationArgs config{};
        config.height = FLOWER_HEIGHT;
        Mesh mesh {};
        VegetationGenerator::GenerateRose(mesh, config);
        Mesh_AddIntoCombined(uberMesh, mesh);
    }
    // Flower 3
    {
        GrassGenerationArgs config{};
        config.height = FLOWER_HEIGHT;
        Mesh mesh {};
        VegetationGenerator::GenerateDaisy(mesh, config);
        Mesh_AddIntoCombined(uberMesh, mesh);
    }

}


static void InitFlowerTextures(AssetManager& assets) {
    auto& texture = assets.textures.GetNewObjectAndHandle(h_flowerPalette);
    bool didLoad = assets.LoadTextureAtPath(texture, "palette.png", true);
    if (didLoad == false) {
        std::cerr << "failed to load palette texture" << std::endl;
    }
}



static void InitWindMap(GameScene& scene, AssetManager& assets, i32 worldSize) {
    std::vector<TilingWave> waves = {
        {2, 2,   .25f, 0.25f },    // Main gust: 1 full wave across X and Y
        {4, 4,   1.5f, 1.5f },    // Medium break-up: 2 waves backwards on X, 1 on Y
    };

    Texture& windTex = assets.textures.GetNewObjectAndHandle(h_WindMap);
    i32 dim = (i32)(worldSize / 2.0f);
    windTex.SetSize(dim, dim);
    NoiseGenerator::GenerateTilingWindMap(worldSize, worldSize, windTex, waves);
    windTex.UploadNewTextureToGL();

    { // debug UI quad
        Handle uiH;
        auto& uiObj = scene.uiObjects.GetNewObjectAndHandle(uiH);
        uiObj.hMainTex = h_WindMap;
        uiObj.hMaterial = assets.materialUIQuad;
        SET_VEC2(uiObj.position, 32, 32);
        SET_VEC2(uiObj.size, 100, 100);
        scene.activeUIHandles.push_back(uiH);
    }
}



static void InitGrassAndFlowers(GameScene& scene, AssetManager& assets) {

    f32 terrainSize = TERRAIN_WORLD_SIZE;
    InitWindMap(scene, assets, terrainSize);
    // Textures
    InitFlowerTextures(assets);

    constexpr i32 GRASS_BUFFER_MAX_LEN = 1000000; // 1,000,000
    constexpr i32 COMPUTE_DISPATCH_SIZE = 4;

    VegetationBuffer& buffer = scene.vegetationBuffers.GetNewObjectAndHandle(h_grassBuffer);
    Handle renderMaterialHandle {};
    // Grass Material
    {
        auto& renderMat = assets.materials.GetNewObjectAndHandle(renderMaterialHandle);
        renderMat.shaderName = "Grass_G";
        renderMat.passCameraPosition = true;
        renderMat.passTime = true;
        renderMat.writeDepth = true;
        renderMat.renderMode = RenderMode::Opaque;
        renderMat.shaderHandle = assets.FindShaderByName("Grass_G");

        // vector4 grassColor1 = HexStrToRGBA("#41980a");
        // vector4 grassColor2 = HexStrToRGBA("#136d15");
        vector4 grassColor1 = HexStrToRGBA("#d9ff5c");
        vector4 grassColor2 = HexStrToRGBA("#fff37b");

        printf("--- grassColor1, (%f, %f, %f, %f)", grassColor1.x, grassColor1.y, grassColor1.z, grassColor1.w);
        printf("--- grassColor2, (%f, %f, %f, %f)", grassColor2.x, grassColor2.y, grassColor2.z, grassColor2.w);

        renderMat.SetVectorDefinition(ID_GrassColor1, grassColor1);
        renderMat.SetVectorDefinition(ID_GrassColor2, grassColor2);


        renderMat.SetTextureDefinition(ID_WindMap, h_WindMap, 0);
        renderMat.SetTextureDefinition(Id_ColorMap, h_flowerPalette, 1);
        renderMat.SetFloatDefinition(ID_Smoothness, 0.3);
        auto terrSizeVec = vector4(terrainSize, terrainSize, 0, 0);
        renderMat.SetVectorDefinition(ID_TerrainSize, terrSizeVec);

        GL_InitMaterialProperties(renderMat, assets);
    }
    // Mesh
    GenerateFlowersCombinedMesh(buffer.combinedMesh);

    buffer.active = true;
    buffer.name = "vegetation";
    buffer.vegetationType = VEGETATION_GRASS;
    buffer.hMaterial = renderMaterialHandle;
    // Compute shader / Material
    {
        Material& compMat = assets.materials.GetNewObjectAndHandle(buffer.computeMaterial);
        compMat.shaderHandle = assets.FindShaderByName("GrassPlacement");
        compMat.writeDepth = false;
        compMat.passCameraPosition = true;
        compMat.passTime = true;
        compMat.renderMode = RenderMode::Compute;

        compMat.SetTextureDefinition(TEX_HEIGHT_MAP, scene.terrain.hHeightMap, 0);
        compMat.SetVectorDefinition(ID_TerrainSize,
            vector4(
                scene.terrain.worldSize,
                scene.terrain.worldSize,
                scene.terrain.config.heightScale,
                0) );
        printf("\n\n-- scene.terrain.worldSize %f\n\n", scene.terrain.worldSize);
        printf("\n\n-- scene.terrain.hHeightMap %d, %d \n\n", scene.terrain.hHeightMap.index, scene.terrain.hHeightMap.generation);
        GL_InitMaterialProperties(compMat, assets);
    }
    SET_VEC3(buffer.dispatchSize, COMPUTE_DISPATCH_SIZE, COMPUTE_DISPATCH_SIZE, 1);
    GL_InitVegetationBuffer(buffer, GRASS_BUFFER_MAX_LEN);
}




static void CreateTerrainMaps(AssetManager& assets, GameScene& scene) {
    printf("Regenerating existing Terrain\n");

    UpdateTerrainYPos(scene);
    Terrain& terrain = scene.terrain;
    terrain.config.LODS = 3;
    terrain.worldSize = NoiseSizeX;
    terrain.heightData.sizeX = NoiseSizeX;
    terrain.heightData.sizeY = NoiseSizeX;
    terrain.config.octaves = 10;
    terrain.config.persistence = 0.5f;
    terrain.config.seed = 4;
    terrain.config.erosionFactor = 3.0f;
    terrain.config.rockSteepness = 2.25f;
    terrain.config.heightScale = TerrainConfig::TerrainHeightScale;

    terrain.heightData.noiseType = TerrainHeightData::TYPE_DERIVATIVES;
    terrain.heightData.sourceCenterX = textureOffsetX;
    terrain.heightData.sourceCenterY = textureOffsetY;

    terrain.biomesData.sizeX = NoiseSizeX;
    terrain.biomesData.sizeY = NoiseSizeX;
    terrain.fixTerrain = true;

    // Initialize bounds
    i32 yMin = terrain.heightData.windowMinY = (i32)(terrain.heightData.sourceCenterY - terrain.heightData.sizeY / 2);
    i32 yMax = terrain.heightData.windowMaxY = (i32)(terrain.heightData.sourceCenterY + terrain.heightData.sizeY / 2 - 1);
    i32 xMin = terrain.heightData.windowMinX = (i32)(terrain.heightData.sourceCenterX - terrain.heightData.sizeX / 2);
    i32 xMax = terrain.heightData.windowMaxX = (i32)(terrain.heightData.sourceCenterX + terrain.heightData.sizeX / 2 - 1);

    printf("[CreateTerrainMaps] Generating Height-Map \n");
    auto start = std::chrono::steady_clock::now();
    NoiseGenerator::GenerateTerrainHeightMap(terrain.heightData, terrain.config); // Generate this FIRST!
    auto end = std::chrono::steady_clock::now();
    u64 duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    printf("[CreateTerrainMaps] Height-Map duration %llu\n", duration);


    printf("[CreateTerrainMaps] Generating Biomes Map \n");
    start = std::chrono::steady_clock::now();
    NoiseGenerator::GenerateBiomsInRange(terrain.biomesData, terrain.heightData, terrain.terrainSplat, terrain.config, xMin, xMax, yMin, yMax);
    end = std::chrono::steady_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    printf("[CreateTerrainMaps] Biomes-Map duration %llu\n", duration);


    printf("[CreateTerrainMaps] Generating Splat Map \n");
    start = std::chrono::steady_clock::now();
    NoiseGenerator::GenerateSplatMapForTerrain(terrain, xMin, xMax, yMin, yMax);
    end = std::chrono::steady_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    printf("[CreateTerrainMaps] Splat-Map duration %llu\n", duration);

    Texture& noiseTexture = assets.textures.GetItemRef(terrain.hHeightMap);
    Texture& splatTexture = assets.textures.GetItemRef(terrain.hSplatMap);
    Texture& debugTex = assets.textures.GetItemRef(terrain.hDebugMap);

    noiseTexture.SetHeightMapData(terrain.heightData);
    splatTexture.SetSplatMapData(terrain.terrainSplat);

    debugTex.SetSingleChannelFloatData(terrain.heightData.slopes.data(), NoiseSizeX, NoiseSizeX); // optional

    noiseTexture.ReuploadTextureToGL(false);
    splatTexture.ReuploadTextureToGL(false);

    debugTex.ReuploadTextureToGL(false); // optional

#ifdef USE_TEMPERATURE_MOISTURE_TEXTURES
    Texture& temperatureMap = assets.textures.GetItemRef(terrain.hTemperatureMap);
    Texture& moistureMap = assets.textures.GetItemRef(terrain.hMoistureMap);
    temperatureMap.SetSingleChannelFloatData(terrain.biomesData.temperature.data(), NoiseSizeX, NoiseSizeX);
    moistureMap.SetSingleChannelFloatData(terrain.biomesData.moisture.data(), NoiseSizeX, NoiseSizeX);
    temperatureMap.ReuploadTextureToGL(false);
    moistureMap.ReuploadTextureToGL(false);
#endif
}


static void RegenerateBiomes() {
    if (!didGenTerrain) {
        return;
    }
    printf("Updating Terrain Splat map\n");
    auto& engine = *Engine::Self();
    auto& terrain = engine.scene.terrain;
    i32 yMin = terrain.heightData.windowMinY;
    i32 yMax = terrain.heightData.windowMaxY;
    i32 xMin = terrain.heightData.windowMinX;
    i32 xMax = terrain.heightData.windowMaxX;
    auto& assets = engine.assetManager;
    NoiseGenerator::GenerateBiomsInRange(terrain.biomesData, terrain.heightData, terrain.terrainSplat, terrain.config,
                                    xMin, xMax, yMin, yMax);
    NoiseGenerator::GenerateSplatMapForTerrain(terrain, xMin, xMax, yMin, yMax);

    Texture& splatTexture = assets.textures.GetItemRef(terrain.hSplatMap);
    splatTexture.SetSplatMapData(terrain.terrainSplat);
    splatTexture.ReuploadTextureToGL(false);

#ifdef USE_TEMPERATURE_MOISTURE_TEXTURES
    Texture& temperatureMap = assets.textures.GetItemRef(terrain.hTemperatureMap);
    Texture& moistureMap = assets.textures.GetItemRef(terrain.hMoistureMap);
    temperatureMap.ReuploadTextureToGL(false);
    moistureMap.ReuploadTextureToGL(false);
#endif

    if (terrain.hDebugMap.IsEmpty() == false) {
        Texture& debugTex = assets.textures.GetItemRef(terrain.hDebugMap);
        debugTex.ReuploadTextureToGL(false);
    }
}


void CreateTerrainAssets(AssetManager& assets, GameScene& scene) {
    Terrain& terrain = scene.terrain;
    Texture& noiseTexture = assets.textures.GetNewObjectAndHandle(terrain.hHeightMap);
    Texture& splatTexture = assets.textures.GetNewObjectAndHandle(terrain.hSplatMap);
    Texture& temperatureMap = assets.textures.GetNewObjectAndHandle(terrain.hTemperatureMap);
    Texture& moistureMap = assets.textures.GetNewObjectAndHandle(terrain.hMoistureMap);

    noiseTexture.SetHeightMapData(terrain.heightData);
    splatTexture.SetSplatMapData(terrain.terrainSplat);
    temperatureMap.SetSingleChannelFloatData(terrain.biomesData.temperature.data(), terrain.biomesData.sizeX, terrain.biomesData.sizeY);
    moistureMap.SetSingleChannelFloatData(terrain.biomesData.moisture.data(), terrain.biomesData.sizeX, terrain.biomesData.sizeY);

    assets.textures.GetNewObjectAndHandle(terrain.hDebugMap);

    noiseTexture.name = noiseTexName;
    splatTexture.name = splatMapTexName;

    std::filesystem::path pathSand = std::filesystem::path("Terrain/sand.jpg");
    std::filesystem::path pathGrass = std::filesystem::path("Terrain/grass.jpg");
    std::filesystem::path pathRock = std::filesystem::path("Terrain/rocks.jpg");
    std::filesystem::path pathSnow = std::filesystem::path("Terrain/snow.jpg");
    // Terrain textures
    {
        Texture& texture = assets.textures.GetNewObjectAndHandle(h_sandTex);
        assets.LoadTextureAtPath(texture, pathSand, true);
    }
    {
        Texture& texture = assets.textures.GetNewObjectAndHandle(h_grassTex);
        assets.LoadTextureAtPath(texture, pathGrass, true);
    }
    {
        Texture& texture = assets.textures.GetNewObjectAndHandle(h_rockTex);
        assets.LoadTextureAtPath(texture, pathRock, true);
    }
    {
        Texture& texture = assets.textures.GetNewObjectAndHandle(h_snowTex);
        assets.LoadTextureAtPath(texture, pathSnow, true);
    }
    // Terrain Material
    {
        auto& material = assets.materials.GetNewObjectAndHandle(h_mat_Terrain);
        material.shaderName = "Terrain_G";
        material.SetTextureDefinition(TEX_HEIGHT_MAP, terrain.hHeightMap, 0);
        material.SetTextureDefinition(TEX_SPLAT_MAP, terrain.hSplatMap, 1);
        // 4 splat map textures
        material.SetTextureDefinition(TEX_TERRAIN_TEX_1, h_sandTex, 2);
        material.SetTextureDefinition(TEX_TERRAIN_TEX_2, h_grassTex, 3);
        material.SetTextureDefinition(TEX_TERRAIN_TEX_3, h_rockTex, 4);
        material.SetTextureDefinition(TEX_TERRAIN_TEX_4, h_snowTex, 5);

        material.SetFloatDefinition(TERRAIN_HEIGHT_SCALE, TerrainConfig::TerrainHeightScale);
        material.SetFloatDefinition(ID_Smoothness, 0.01f);
        constexpr float shade = .5f;
        material.SetVectorDefinition(ID_ColorTint, {shade, shade, shade, 1.0});
        GL_InitMaterialProperties(material, assets);
        terrain.hMaterial = h_mat_Terrain;
    }

    Transform& transform = scene.transforms.GetNewObjectAndHandle(terrain.hTransform);
    Transform_Init(transform);
    SET_VEC3(transform.position, 0.0f, 0.0f, 0.0f);
    Transform_SetRotationEulerDeg(transform, 0.0, 0.0, 0.0);
    Transform_UpdateMatrices(transform);

    terrain.GenerateMeshData();
    GL_AllocateGraphicsTerrain(terrain);
}



void BuildTerrain(AssetManager& assets, GameScene& scene) {
    CreateTerrainAssets(assets, scene);
    CreateTerrainMaps(assets, scene);
}


static void CreateOrUpdateTerrain() {
    auto& engine = *Engine::Self();
    if (!didGenTerrain)
    {
        didGenTerrain = true;
        BuildTerrain(engine.assetManager, engine.scene);
    }
    else
    {
        CreateTerrainMaps(engine.assetManager, engine.scene);
    }
}



void PlaceCamera(GameScene& scene) {
    Transform& cameraTransform = scene.transforms.GetNewObjectAndHandle(scene.camera.transformHandle);

    Transform_SetWorldPosition(cameraTransform, 0.0f, 2.0f, -5.0f);
    Transform_SetRotationEulerDeg(cameraTransform, 10.0f, 0.0f, 0.0f);
    Transform_SetLocalScale(cameraTransform, 1.0f, 1.0f, 1.0f);
}



void InitSceneLights(GameScene& scene){
    Light& light = scene.mainLight;
    Transform& lightTransform = scene.transforms.GetNewObjectAndHandle(light.transformHandle);
    light.lightType = ELightType::Directional;

    vec3 pos = {0.0f, 10.0f, -20.0f};
    vec3 eulers = {0.0f, 0.0f, 0.0f};
    vec3 scale = {LightDebugScale, LightDebugScale, LightDebugScale};
    Transform_Init(lightTransform);
    Transform_SetLocalPositionRotationScale(lightTransform, pos, eulers, scale);
    Transform_RotateWorldY(lightTransform, 30.0);
    Transform_RotateLocalX(lightTransform, 50.0);
}



static void InitTreesInstanceBuffer() {
    auto& engine = *Engine::Self();
    auto& terrain = engine.scene.terrain;
    auto& terrainTransform = engine.scene.transforms.GetItemRef(engine.scene.terrain.hTransform);

    const i32 count = 900;
    const i32 entriesPerRow = 30;
    const f32 spacing = 8.0f;
    const i32 sizeZ = count / entriesPerRow;

    f32 startX = -1.0f * 0.5f * entriesPerRow  * spacing;
    f32 startZ = -1.0f * 0.5f * sizeZ  * spacing;

    auto& buffer = *treesInstanceBuffer;
    buffer.name = "Trees";
    buffer.renderData.hMesh = hMeshTree;
    buffer.renderData.hMaterial = h_mat_Tree;
    GL_AllocateGraphicsMesh(buffer.renderData, engine.assetManager);
    buffer.entries.resize(count);

    vec3 terrainOriginPosition;
    terrain.GetVertexOriginPosition(terrainTransform.position, terrainOriginPosition);
    for (size_t i = 0; i < count; i++) {
        i32 x = i % entriesPerRow;
        i32 z = (i / entriesPerRow);

        vec3 position = {
            startX + x * spacing,
            0,
            startZ + z * spacing};
        versor rotation = {0.0f, 0.0f, 0.0f, 1.0f};
        vec3 scale = {1., 1., 1.};
        glm_vec3_scale(scale, 0.01f, scale);
        Transform_UpdateMatrixOnly(buffer.entries[i].modelMatrix, position, rotation, scale);
    }
}




void AddDebugUITexture(Engine& engine, f32 size, f32 posX, f32 posY, TextureHandle textureHandle, MaterialHandle materialHandle) {
    UIObject& obj = engine.scene.uiObjects.GetNewObjectAndHandle(hDebugQuadUI);
    engine.scene.activeUIHandles.push_back(hDebugQuadUI);
    obj.hMainTex = textureHandle;
    obj.hMaterial = materialHandle;
    SET_VEC2(obj.position, posX, posY);
    SET_VEC2(obj.size, size, size);

}


void InitNoiseDebugUI(Engine& engine) {
    const f32 Size = 150;
    f32 posX = 10;
    AddDebugUITexture(engine, Size, posX, 10, engine.scene.terrain.hHeightMap, engine.assetManager.materialUIQuad);
    posX += 160.0f;
    AddDebugUITexture(engine, Size, posX, 10, engine.scene.terrain.hDebugMap, engine.assetManager.materialUIQuad);
    posX += 160.0f;
    AddDebugUITexture(engine, Size, posX, 10, engine.scene.terrain.hTemperatureMap, engine.assetManager.materialUIQuad);
    posX += 160.0f;
    AddDebugUITexture(engine, Size, posX, 10, engine.scene.terrain.hMoistureMap, engine.assetManager.materialUIQuad);
    posX += 160.0f;
}



static void UpdateSlidingTerrain() {
    auto& engine = *Engine::Self();
    auto& cam = engine.scene.GetCameraTransform();
    auto& terrain = engine.scene.terrain;
    i32 gridPosX = static_cast<f32>( static_cast<i32>(cam.position[0]) );
    i32 gridPosZ = static_cast<f32>( static_cast<i32>(cam.position[2]) );

    // printf(" [UpdateSlidingTerrain] [Frame %d] Camera Position: %f, %f \n", engine.frameCount, gridPosX, gridPosZ);
    if (terrain.isBuilt && terrain.heightData.isGenerated) {
        i32 deltaX = 0, deltaY = 0;
        i32 secMinX = 0, secMaxX = 0;
        i32 secMinY = 0, secMaxY = 0;
        terrain.CalculateDirtyStrips(gridPosX, gridPosZ,   deltaX, deltaY,   secMinX, secMaxX,   secMinY, secMaxY);
        // NoiseGenerator::GenerateAdditionalNoise(terrain.heightData, cam.position[0], cam.position[2]);

        bool didUpdate = deltaY != 0 || deltaX != 0;
        if (deltaY != 0) {
            terrain.heightData.sourceCenterY += deltaY;
            terrain.heightData.windowMinY += deltaY;
            terrain.heightData.windowMaxY += deltaY;
            NoiseGenerator::GenerateHeightForCoordinatesInRange(terrain.heightData, terrain.config,  terrain.heightData.windowMinX,  terrain.heightData.windowMaxX,   secMinY, secMaxY);
            NoiseGenerator::GenerateSplatMapForTerrain(terrain,     terrain.heightData.windowMinX, terrain.heightData.windowMaxX,   secMinY, secMaxY);
        }

        if (deltaX != 0) {
            terrain.heightData.sourceCenterX += deltaX;
            terrain.heightData.windowMinX += deltaX;
            terrain.heightData.windowMaxX += deltaX;
            NoiseGenerator::GenerateHeightForCoordinatesInRange(terrain.heightData, terrain.config,  secMinX, secMaxX,   terrain.heightData.windowMinY, terrain.heightData.windowMaxY);
            NoiseGenerator::GenerateSplatMapForTerrain(terrain,     secMinX, secMaxX,   terrain.heightData.windowMinY, terrain.heightData.windowMaxY);
        }

        if (didUpdate) {

            auto& heightTex = engine.assetManager.textures.GetItemRef(terrain.hHeightMap);
            auto& splatTex = engine.assetManager.textures.GetItemRef(terrain.hSplatMap);
#ifdef USE_TEMPERATURE_MOISTURE_TEXTURES
            auto& tempMap = engine.assetManager.textures.GetItemRef(terrain.hTemperatureMap);
            auto& moistureMap = engine.assetManager.textures.GetItemRef(terrain.hMoistureMap);
#endif
            heightTex.SetHeightMapData(terrain.heightData);
            splatTex.SetSplatMapData(terrain.terrainSplat);

            heightTex.UploadTextureRows(secMinY, secMaxY);
            heightTex.UploadTextureColumns(secMinX, secMaxX);

            splatTex.UploadTextureRows(secMinY, secMaxY);
            splatTex.UploadTextureColumns(secMinX, secMaxX);

#ifdef USE_TEMPERATURE_MOISTURE_TEXTURES
            tempMap.UploadTextureRows(secMinY, secMaxY);
            tempMap.UploadTextureColumns(secMinX, secMaxX);

            moistureMap.UploadTextureRows(secMinY, secMaxY);
            moistureMap.UploadTextureColumns(secMinX, secMaxX);
#endif
            if (terrain.hDebugMap.IsEmpty() == false) {
                engine.assetManager.textures.GetItemRef(terrain.hDebugMap).ReuploadTextureToGL(false);
            }
        }
    }
}


static bool BUILD_TERRAIN = false;
static bool BUILD_VEGETATION = true;


void ScriptTerrain::Create() {}

void ScriptTerrain::Start() {
    auto& engine = *Engine::Self();
    engine.LoadSkybox(engine.scene.skybox, "Skybox", true);

    engine.scene.terrain.worldSize = static_cast<f32>(TERRAIN_WORLD_SIZE);
    LoadMeshes(engine.assetManager);
    LoadMaterials(engine.assetManager);
    PlaceCamera(engine.scene);
    InitSceneLights(engine.scene);
    PlaceObjectsToScene(engine.assetManager, engine.scene);

    if (BUILD_TERRAIN) {
        CreateOrUpdateTerrain();
    }

    if (BUILD_VEGETATION) {
        InitGrassAndFlowers(engine.scene, engine.assetManager);
    }
    // InitNoiseDebugUI(engine);

    for (auto& handle : engine.scene.activeUIHandles) {
        if (handle.IsEmpty()) {
            continue;
        }
        auto& obj = engine.scene.uiObjects.GetItemRef(handle);
        if (obj.flags == 0) {
            GL_AllocateGUIQuad(obj);
        }
    }
}


void ScriptTerrain::GamePause() {}

void ScriptTerrain::GameResume() {}

void ScriptTerrain::Quit() {}

void ScriptTerrain::PhysicsUpdate(f32 deltaTime) {}

void ScriptTerrain::Update(f32 deltaTime) {

    auto& engine = *Engine::Self();
    if (engine.runningTime < 3) {
        return;
    }
    if (!engine.scene.terrain.fixTexture) {
        // UpdateSlidingTerrain();
    }
    // UpdateGrassPlacement(engine.scene, engine.assetManager);
}





void ScriptTerrain::GUIUpdate(f32 deltaTime) {

    auto& engine = *Engine::Self();
    auto& terrain = engine.scene.terrain;
    static bool showBiomesConfig = false;
    static bool showTerrainConfig = false;
    ImGui::Begin("World Controls");
    ImGui::Checkbox("Biomes Config",  &showBiomesConfig);
    ImGui::Checkbox("Terrain Config",  &showTerrainConfig);
    // Sliders automatically update the variables passed by reference
    if (showTerrainConfig) {
        ImGui::Separator();
        ImGui::SliderInt("LODs count",  &terrain.config.LODS, 0, 10.0);
        ImGui::SliderInt("Noise Octaves", &terrain.config.octaves, 1, 15);
        ImGui::SliderFloat("Height Scale", &terrain.config.heightScale, 1.0f, 20.0f);
        ImGui::SliderInt("Seed", &terrain.config.seed, 0, 10);
        ImGui::SliderFloat("Persistence", &terrain.config.persistence, 0.0f, 1.0f);
        ImGui::SliderFloat("Erosion Factor", &terrain.config.erosionFactor, 0.1f, 2.0f);
        ImGui::SliderFloat("Max Slope Steepness",  &terrain.config.rockSteepness, 0.0f, 5.0f);
        ImGui::SliderFloat("Y Offset", &terrainYPositon, -250.0f, 250.0f);
    }
    if (showBiomesConfig) {
        ImGui::Separator();
        ImGui::BulletText("Height Levels");
        ImGui::SliderFloat("Water Level", &terrain.config.waterLevel, -10, 300);
        ImGui::SliderFloat("Hills Level", &terrain.config.elevatedLevel, -10, 300);
        ImGui::SliderFloat("Peak Level", &terrain.config.peakLevel, -10, 300);
        ImGui::Spacing();
        ImGui::BulletText("Temperature");
        ImGui::SliderInt("temperatureMapOctaves", &terrain.config.temperatureMapOctaves, 1, 10);
        ImGui::SliderFloat("temperatureMapPersistence", &terrain.config.temperatureMapPersistence, 0.0f, 1.0f);
        ImGui::SliderInt("temperatureMapSeed", &terrain.config.temperatureMapSeed, 1, 10);
        ImGui::Spacing();
        ImGui::BulletText("Moisture");
        ImGui::SliderInt("moistureMapOctaves", &terrain.config.moistureMapOctaves, 1, 10);
        ImGui::SliderFloat("moistureMapPersistence", &terrain.config.moistureMapPersistence, 0.0f, 1.0f);
        ImGui::SliderInt("moistureMapSeed", &terrain.config.moistureMapSeed, 1, 10);
        ImGui::BulletText("Temperature Limits");
        ImGui::SliderFloat("temperatureCold", &terrain.config.temperatureCold, 0.0f, 1.f);
        ImGui::SliderFloat("temperatureNormal", &terrain.config.temperatureNormal, 0.0f, 1.0f);
        ImGui::SliderFloat("temperatureHot", &terrain.config.temperatureHot, 0.0f, 1.f);
        ImGui::Spacing();
        ImGui::BulletText("Moisture Limits");
        ImGui::SliderFloat("moistureDry", &terrain.config.moistureDry, 0.0f, 1.f);
        ImGui::SliderFloat("moistureNormal", &terrain.config.moistureNormal, 0.0f, 1.f);
        ImGui::SliderFloat("moistureWet", &terrain.config.moistureWet, 0.0f, 1.f);
    }
    ImGui::Separator();
    ImGui::Checkbox("Fix Terrain",  &terrain.fixTerrain);
    ImGui::Checkbox("Fix Texturing",  &terrain.fixTexture);
    ImGui::Separator();
    // Button returns true exactly on the frame it is clicked
    if (ImGui::Button("Generate Terrain", ImVec2(150, 30))) {
        CreateOrUpdateTerrain();
    }
    if (ImGui::Button("Regenerate Bioms", ImVec2(150, 30))) {
        RegenerateBiomes();
    }
    ImGui::End();
    UpdateTerrainYPos(engine.scene);
}

