cmake_minimum_required(VERSION 3.10)

project(triangletest LANGUAGES C VERSION 1.0.0)

# add_subdirectory(../../ deps/surv)

add_executable(triangletest "loader.c")
target_link_libraries(triangletest PRIVATE surv)

add_custom_command(TARGET triangletest POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/triangle.vertex.glsl"
        "${CMAKE_CURRENT_SOURCE_DIR}/triangle.fragment.glsl"
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/testpic.png"
        "$<TARGET_FILE_DIR:triangletest>"
)