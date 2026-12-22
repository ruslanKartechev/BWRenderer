#define USE_TEMPERATURE_MOISTURE_TEXTURES
#include "ScriptTerrain.h"
#include <iostream>

#include "FileParser.h"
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
constexpr f32 GRASS_BASE_HEIGHT = 1.0f;
constexpr f32 FLOWER_HEIGHT = 1.1f;
constexpr i32 TERRAIN_SIZE = 512 * 3;
//endregion


static MaterialHandle h_mat_Metal;
static MaterialHandle h_mat_Tree;

static MeshHandle hMeshTable = {};
static MeshHandle hMeshTree = {};
static MeshHandle hMeshLamp = {};

static Handle h_grassBuffer;

static bool didGenTerrain;
static f32 terrainYPositon = 0.0f;

const char* proc_blade_normal_map = "proc_blade_normal_map";
const char* proc_wind_map = "proc_wind_map";
const char* proc_height_map = "proc_height_map";
const char* proc_biome_map = "proc_biome_map";
const char* proc_temp_map = "proc_temp_map";
const char* proc_moisture_map = "proc_moisture_map";
const char* proc_flower_normal_map = "proc_flower_normal_map";


static bool DO_BUILD_TERRAIN = false;
static bool DO_BUILD_GRASS = true;



static std::shared_ptr<InstanceBuffer> treesInstanceBuffer = std::make_shared<InstanceBuffer>();


static f32 debugTextureSize = 240;
static f32 debugTexturePosY = 10;
static f32 debugTexturePosX = 10;
static f32 debugTextureSpacingX = 20;
std::vector<Handle> uiHandles {};



//region Placing normal objects in the scene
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


void PlaceIsland(AssetManager& assets, GameScene& scene, f32 width, vec3 rootPos, Handle floorMatHandle) {

    auto matPole = assets.FindMaterialByName("MPole");
    auto matTable = assets.FindMaterialByName("MTable");
    vec3 tableRot = {-90.0f, 0.0f, 0.0f};
    const f32 tableScale = 0.02f;
    vec3 scaleTables = {tableScale,tableScale,tableScale};
    vec3 rot = {0.0f, 0.0f, 0.0f};
    vec3 pos = {0.0f, -width/2+1, 0.0f};
    vec3 floorScale = {width, width, width};
    const f32 poleScale = 0.015f;
    vec3 scalePole = {poleScale,poleScale,poleScale};


    glm_vec3_add(pos, rootPos, pos);
    scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Fl", assets.meshCube, pos, rot, floorScale, floorMatHandle));
    pos[1] = 1.0f;
    scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Table", hMeshTable, pos, tableRot, scaleTables, matTable));

    pos[1] = 4.0f;
    f32 hw = width / 2 -1.0f;
    vec3 c1 = {-hw, 0, hw};
    vec3 c2 = {hw, 0, hw};
    vec3 c3 = {hw, 0, -hw};
    vec3 c4 = {-hw, 0, -hw};
    glm_vec3_add(pos, c1, c1);
    glm_vec3_add(pos, c2, c2);
    glm_vec3_add(pos, c3, c3);
    glm_vec3_add(pos, c4, c4);

    scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Pole", hMeshLamp, c1, rot, scalePole, matPole));
    scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Pole", hMeshLamp, c2, rot, scalePole, matPole));
    scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Pole", hMeshLamp, c3, rot, scalePole, matPole));
    scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Pole", hMeshLamp, c4, rot, scalePole, matPole));
}


