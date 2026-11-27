cmake_minimum_required(VERSION 3.13)
project(glad_lib C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED YES)
set(DEFAULT_BUILD_TYPE "Release")

add_library(glad_lib STATIC
        include/glad/glad.h
        include/KHR/khrplatform.h
        src/glad.c
)

target_include_directories(glad_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(glad_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_include_directories(glad_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include/glad")
