# ATLAS_VERSION: the environment's ATLAS_VERSION, else the highest vX.Y.Z tag
# reachable from HEAD, else the commit date as 0.0.YYYYMMDD.

if(DEFINED ENV{ATLAS_VERSION} AND NOT "$ENV{ATLAS_VERSION}" STREQUAL "")
    set(ATLAS_VERSION "$ENV{ATLAS_VERSION}")
    return()
endif()

find_package(Git QUIET)
if(GIT_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} tag --list "v[0-9]*" --merged HEAD --sort=-version:refname
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE _atlas_tags
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(_atlas_tags)
        string(REPLACE "\n" ";" _atlas_tags "${_atlas_tags}")
        list(GET _atlas_tags 0 _atlas_tag)
        string(REGEX REPLACE "^v" "" ATLAS_VERSION "${_atlas_tag}")
    else()
        execute_process(
            COMMAND ${GIT_EXECUTABLE} log -1 --format=%cd --date=format:0.0.%Y%m%d
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
            OUTPUT_VARIABLE ATLAS_VERSION
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
    endif()
    # Re-run configure when tags or HEAD move.
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --path-format=absolute --git-common-dir
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE _atlas_git_dir
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(_atlas_git_dir AND EXISTS "${_atlas_git_dir}/HEAD")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_atlas_git_dir}/HEAD")
        if(EXISTS "${_atlas_git_dir}/packed-refs")
            set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_atlas_git_dir}/packed-refs")
        endif()
    endif()
endif()

if(NOT ATLAS_VERSION)
    set(ATLAS_VERSION "0.0.0")
endif()