void PlaceObjectsToScene(AssetManager& assets, GameScene& scene) {
    auto matPole = assets.FindMaterialByName("MPole");
    auto matTable = assets.FindMaterialByName("MTable");
    vec3 tableRot = {-90.0f, 0.0f, 0.0f};
    const f32 tableScale = 0.02f;
    vec3 scaleTables = {tableScale,tableScale,tableScale};
    vec3 rot = {0.0f, 0.0f, 0.0f};
    vec3 pos = {0.0f, 0.0f, 0.0f};
    const f32 poleScale = 0.015f;
    vec3 scalePole = {poleScale,poleScale,poleScale};

    const f32 floorScale = 24.0f;
    SET_VEC3(pos, 0.0, -1.0f, 12.0f);
    PlaceIsland(assets, scene, floorScale, pos, assets.FindMaterialByName("MFloor1"));

    SET_VEC3(pos, -24.0, -1.0f, -12.0f);
    PlaceIsland(assets, scene, floorScale, pos, assets.FindMaterialByName("MFloor2"));

    SET_VEC3(pos, 24.0, -1.0f, -12.0f);
    PlaceIsland(assets, scene, floorScale, pos, assets.FindMaterialByName("MFloor3"));

    SET_VEC3(pos, 0.0, -1.0f, -36.0f);
    PlaceIsland(assets, scene, floorScale, pos, assets.FindMaterialByName("MReflective"));

    // Light Poles
    for (i32 i = 0; i < 20; i++) {
        SET_VEC3(pos, 0.0, 5.0f, +45.0f + i * 15.0f);
        scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Pole", hMeshLamp, pos, rot, scalePole, matPole));
    }
    // Tables
    for (i32 i = 0; i < 15; i++) {
        SET_VEC3(pos, -15.0, 0.5f, +45.0f + i * 15.0f);
        scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Table", hMeshTable, pos, tableRot, scaleTables, matTable));
        SET_VEC3(pos, +15.0, 0.5f, +45.0f + i * 15.0f);
        scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Table", hMeshTable, pos, tableRot, scaleTables, matTable));
    }
    // {
    //     vec3 erot;
    //     vec3 epos;
    //     vec3 scale;
    //     SET_VEC3(epos, 0.0, 2.8f, 10.f);
    //     SET_VEC3(erot, 0.0, 0.0f, 0.0f);
    //     SET_VEC3(scale, 1.0, 1.0f, 1.0f);
    //     scene.activeWorldHandles.push_back(scene.NewObject_SingleSubMesh("Emissive", assets.meshSphere, epos, erot, scale, assets.FindMaterialByName("MEmission")));
    // }
}

//endregion



void AddDebugUIObj(Engine& engine, TextureHandle textureHandle, MaterialHandle materialHandle, float tint) {
    Handle uiHandle {};
    UIObject& obj = engine.scene.uiObjects.GetNewObjectAndHandle(uiHandle);

    obj.hMainTex = textureHandle;
    obj.hMaterial = materialHandle;
    obj.shadeTint = tint;
    SET_VEC2(obj.position, debugTexturePosX, debugTexturePosY);
    SET_VEC2(obj.size, debugTextureSize, debugTextureSize);
    debugTexturePosX += debugTextureSize + debugTextureSpacingX;

    uiHandles.push_back(uiHandle);
    engine.scene.activeUIHandles.push_back(uiHandle);
    GL_AllocateGUIQuad(obj);
}



void UpdateTerrainYPos(GameScene& scene) {
    Terrain& terrain = scene.terrain;
    Transform& transform = scene.transforms.GetItemRef(terrain.hTransform);
    transform.position[1] = terrainYPositon;
}




