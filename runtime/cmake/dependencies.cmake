
include(${CMAKE_CURRENT_LIST_DIR}/dependency_versions.cmake)

# SDL3 deps are bundled with the installer if the user installs the zig toolchain
set(NUCLEARRT_PREBUILT_DEPS "" CACHE PATH "Installed prebuilt dependencies to use when they match")

#get the versions of the prebuilt dependencies
function(nuclearrt_prebuilt_versions backend outVar)
    if(backend STREQUAL "SDL3")
        set(${outVar} "SDL3 ${NUCLEARRT_SDL3_TAG}
SDL3_image ${NUCLEARRT_SDL3_IMAGE_TAG}
SDL3_ttf ${NUCLEARRT_SDL3_TTF_TAG}
glew ${NUCLEARRT_GLEW_TAG}
revision ${NUCLEARRT_SDL3_DEPS_REVISION}
" PARENT_SCOPE)
    else()
        set(${outVar} "" PARENT_SCOPE)
    endif()
endfunction()

if(NUCLEARRT_PREBUILT_DEPS AND NOT NUCLEARRT_BUILDING_PREBUILT_DEPS)
    file(TO_CMAKE_PATH "${NUCLEARRT_PREBUILT_DEPS}" _prebuilt_dir)
    nuclearrt_prebuilt_versions(${PLATFORM_BACKEND} _expected_versions)
    set(_prebuilt_versions_file "${_prebuilt_dir}/nuclearrt-deps-versions.txt")

    set(_prebuilt_versions "")
    if(EXISTS "${_prebuilt_versions_file}")
        file(READ "${_prebuilt_versions_file}" _prebuilt_versions)
        string(REPLACE "\r" "" _prebuilt_versions "${_prebuilt_versions}")
    endif()

    if(_expected_versions STREQUAL "")
        message(STATUS "No prebuilt dependencies for the ${PLATFORM_BACKEND} backend, building them from source")
    elseif(_prebuilt_versions STREQUAL _expected_versions)
        message(STATUS "Using prebuilt dependencies from ${_prebuilt_dir}")
        list(APPEND CMAKE_PREFIX_PATH "${_prebuilt_dir}")
        list(APPEND CMAKE_FIND_ROOT_PATH "${_prebuilt_dir}")
    else()
        message(STATUS "Prebuilt dependencies in ${_prebuilt_dir} were built from other versions, building them from source")
        message(STATUS "  prebuilt:\n${_prebuilt_versions}  needed:\n${_expected_versions}")
    endif()
endif()

include(FetchContent)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "" FORCE)
if(DEFINED ENV{NUCLEARRT_DEPS_CACHE} AND NOT "$ENV{NUCLEARRT_DEPS_CACHE}" STREQUAL "")
    set(_default_deps_cache "$ENV{NUCLEARRT_DEPS_CACHE}")
else()
    set(_default_deps_cache "${CMAKE_SOURCE_DIR}/build/deps")
endif()
set(NUCLEARRT_DEPS_CACHE "${_default_deps_cache}" CACHE PATH "Folder for downloaded dependencies")
file(TO_CMAKE_PATH "${NUCLEARRT_DEPS_CACHE}" NUCLEARRT_DEPS_CACHE_DIR)

# some submodules have > 260 characters in their path
if(CMAKE_HOST_WIN32)
    if(DEFINED ENV{GIT_CONFIG_COUNT} AND NOT "$ENV{GIT_CONFIG_COUNT}" STREQUAL "")
        set(_git_cfg_index "$ENV{GIT_CONFIG_COUNT}")
    else()
        set(_git_cfg_index 0)
    endif()
    set(ENV{GIT_CONFIG_KEY_${_git_cfg_index}} "core.longpaths")
    set(ENV{GIT_CONFIG_VALUE_${_git_cfg_index}} "true")
    math(EXPR _git_cfg_count "${_git_cfg_index} + 1")
    set(ENV{GIT_CONFIG_COUNT} "${_git_cfg_count}")
endif()

function(include_dependency libName gitURL gitTag)
    set(srcDir "${NUCLEARRT_DEPS_CACHE_DIR}/${libName}-${gitTag}")
    set(completeMarker "${srcDir}.complete")
    set(markerContent "${gitURL} ${gitTag} ${ARGN}\n")

    set(submoduleArgs)
    if(ARGN)
        set(submoduleArgs GIT_SUBMODULES ${ARGN})
    endif()

    set(isComplete FALSE)
    if(EXISTS "${completeMarker}")
        file(READ "${completeMarker}" existingMarker)
        if(existingMarker STREQUAL markerContent)
            set(isComplete TRUE)
        endif()
    endif()

    if(isComplete)
        string(TOUPPER "${libName}" upperName)
        set(FETCHCONTENT_SOURCE_DIR_${upperName} "${srcDir}")
    else()
        file(REMOVE "${completeMarker}")
    endif()

    FetchContent_Declare(${libName}
            GIT_REPOSITORY ${gitURL}
            GIT_TAG        ${gitTag}
            GIT_SHALLOW    TRUE
            GIT_PROGRESS   TRUE
            ${submoduleArgs}
            SOURCE_DIR     "${srcDir}"
    )

    FetchContent_MakeAvailable(${libName})

    if(NOT isComplete)
        file(WRITE "${completeMarker}" "${markerContent}")
    endif()
endfunction()
