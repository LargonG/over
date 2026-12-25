project(owlet CXX)

include(import_libs)

set(CACHE{OWLET_LIBS_DIR} TYPE PATH HELP "Path to owlet dependency libs" VALUE ${CMAKE_CURRENT_SOURCE_DIR}/libs)

function(config_glad2)
    add_subdirectory(${OWLET_LIBS_DIR}/glad2)
endfunction()

git_submodule(FOLDER ${OWLET_LIBS_DIR}/glad2)
config_glad2()

add_library(${PROJECT_NAME} STATIC)
add_library(over::${PROJECT_NAME} ALIAS ${PROJECT_NAME})

set_target_properties(
    ${PROJECT_NAME}
    PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
)

if(MSVC)
    target_compile_options(
        ${PROJECT_NAME}
        PRIVATE /W4 /WX
    )
else()
    target_compile_options(
        ${PROJECT_NAME}
        PRIVATE -Wall -Wextra -Wpedantic -Werror
    )
endif()


set(p_core
    os/desktop.cpp
    os/monitor.cpp
    os/window.cpp
    
    gl/context.cpp
    gl/buffer.cpp
    gl/texture.cpp
    gl/frame_buffer.cpp
    gl/vertex_array.cpp
    gl/state.cpp
    gl/layout.cpp
    gl/shader.cpp
    gl/program.cpp

    gl/targets/buffer_target.cpp
    gl/targets/uniform_buffer.cpp
    
    gl/utils/material.cpp

    engine/app.cpp
    engine/scene.cpp

    3d/orthogonal_camera.cpp
    3d/shape.cpp
    3d/camera.cpp
    3d/transform.cpp

    controllers/fpv_controller.cpp

    objects/camera.cpp

    debug/gl.cpp
    debug/log.cpp

    utils/files.cpp
    utils/stb_image_impl.cpp
)
list(TRANSFORM p_core PREPEND "src/owlet/")

file(GLOB_RECURSE p_headers "include/*.h")

target_sources(
    ${PROJECT_NAME}
    PRIVATE ${p_core}
    PRIVATE FILE_SET headers TYPE HEADERS FILES ${p_headers}
)
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include/)

target_link_libraries(
    ${PROJECT_NAME}
    PUBLIC fmt::fmt
    PUBLIC glad::glad2
    PUBLIC glfw
    PUBLIC glm::glm
    PUBLIC stb
    # PRIVATE assimp::assimp
)


add_subdirectory(examples)