static void GenerateFlowersCombinedMesh(CombinedMesh& uberMesh, Texture& normalMapAtlas) {
    constexpr i32 Count = 4;
    constexpr i32 NormalMapSize = 256;

    std::vector<Texture> normalTextures {};
    normalTextures.resize(Count);
    // Grass
    {
        GrassGenerationArgs config{};
        config.height = GRASS_BASE_HEIGHT;
        config.width = 0.016f;
        config.widthBase = 0.028f;
        config.stepsCount = 7;
        config.topPointXLerp = 0.5f;
        Mesh grassMesh {};
        VegetationGenerator::GenerateGrassBlade(grassMesh, config);
        Mesh_AddIntoCombined(uberMesh, grassMesh);
        VegetationGenerator::GenerateBladeNormalMap(normalTextures[0], NormalMapSize);
    }
    // Flower 1 GenerateTulip
    {
        GrassGenerationArgs config{};
        config.height = FLOWER_HEIGHT;
        config.width = 0.016f;
        config.widthBase = 0.028f;
        config.stepsCount = 7;
        config.topPointXLerp = 0.5f;
        Mesh mesh {};
        VegetationGenerator::GenerateTulip(mesh, config);
        Mesh_AddIntoCombined(uberMesh, mesh);
        VegetationGenerator::GenerateTulipNormalMap(config, normalTextures[1], NormalMapSize, 2);
    }
    // Flower 2 GenerateRose
    {
        GrassGenerationArgs config{};
        config.height = FLOWER_HEIGHT;
        config.width = 0.016f;
        config.widthBase = 0.028f;
        config.stepsCount = 7;
        config.topPointXLerp = 0.5f;
        Mesh mesh {};
        VegetationGenerator::GenerateRose(mesh, config);
        Mesh_AddIntoCombined(uberMesh, mesh);
        VegetationGenerator::GenerateRoseNormalMap(config, normalTextures[2], NormalMapSize, 2);
    }
    // Flower 3 GenerateDaisy
    {
        GrassGenerationArgs config{};
        config.height = FLOWER_HEIGHT;
        config.width = 0.016f;
        config.widthBase = 0.028f;
        config.stepsCount = 7;
        config.topPointXLerp = 0.5f;
        Mesh mesh {};
        VegetationGenerator::GenerateDaisy(mesh, config);
        Mesh_AddIntoCombined(uberMesh, mesh);
        VegetationGenerator::GenerateDaisyNormalMap(config, normalTextures[3], NormalMapSize, 2);
    }
    normalMapAtlas.CombineTexturesIntoAtlas(normalTextures, 2);

    normalTextures.clear();
}



static void UpdateWindMap(Engine& engine, const WindSettings& windConfig, VegetationBuffer& buffer) {
    bool isNew = false;
    Texture& texWindMap = engine.assets.textures.GetOrMakeNewItem(buffer.windMapHandle, isNew);
    if (isNew) {
        texWindMap.name = proc_wind_map;
    }
    NoiseGenerator::GenerateTilingWindMap(
                    vector2Int(windConfig.size, windConfig.size),
                    texWindMap, windConfig.waves);
    texWindMap.ReuploadTextureToGL();
}



static void OnWindUpdated(std::string path) {
    auto& engine = *Engine::Self();
    bool didRead = engine.ReadAndParseWindConfig(path);
    if (didRead) {
        if (h_grassBuffer.IsEmpty()) {
            return;
        }
        auto& vegetationBuffer = engine.scene.vegetationBuffers.GetItemRef(h_grassBuffer);
        if (engine.scene.vegetationBuffers.IsNullItem(vegetationBuffer)) {
            return;
        }
        if (!vegetationBuffer.active) {
            return;
        }
        UpdateWindMap(engine, engine.scene.windSettings, vegetationBuffer);
    }
}






