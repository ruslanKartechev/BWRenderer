# imgui/CMakeLists.txt
cmake_minimum_required(VERSION 3.20)
set(DEFAULT_BUILD_TYPE "Release")

add_library(toml_lib INTERFACE toml.hpp)
target_include_directories(toml_lib INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
