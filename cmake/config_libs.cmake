include_guard(GLOBAL)

function(config_simple_libs)
    cmake_parse_arguments(PARSE_ARGN ARG 
    ""
    ""
    "FOLDERS;LIBS")

    foreach(FOLDER IN LISTS ARG_FOLDERS)
        add_subdirectory(${FOLDER} SYSTEM)
    endforeach()

    foreach(LIB IN LISTS ARG_LIBS)
        add_subdirectory(${OVER_LIBS_DIR}/${LIB} SYSTEM)
    endforeach()
    
endfunction()

function(config_assimp)
    set(ASSIMP_BUILD_TESTS OFF)
	set(BUILD_SHARED_LIBS OFF)

    add_subdirectory(${OVER_LIBS_DIR}/assimp SYSTEM)
endfunction()


function(config_imgui)
    set(m_imgui_dir ${OVER_LIBS_DIR}/imgui)

	set(m_sources
		imgui.cpp
		imgui_draw.cpp
		imgui_tables.cpp
		imgui_widgets.cpp
		
		backends/imgui_impl_glfw.cpp
		backends/imgui_impl_opengl3.cpp
		misc/cpp/imgui_stdlib.cpp
	)
	list(TRANSFORM m_sources PREPEND ${m_imgui_dir}/)

	set(m_root_interface
		imgui.h
	)
	list(TRANSFORM m_root_interface PREPEND ${m_imgui_dir}/)

	set(m_misc_cpp_interface
		imgui_stdlib.h
	)
	list(TRANSFORM m_misc_cpp_interface PREPEND ${m_imgui_dir}/misc/cpp/)

	set(m_impl_interface
		imgui_impl_glfw.h
		imgui_impl_opengl3.h
	)
	list(TRANSFORM m_impl_interface PREPEND ${m_imgui_dir}/backends/)

	add_library(imgui STATIC)
	target_sources(imgui
		PRIVATE ${m_sources}
		PUBLIC FILE_SET m_root_interface TYPE HEADERS BASE_DIRS ${m_imgui_dir} FILES ${m_root_interface}
		PUBLIC FILE_SET stdlib TYPE HEADERS BASE_DIRS ${m_imgui_dir}/misc/cpp FILES ${m_misc_cpp_interface}
		PUBLIC FILE_SET impl TYPE HEADERS BASE_DIRS ${m_imgui_dir}/backends FILES ${m_impl_interface}
	)
	target_link_libraries(imgui PRIVATE glfw)

	add_library(imgui::imgui ALIAS imgui)
endfunction()

function(config_stb)
    # header only library
    # do nothing
    add_library(stb INTERFACE)

    target_include_directories(stb INTERFACE ${OVER_LIBS_DIR}/stb)
endfunction()