static void InitGrassAndFlowers(Engine& engine) {
    constexpr i32 GRASS_BUFFER_MAX_LEN = 1000000; // 1,000,000
    constexpr i32 COMPUTE_DISPATCH_SIZE = 32;

    VegetationBuffer& buffer = engine.scene.vegetationBuffers.GetNewObjectAndHandle(h_grassBuffer);
    // Wind-waves
    {
        if (engine.scene.windSettings.waves.empty() == false) {
            std::cout << "UPDATING THIS SHIT" << std::endl;
            UpdateWindMap(engine, engine.scene.windSettings, buffer);
        }
        else {
            std::cerr << "FAILED TO GENERATION WIND MAP - THE WAVES ARRAY IS EMPTY" << std::endl;
        }
        AddDebugUIObj(*Engine::Self(), buffer.windMapHandle, engine.assets.materialUIQuadSingleChannel, 1.0);
    }
    // Normals atlas
    {
        Texture& textureNormalAtlas = engine.assets.textures.GetNewObjectAndHandle(buffer.normalsHandle);
        textureNormalAtlas.name = proc_flower_normal_map;
        GenerateFlowersCombinedMesh(buffer.combinedMesh, textureNormalAtlas);
        textureNormalAtlas.UploadNewTextureToGL();
    }
    buffer.active = true;
    buffer.name = "vegetation";
    buffer.vegetationType = VEGETATION_GRASS;
    buffer.renderMaterial = engine.LoadAndTrackMaterial("MGrass");
    buffer.computeMaterial = engine.LoadAndTrackMaterial("MGrassPlacement");
    // Mesh

    SET_VEC3(buffer.dispatchSize, COMPUTE_DISPATCH_SIZE, COMPUTE_DISPATCH_SIZE, 1);
    GL_InitVegetationBuffer(buffer, GRASS_BUFFER_MAX_LEN);
}



static void SetTerrainConfigValues(Terrain& terrain) {
    terrain.config.LODS = 3;
    terrain.config.octaves = 10;
    terrain.config.persistence = 0.5f;
    terrain.config.seed = 4;
    terrain.config.erosionFactor = 3.0f;
    terrain.config.rockSteepness = 2.25f;
    terrain.heightData.sourceCenterX = 0;
    terrain.heightData.sourceCenterY = 0;
}


static void GenerateProceduralTerrainData(AssetManager& assets, GameScene& scene) {
    printf("CreateTerrainMaps\n");
    Terrain& terrain = scene.terrain;
    UpdateTerrainYPos(scene);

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
    NoiseGenerator::GenerateBiomsInRange(terrain.biomesData, terrain.heightData, terrain.config, xMin, xMax, yMin, yMax);
    end = std::chrono::steady_clock::now();
    duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    printf("[CreateTerrainMaps] Biomes-Map duration %llu\n", duration);


    Texture& hMap = assets.textures.GetItemRef(terrain.hHeightMap);
    // Texture& splatMap = assets.textures.GetItemRef(terrain.hSplatMap);
    Texture& biomMap = assets.textures.GetItemRef(terrain.hBiomMap);

    hMap.SetSingleChannelFloatDataOfFormat(terrain.heightData.data.data(), terrain.heightData.sizeX, terrain.heightData.sizeY, Texture::TEX_FORMAT_R32);
    biomMap.SetSingleChannelFloatDataOfFormat(terrain.biomesData.biomMap.data(), terrain.biomesData.sizeX, terrain.biomesData.sizeY, Texture::TEX_FORMAT_R32);
    hMap.ReuploadTextureToGL(false);
    biomMap.ReuploadTextureToGL(false);

#ifdef USE_TEMPERATURE_MOISTURE_TEXTURES
    Texture& temperatureMap = assets.textures.GetItemRef(terrain.hTemperatureMap);
    Texture& moistureMap = assets.textures.GetItemRef(terrain.hMoistureMap);
    temperatureMap.SetSingleChannelFloatData(terrain.biomesData.temperature.data(), TERRAIN_SIZE, TERRAIN_SIZE);
    moistureMap.SetSingleChannelFloatData(terrain.biomesData.moisture.data(), TERRAIN_SIZE, TERRAIN_SIZE);
    temperatureMap.ReuploadTextureToGL(false);
    moistureMap.ReuploadTextureToGL(false);
#endif

}


