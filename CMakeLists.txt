cmake_minimum_required(VERSION 3.22)
project(engine VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(ENGINE_PLATFORM "linux" CACHE STRING "Target platform: android, linux, windows")
set(ENGINE_MODE "release" CACHE STRING "Build mode: debug, release")
set(ENGINE_ARCH "x86_64" CACHE STRING "Architecture: arm64, x86_64")
option(ENGINE_BUILD_GODOT "Build Godot 4.8-stable GDExtension library (libengine_godot)" ON)
option(ENGINE_BUILD_TESTS "Build and register unit/integration tests" ON)

if(NOT MSVC)
    find_package(Threads REQUIRED)
endif()

file(GLOB MESHOPT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/meshoptimizer/*.cpp"
)

if(NOT MESHOPT_SOURCES)
    message(FATAL_ERROR "Missing vendor/meshoptimizer/*.cpp. Run .github/workflows/build.yml fetch-vendor first.")
endif()

set(ENGINE_SOURCES
    src/math.cpp
    src/mesh.cpp
    src/modeling.cpp
    src/sculpt.cpp
    src/accel.cpp
    src/anim.cpp
    src/rig.cpp
    src/scene.cpp
    src/io_obj.cpp
    src/io_gltf.cpp
    src/io_fbx.cpp
    src/api.cpp
    vendor/ufbx/ufbx.c
    vendor/ufbx_write/ufbx_write.c
    vendor/xatlas/xatlas.cpp
    ${MESHOPT_SOURCES}
)

add_library(engine_core OBJECT ${ENGINE_SOURCES})

target_include_directories(engine_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_include_directories(engine_core SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/tinybvh"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/meshoptimizer"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/cgltf"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/tinyobjloader"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/ufbx"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/ufbx_write"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/xatlas"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/stb"
)

target_compile_definitions(engine_core PRIVATE
    ENGINE_EXPORTS
    NO_THREADED_BUILDS
    NO_DOUBLE_PRECISION_SUPPORT
)

if(MSVC)
    target_compile_definitions(engine_core PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
    target_compile_options(engine_core PRIVATE
        /W3
        /utf-8
        $<$<COMPILE_LANGUAGE:CXX>:/permissive->
        $<$<CONFIG:Release>:/O2>
    )
    set_source_files_properties(
        vendor/ufbx/ufbx.c
        vendor/ufbx_write/ufbx_write.c
        vendor/xatlas/xatlas.cpp
        ${MESHOPT_SOURCES}
        PROPERTIES COMPILE_OPTIONS "/w"
    )
else()
    target_compile_options(engine_core PRIVATE
        -fvisibility=hidden
        -fstack-protector-strong
        -Wall
        -Wextra
        -Werror=return-type
        -Wno-unused-parameter
        $<$<CONFIG:Release>:-O3 -D_FORTIFY_SOURCE=2>
    )
    set_source_files_properties(
        vendor/ufbx/ufbx.c
        vendor/ufbx_write/ufbx_write.c
        vendor/xatlas/xatlas.cpp
        ${MESHOPT_SOURCES}
        PROPERTIES COMPILE_OPTIONS "-w"
    )
endif()

set(OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin/${ENGINE_PLATFORM}")

# 1. Pure C ABI shared library (standalone SDK)
add_library(engine SHARED $<TARGET_OBJECTS:engine_core>)
target_include_directories(engine PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
if(NOT MSVC)
    target_link_libraries(engine PRIVATE m Threads::Threads)
endif()
set_target_properties(engine PROPERTIES
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY "${OUT_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${OUT_DIR}"
    OUTPUT_NAME "libengine.${ENGINE_PLATFORM}.${ENGINE_MODE}.${ENGINE_ARCH}"
)

# 2. Godot 4.8-stable GDExtension shared library (self-contained)
if(ENGINE_BUILD_GODOT)
    add_library(engine_godot SHARED src/godot_bridge.cpp $<TARGET_OBJECTS:engine_core>)
    target_include_directories(engine_godot PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_include_directories(engine_godot SYSTEM PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/vendor/godot")
    target_compile_definitions(engine_godot PRIVATE ENGINE_EXPORTS)
    if(MSVC)
        target_compile_definitions(engine_godot PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
        target_compile_options(engine_godot PRIVATE /W3 /utf-8 /permissive- $<$<CONFIG:Release>:/O2>)
    else()
        target_compile_options(engine_godot PRIVATE
            -fvisibility=hidden
            -fstack-protector-strong
            -Wall -Wextra -Werror=return-type -Wno-unused-parameter
            $<$<CONFIG:Release>:-O3 -D_FORTIFY_SOURCE=2>
        )
        target_link_libraries(engine_godot PRIVATE m Threads::Threads)
    endif()
    set_target_properties(engine_godot PROPERTIES
        PREFIX ""
        LIBRARY_OUTPUT_DIRECTORY "${OUT_DIR}"
        RUNTIME_OUTPUT_DIRECTORY "${OUT_DIR}"
        OUTPUT_NAME "libengine_godot.${ENGINE_PLATFORM}.${ENGINE_MODE}.${ENGINE_ARCH}"
    )
endif()

# 3. Automated CTest suite
if(ENGINE_BUILD_TESTS AND NOT ANDROID)
    enable_testing()
    add_executable(engine_test tests/main.cpp $<TARGET_OBJECTS:engine_core>)
    target_include_directories(engine_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_definitions(engine_test PRIVATE ENGINE_EXPORTS)
    if(MSVC)
        target_compile_definitions(engine_test PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
    else()
        target_link_libraries(engine_test PRIVATE m Threads::Threads)
    endif()
    add_test(NAME engine_test COMMAND engine_test)
endif()
