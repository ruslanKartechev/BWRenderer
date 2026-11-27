cmake_minimum_required(VERSION 3.20)
project(RenderGL C CXX)

set(CMAKE_CXX_STANDARD 23)

add_library(assimp SHARED IMPORTED)
set_target_properties(assimp PROPERTIES IMPORTED_LOCATION_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/assimp/release/assimp-vc143-mt.dll")
set_target_properties(assimp PROPERTIES IMPORTED_LOCATION_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/assimp/debug/assimp-vc143-mt.dll")
set_target_properties(assimp PROPERTIES IMPORTED_IMPLIB_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/assimp/release/assimp-vc143-mt.lib")
set_target_properties(assimp PROPERTIES IMPORTED_IMPLIB_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/assimp/debug/assimp-vc143-mt.lib")
target_include_directories(assimp INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/assimp")


add_subdirectory("cglm")
add_subdirectory("glad")
add_subdirectory("imgui")
add_subdirectory("stb")
add_subdirectory("toml")
add_subdirectory("EngineCore")


add_executable(RenderGL WIN32 EngineCore/main.cpp)



target_link_libraries(RenderGL
        # System libraries
        opengl32
        gdi32
        winmm
        # Subprojects
        cglm
        assimp
        glad_lib
        stb_lib
        imgui_lib
        toml_lib
        # The main engine core
        EngineCore
)


if (WIN32)
    add_custom_command(
            TARGET RenderGL POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_RUNTIME_DLLS:RenderGL>"
            "$<TARGET_FILE_DIR:RenderGL>"
            COMMAND_EXPAND_LISTS
    )
endif()