// static void RegenerateBiomes() {
//     if (!didGenTerrain) {
//         return;
//     }
//     printf("Updating Terrain Bioms\n");
//     auto& engine = *Engine::Self();
//     auto& terrain = engine.scene.terrain;
//     i32 yMin = terrain.heightData.windowMinY;
//     i32 yMax = terrain.heightData.windowMaxY;
//     i32 xMin = terrain.heightData.windowMinX;
//     i32 xMax = terrain.heightData.windowMaxX;
//     auto& assets = engine.assetManager;
//     NoiseGenerator::GenerateBiomsInRange(terrain.biomesData,
//         terrain.heightData,
//         terrain.config,
//         xMin, xMax, yMin, yMax);
//
//     // NoiseGenerator::GenerateSplatMapForTerrain(terrain, xMin, xMax, yMin, yMax);
//     // Texture& splatTexture = assets.textures.GetItemRef(terrain.hSplatMap);
//     // splatTexture.SetSplatMapData(terrain.terrainSplat);
//     // splatTexture.ReuploadTextureToGL(false);
//
// #ifdef USE_TEMPERATURE_MOISTURE_TEXTURES
//     Texture& temperatureMap = assets.textures.GetItemRef(terrain.hTemperatureMap);
//     Texture& moistureMap = assets.textures.GetItemRef(terrain.hMoistureMap);
//     temperatureMap.ReuploadTextureToGL(false);
//     moistureMap.ReuploadTextureToGL(false);
// #endif
//
//     if (terrain.hDebugMap.IsEmpty() == false) {
//         Texture& debugTex = assets.textures.GetItemRef(terrain.hDebugMap);
//         debugTex.ReuploadTextureToGL(false);
//     }
// }



static void InitializeTerrain(AssetManager& assets, GameScene& scene) {
    auto& engine = *Engine::Self();
    Terrain& terrain = scene.terrain;

    terrain.worldSize = TERRAIN_SIZE;
    terrain.heightData.sizeX = TERRAIN_SIZE;
    terrain.heightData.sizeY = TERRAIN_SIZE;
    terrain.biomesData.sizeX = TERRAIN_SIZE;
    terrain.biomesData.sizeY = TERRAIN_SIZE;

    Texture& hMap = assets.textures.GetNewObjectAndHandle(terrain.hHeightMap);
    // Texture& splatTexture = assets.textures.GetNewObjectAndHandle(terrain.hSplatMap);
    Texture& biomMap = assets.textures.GetNewObjectAndHandle(terrain.hBiomMap);
    Texture& temperatureMap = assets.textures.GetNewObjectAndHandle(terrain.hTemperatureMap);
    Texture& moistureMap = assets.textures.GetNewObjectAndHandle(terrain.hMoistureMap);

    hMap.name = proc_height_map;
    // splatTexture.name = "proc_splat_map";
    biomMap.name = proc_biome_map;
    temperatureMap.name = proc_temp_map;
    moistureMap.name = proc_moisture_map;

    hMap.SetSingleChannelFloatDataOfFormat(terrain.heightData.data.data(), terrain.heightData.sizeX, terrain.heightData.sizeY, Texture::TEX_FORMAT_R32);
    // splatTexture.SetSplatMapData(terrain.terrainSplat);
    temperatureMap.SetSingleChannelFloatData(terrain.biomesData.temperature.data(), terrain.biomesData.sizeX, terrain.biomesData.sizeY);
    moistureMap.SetSingleChannelFloatData(terrain.biomesData.moisture.data(), terrain.biomesData.sizeX, terrain.biomesData.sizeY);

    // Terrain Material
    {
        auto& terrainMaterial = assets.materials.GetNewObjectAndHandle(terrain.hMaterial);
        terrainMaterial.name = "MTerrain";
        engine.ReloadMaterial(terrainMaterial);
        engine.fileWatcher.WatchFile(AssetManager::GetGlobalPathMaterial("MTerrain.toml"), [](std::string path)->void {
            std::cout << "Updated terrain material " << path << std::endl;
            auto& engine = *Engine::Self();
            engine.ReloadMaterial(engine.scene.terrain.hMaterial);
        });
    }

    Transform& transform = scene.transforms.GetNewObjectAndHandle(terrain.hTransform);
    Transform_Init(transform);
    SET_VEC3(transform.position, 0.0f, 0.0f, 0.0f);
    Transform_SetRotationEulerDeg(transform, 0.0, 0.0, 0.0);
    Transform_UpdateMatrices(transform);

    terrain.GenerateMeshData();
    GL_AllocateGraphicsTerrain(terrain);
}


