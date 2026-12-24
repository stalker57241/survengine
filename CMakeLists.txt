cmake_minimum_required(VERSION 3.10)


project(surv LANGUAGES C CXX VERSION 0.1.0)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SURV_DEBUG          OFF         CACHE BOOL      "Enable or disable debug build")
set(SURV_BUILD_EXAMPLES OFF         CACHE BOOL      "Enable examples building")

set(CGLM_SHARED         OFF         CACHE BOOL      "" FORCE)
set(CGLM_STATIC         ON          CACHE BOOL      "" FORCE)
set(CGLM_USE_TEST       OFF         CACHE BOOL      "" FORCE)

#
# DEPENDENCIES
#

find_package(SDL3 REQUIRED CONFIG)
find_package(Vulkan REQUIRED)
find_package(VulkanMemoryAllocator REQUIRED CONFIG)

add_subdirectory(deps/glad)
add_subdirectory(deps/cglm)
add_subdirectory(deps/stb)
add_subdirectory(deps/ecs)

add_library(surv_headers INTERFACE)
target_include_directories(surv_headers INTERFACE $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>)

add_library(render src/render/window.c
    src/render/render.c
    src/render/renderobject.c
    src/render/shader.c
    src/render/shaderprogram.c
    src/render/texture.c
    src/render/ssbo.c
    src/render/util.c
    src/render/vma.cpp
)
if ( SURV_DEBUG )
    target_compile_definitions(render PRIVATE SHADER_DEBUG)
    target_compile_definitions(render PRIVATE PROGRAM_DEBUG)
endif()

target_compile_definitions(render PRIVATE ENGINE RENDER)

target_link_libraries(render PUBLIC SDL3::SDL3 Vulkan::Vulkan GPUOpen::VulkanMemoryAllocator PRIVATE surv_headers gl stb::image)

add_library(core src/core.c)
target_compile_definitions(core PRIVATE ENGINE)
target_link_libraries(core PUBLIC surv_headers render cglm INTERFACE freeecs)

if (UNIX)
    target_link_libraries(core PUBLIC m)
endif()

add_library(${PROJECT_NAME} ALIAS core)

#
# Examples
#

if ( SURV_BUILD_EXAMPLES )
    add_subdirectory(examples)
endif()