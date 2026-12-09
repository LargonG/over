cmake_minimum_required (VERSION 3.20..3.31)

project(over CXX)

if (POLICY CMP0140)
    cmake_policy(SET CMP0140 NEW)
else()
    message(FATAL_ERROR "Nah, we don't support it, install newer cmake version'")
endif()

if (POLICY CMP0079)
    cmake_policy(SET CMP0079 NEW)
endif()

# Catch only C++ standard exceptions
add_compile_options(/EHsc)

list(APPEND CMAKE_MODULE_PATH
    "${CMAKE_CURRENT_LIST_DIR}/cmake"
)

include(import_libs)
include(config_libs)

set(CACHE{OVER_LIBS_DIR} TYPE PATH HELP "Path to libs directory" VALUE "${CMAKE_SOURCE_DIR}/libs")

git_submodules(FOLDERS
    ${OVER_LIBS_DIR}/fmt
    ${OVER_LIBS_DIR}/glfw
    ${OVER_LIBS_DIR}/glm
    ${OVER_LIBS_DIR}/glad

    ${OVER_LIBS_DIR}/assimp
    ${OVER_LIBS_DIR}/imgui
    ${OVER_LIBS_DIR}/stb
)

config_simple_libs(LIBS
    fmt
    glfw
    glm
    glad
)

config_assimp()
config_imgui()
config_stb()

add_subdirectory(core)
add_subdirectory(engine)
add_subdirectory(basics)
add_subdirectory(fractal)
add_subdirectory(lighting)
add_subdirectory(models)
add_subdirectory(morphing)
add_subdirectory(features)
add_subdirectory(atmosphere)

add_subdirectory(owlet)
add_subdirectory(shadow-mapping)
