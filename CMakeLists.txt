cmake_minimum_required(VERSION 3.20)

# 1. Set the vcpkg toolchain variables
if(NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "C:/Users/iremn/Desktop/lab3/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")
endif()

if(NOT VCPKG_TARGET_TRIPLET)
    set(VCPKG_TARGET_TRIPLET "x64-windows" CACHE STRING "Vcpkg target triplet")
endif()

# 2. BULLETPROOF HACK: Direct include of vcpkg toolchain. 
# This forces CMake to search in the vcpkg folder even if CLion initialized the cache without a toolchain.
include("C:/Users/iremn/Desktop/lab3/vcpkg/scripts/buildsystems/vcpkg.cmake")

project(opengl_house)

set(CMAKE_CXX_STANDARD 17)

# Find packages
find_package(assimp REQUIRED)
find_package(freetype REQUIRED)
find_package(glfw3 REQUIRED)

# Executable
add_executable(opengl_house main.cpp glad.c shader.h)

# Include paths
target_include_directories(opengl_house PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/glm"
)

# Link Libraries
target_link_libraries(opengl_house PRIVATE
        assimp::assimp
        freetype
        glfw
        opengl32.lib
)

target_link_libraries(opengl_house PRIVATE Freetype::Freetype)
