include_guard(GLOBAL)

find_package(Git REQUIRED)

function(git_submodules)
    cmake_parse_arguments(PARSE_ARGN ARG
        "VERBOSE"
        ""
        "FOLDERS"
    )

    foreach(FOLDER IN LISTS ARG_FOLDERS)
        git_submodule(FOLDER "${FOLDER}" ${ARG_VERBOSE})
    endforeach()
    
endfunction()

function(git_submodule)
    cmake_parse_arguments(PARSE_ARGN ARG
        "VERBOSE"
        "FOLDER"
        ""
        )
    
    if (ARG_VERBOSE)
        message(STATUS "Checking for ${ARG_FOLDER} git submodule...")
    endif()
    execute_process(
        COMMAND ${GIT_EXECUTABLE} submodule status -- ${ARG_FOLDER}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        INPUT_FILE NUL
        OUTPUT_VARIABLE GIT_RESULT
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    string(STRIP "${GIT_RESULT}" GIT_RESULT)

    if (GIT_RESULT MATCHES "^-")
        if (VERBOSE)    
            message(STATUS "Fetching ${ARG_FOLDER} submodule...")
        endif()

        execute_process(
            COMMAND ${GIT_EXECUTABLE} submodule update --init --recursive -- ${ARG_FOLDER}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            INPUT_FILE NUL
            RESULT_VARIABLE GIT_RESULT
        )

        if (NOT GIT_RESULT EQUAL 0)
            message(FATAL_ERROR "Failed to fetch ${ARG_FOLDER} git submodule")
        else()
            message(STATUS "Fetched ${ARG_FOLDER} git submodule")
        endif()
    else()
        message(STATUS "Git submodule ${ARG_FOLDER} already fetched: ${GIT_RESULT}")
    endif()
endfunction()
