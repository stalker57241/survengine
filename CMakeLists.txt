cmake_minimum_required(VERSION 3.20)


project(surv LANGUAGES C VERSION 0.1.0)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(Shaders)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SURV_DEBUG              OFF     CACHE BOOL      "Enable or disable debug build")
set(SURV_BUILD_EXAMPLES     OFF     CACHE BOOL      "Enable examples building")
set(SURV_INTERNAL_HEADERS   OFF     CACHE BOOL      "Enable internal headers. Available at '**/*.(c|h)'")
set(SURV_ENGINE_FRAMEWORK   ON      CACHE BOOL      "Enable framework mode")

set(CGLM_SHARED         OFF         CACHE BOOL      "" FORCE)
set(CGLM_STATIC         ON          CACHE BOOL      "" FORCE)
set(CGLM_USE_TEST       OFF         CACHE BOOL      "" FORCE)

#
# DEPENDENCIES
#

find_package(SDL3 REQUIRED CONFIG)
find_package(Vulkan REQUIRED)

add_subdirectory(deps/glad)
add_subdirectory(deps/cglm)
add_subdirectory(deps/stb)
add_subdirectory(deps/ecs)
add_subdirectory(src/render/external)

add_shaders(default_shaders shaders/default.vertex.glsl shaders/default.fragment.glsl)

add_library(survheaders INTERFACE)
target_include_directories(survheaders INTERFACE $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>)
if(SURV_INTERNAL_HEADERS)
    target_include_directories(survheaders INTERFACE $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src>)
endif()

add_library(survrender src/render/window.c
    src/render/render.c
    src/render/material.c
    src/render/texture.c
    src/render/ssbo.c
    src/render/buffer.c
)

target_compile_definitions(survrender PRIVATE ENGINE RENDER)

target_link_libraries(survrender PUBLIC SDL3::SDL3 Vulkan::Vulkan GPUOpen::VulkanMemoryAllocator PRIVATE survheaders gl stb::image survvma)

add_library(survcore
    src/core.c
    src/input.c)
target_compile_definitions(survcore PRIVATE ENGINE)
target_link_libraries(survcore PUBLIC default_shaders)
target_link_libraries(survcore PUBLIC survheaders survrender cglm INTERFACE freeecs)
target_link_libraries(survcore PRIVATE stb::image)
if (UNIX)
    target_link_libraries(survcore PUBLIC m)
endif()

if (SURV_ENGINE_FRAMEWORK)
    message("Engine compiled in framework mode")
    target_compile_definitions(survcore PUBLIC ENGINE_FRAMEWORK)
else()
    message("Engine compiled in library mode")
endif()
add_library(${PROJECT_NAME} ALIAS survcore)

#
# Examples
#

if ( SURV_BUILD_EXAMPLES )
    add_subdirectory(examples)
endif()