cmake_minimum_required(VERSION 3.10)


project(stb LANGUAGES C)

add_library(image image.c)
target_include_directories(image PUBLIC $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>)
add_library(${PROJECT_NAME}::image ALIAS image)
