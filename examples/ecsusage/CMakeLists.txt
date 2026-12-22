cmake_minimum_required(VERSION 3.10)

project(ecsusage LANGUAGES C VERSION 0.1.0)

add_executable(${PROJECT_NAME} loader.c scene.c)
target_link_libraries(${PROJECT_NAME} PRIVATE surv)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/plane.vertex.glsl"
        "${CMAKE_CURRENT_SOURCE_DIR}/plane.fragment.glsl"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
)
