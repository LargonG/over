cmake_minimum_required(VERSION 3.20..)

set(p_prj shadow-mapping)
project(${p_prj} CXX)

add_executable(${p_prj}-exe)

set_target_properties(
    ${p_prj}-exe
    PROPERTIES
        CXX_STANDARD 20
)

if(MSVC)
    target_compile_options(
        ${p_prj}-exe
        PRIVATE /W4 /WX
    )
else()
    target_compile_options(
        ${p_prj}-exe
        PRIVATE -Wall -Wextra -Wpedantic -Werror
    )
endif()

# .h files no need to update, when .cpp files are not
file(GLOB_RECURSE p_headers "include/*.h")

set(p_sources
    main.cpp
    app.cpp
    shadow_scene.cpp
)
list(TRANSFORM p_sources PREPEND "src/cpp/")

file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}/src/glsl" "${CMAKE_CURRENT_BINARY_DIR}/glsl" SYMBOLIC)
file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}/resources" "${CMAKE_CURRENT_BINARY_DIR}/resources" SYMBOLIC)

target_sources(${p_prj}-exe
    PRIVATE ${p_sources}
    PRIVATE FILE_SET headers TYPE HEADERS FILES ${p_headers}
)
target_include_directories(${p_prj}-exe PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/)

target_link_libraries(
    ${p_prj}-exe
    PRIVATE over::owlet
)