bool ReadTerrainConfigFile(const std::string& path) {
    auto& engine = *Engine::Self();
    if (!engine.ReadAndParseTerrainConfig(path)) {
        SetTerrainConfigValues(engine.scene.terrain);
        return false;
    }
    return true;
}


static void CreateOrUpdateTerrain() {
    auto& engine = *Engine::Self();
    if (!didGenTerrain)
    {
        didGenTerrain = true;
        ReadTerrainConfigFile(AssetManager::GetGlobalPath("TerrainSettings.toml"));
        InitializeTerrain(engine.assets, engine.scene);
        GenerateProceduralTerrainData(engine.assets, engine.scene);

        AddDebugUIObj(engine, engine.scene.terrain.hHeightMap, engine.assets.materialUIQuadSingleChannel, 1.0f);
        AddDebugUIObj(engine, engine.scene.terrain.hTemperatureMap, engine.assets.materialUIQuadSingleChannel, 1.0f);
        AddDebugUIObj(engine, engine.scene.terrain.hMoistureMap, engine.assets.materialUIQuadSingleChannel, 1.0f);
        AddDebugUIObj(engine, engine.scene.terrain.hBiomMap, engine.assets.materialBiom, 1.0f);
    }
    else
    {
        GenerateProceduralTerrainData(engine.assets, engine.scene);
    }
}



static void OnTerrainConfigUpdated(std::string path) {
    std::cout << "On Terrain Config Updated" << std::endl;
    ReadTerrainConfigFile(path);
    auto& engine = *Engine::Self();
    auto& config = engine.scene.terrain.config;
    if (!config.dirty) {
        std::cout << "TerrainConfig not dirty, won't reload" << std::endl;
        return;
    }
    config.dirty = false;
    CreateOrUpdateTerrain();
}



void PlaceCamera(GameScene& scene) {
    Transform& cameraTransform = scene.transforms.GetNewObjectAndHandle(scene.camera.transformHandle);
    Transform_SetWorldPosition(cameraTransform, 0.0f, 5.0f, -8.0f);
    Transform_SetRotationEulerDeg(cameraTransform, 15.0f, 0.0f, 0.0f);
    Transform_SetLocalScale(cameraTransform, 1.0f, 1.0f, 1.0f);
}


