cmake_minimum_required(VERSION 3.22)
project(aoi_engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(AOI_PLATFORM "linux" CACHE STRING "Target platform: android, linux, windows, macos")
set(AOI_TARGET "template_release" CACHE STRING "Target configuration: template_debug or template_release")
set(AOI_ARCH "x86_64" CACHE STRING "Target architecture: arm64 or x86_64")

set(NATIVE_SOURCES
    src/core/bmesh.cpp
    src/core/mesh_store.cpp
    src/core/modeling.cpp
    src/core/sculpt.cpp
    src/accel/bvh.cpp
    src/io/mesh_io.cpp
    src/abi/gdext.cpp
    src/abi/kernel.cpp
    src/abi/entry.cpp
    vendor/meshoptimizer/allocator.cpp
    vendor/meshoptimizer/indexgenerator.cpp
    vendor/meshoptimizer/vcacheoptimizer.cpp
    vendor/meshoptimizer/vfetchoptimizer.cpp
    vendor/meshoptimizer/simplifier.cpp
    vendor/meshoptimizer/spatialorder.cpp
)

add_library(aoi SHARED ${NATIVE_SOURCES})

target_include_directories(aoi PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/tinybvh"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/meshoptimizer"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/cgltf"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/tinyobjloader"
)

if(MSVC)
    target_compile_options(aoi PRIVATE /W3 /permissive-)
    if(AOI_TARGET STREQUAL "template_release")
        target_compile_options(aoi PRIVATE /O2 /DNDEBUG)
    endif()
else()
    target_compile_options(aoi PRIVATE
        -fvisibility=hidden
        -fstack-protector-strong
        -Wall
        -Wextra
        -Werror=return-type
        -Wno-unused-parameter
    )
    if(AOI_TARGET STREQUAL "template_release")
        target_compile_options(aoi PRIVATE -O3 -DNDEBUG -D_FORTIFY_SOURCE=2)
    endif()
    if(AOI_PLATFORM STREQUAL "android" AND AOI_ARCH STREQUAL "arm64")
        target_compile_definitions(aoi PRIVATE TINYBVH_USE_NEON)
    endif()
endif()

set(OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../bin/${AOI_PLATFORM}")
set_target_properties(aoi PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY "${OUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${OUT_DIR}"
    OUTPUT_NAME "libaoi.${AOI_PLATFORM}.${AOI_TARGET}.${AOI_ARCH}"
)
