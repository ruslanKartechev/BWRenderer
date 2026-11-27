cmake_minimum_required(VERSION 3.20)
project(EngineCore C CXX)

set(CMAKE_CXX_STANDARD 23)

add_library(EngineCore STATIC
        Shader.h
        Shader.cpp
        AssetManager.h
        AssetManager.cpp
        Texture.cpp
        Texture.h
        InputSystem.cpp
        InputSystem.h
        MyTypes.h
        GameTime.cpp
        GameTime.h
        Transform.cpp
        Transform.h
        SlotsMap.h
        Mesh.h
        Mesh.cpp
        Light.h
        RenderObject.cpp
        RenderObject.h
        GameScene.cpp
        GameScene.h
        Handle.h
        GraphicsGL.cpp
        GraphicsGL.h
        Material.cpp
        Material.h
        RenderMesh.h
        Uniforms.h
        Skybox.h
        Camera.cpp
        Camera.h
        FileWatcher.h
        FileWatcher.cpp

        Engine.cpp
        Engine.h
        ProjectDefines.h
        ProjectSettings.h
        ProjectSettings.cpp
        vector4.h
        RenderMode.h
        Instancing.h
        Terrain.cpp
        Terrain.h
        NoiseGenerator.cpp
        NoiseGenerator.h
        UIObject.cpp
        UIObject.h
        TerrainHeightData.h
        SplatMapData.h
        EditorGUI.cpp
        EditorGUI.h
        ProgramWindow.cpp
        ProgramWindow.h
        Script.h

        BiomData.cpp
        BiomData.h
        Utils.cpp
        Utils.h
        TerrainConfig.cpp
        TerrainConfig.h
        ClipmapMesh.h
        VegetationGenerator.cpp
        VegetationGenerator.h
        FileParser.cpp
        FileParser.h
        FileEntry.h

        Scripts/ScriptTerrain.cpp
        Scripts/ScriptTerrain.h
        Scripts/ScriptCameraControls.cpp
        Scripts/ScriptCameraControls.h
        gameVegetationConfig.cpp
        gameVegetationConfig.h
)

target_include_directories(EngineCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Scripts")
target_include_directories(EngineCore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(EngineCore
        # System libraries
        opengl32
        gdi32
        winmm
        dwmapi
        # Subprojects
        cglm
        assimp
        glad_lib
        stb_lib
        imgui_lib
        toml_lib
)