void InitSceneLights(GameScene& scene){
    if (scene.sunLights.empty()) {
        scene.sunLights.emplace_back(SunLight());
    }

    SunLight& light = scene.sunLights[0];
    light.light.positionRadius = vector4(5.0, 180-20, 0, 0);
    light.light.colorIntensity = vector4(1.0,1.0,1.0, 1.02);

    const f32 radius = 8;
    const f32 intensity = 32;
    const f32 grid = 10;
    const i32 gridSize = 12;

    scene.pointLights.clear();
    for (i32 y = 0; y < gridSize; y++) {

        for (i32 x = 0; x < gridSize; x++) {

            auto pos = vector4(
                grid*x - grid*(gridSize/2),
                3,
                grid*y,
                radius);

            scene.pointLights.emplace_back(GPUPointLight(pos, vector4(1.0, 0.7, 0.8, intensity)));
        }

    }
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
    GL_AllocateGraphicsMesh(buffer.renderData, engine.assets);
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
            // NoiseGenerator::GenerateSplatMapForTerrain(terrain,     terrain.heightData.windowMinX, terrain.heightData.windowMaxX,   secMinY, secMaxY);
        }

        if (deltaX != 0) {
            terrain.heightData.sourceCenterX += deltaX;
            terrain.heightData.windowMinX += deltaX;
            terrain.heightData.windowMaxX += deltaX;
            NoiseGenerator::GenerateHeightForCoordinatesInRange(terrain.heightData, terrain.config,  secMinX, secMaxX,   terrain.heightData.windowMinY, terrain.heightData.windowMaxY);
            // NoiseGenerator::GenerateSplatMapForTerrain(terrain,     secMinX, secMaxX,   terrain.heightData.windowMinY, terrain.heightData.windowMaxY);
        }

        if (didUpdate) {

            auto& hMap = engine.assets.textures.GetItemRef(terrain.hHeightMap);
            // auto& splatTex = engine.assetManager.textures.GetItemRef(terrain.hSplatMap);
#ifdef USE_TEMPERATURE_MOISTURE_TEXTURES
            auto& tempMap = engine.assets.textures.GetItemRef(terrain.hTemperatureMap);
            auto& moistureMap = engine.assets.textures.GetItemRef(terrain.hMoistureMap);
#endif

            hMap.SetSingleChannelFloatDataOfFormat(terrain.heightData.data.data(), terrain.heightData.sizeX, terrain.heightData.sizeY, Texture::TEX_FORMAT_R32);

            // splatTex.SetSplatMapData(terrain.terrainSplat);

            hMap.UploadTextureRows(secMinY, secMaxY);
            hMap.UploadTextureColumns(secMinX, secMaxX);

            // splatTex.UploadTextureRows(secMinY, secMaxY);
            // splatTex.UploadTextureColumns(secMinX, secMaxX);

#ifdef USE_TEMPERATURE_MOISTURE_TEXTURES
            tempMap.UploadTextureRows(secMinY, secMaxY);
            tempMap.UploadTextureColumns(secMinX, secMaxX);

            moistureMap.UploadTextureRows(secMinY, secMaxY);
            moistureMap.UploadTextureColumns(secMinX, secMaxX);
#endif
            if (terrain.hDebugMap.IsEmpty() == false) {
                engine.assets.textures.GetItemRef(terrain.hDebugMap).ReuploadTextureToGL(false);
            }
        }
    }
}





void ScriptTerrain::Create() {}



void ScriptTerrain::Start() {
    auto& engine = *Engine::Self();
    engine.LoadSkybox(engine.scene.skybox, "MSkybox", true);
    engine.scene.terrain.worldSize = static_cast<f32>(TERRAIN_SIZE);

    engine.LoadAndTrackMaterial("MDefault");

    engine.LoadAndTrackMaterial("MFloor1");
    engine.LoadAndTrackMaterial("MFloor2");
    engine.LoadAndTrackMaterial("MFloor3");
    engine.LoadAndTrackMaterial("MReflective");

    engine.LoadAndTrackMaterial("MPole");
    engine.LoadAndTrackMaterial("MTable");
    engine.LoadAndTrackMaterial("MEmission");

    LoadMeshes(engine.assets);

    PlaceCamera(engine.scene);
    InitSceneLights(engine.scene);
    PlaceObjectsToScene(engine.assets, engine.scene);

    engine.fileWatcher.WatchFile(AssetManager::GetGlobalPath("TerrainSettings.toml"), OnTerrainConfigUpdated);
    engine.fileWatcher.WatchFile(AssetManager::GetGlobalPath("WindSettings.toml"), OnWindUpdated);

    if (DO_BUILD_TERRAIN) {
        CreateOrUpdateTerrain();
    }

    if (DO_BUILD_GRASS) {
        OnWindUpdated(AssetManager::GetGlobalPath("WindSettings.toml"));
        InitGrassAndFlowers(engine);
    }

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
    if (!engine.scene.terrain.config.fixTexture) {
        UpdateSlidingTerrain();
    }
    // UpdateGrassPlacement(engine.scene, engine.assetManager);
}





void ScriptTerrain::GUIUpdate(f32 deltaTime) {

    auto& engine = *Engine::Self();
    UpdateTerrainYPos(engine.scene);
}

