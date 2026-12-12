# Builds SDL3 we can package that shit up so we dont have to fetch and compile them every time

cmake_minimum_required(VERSION 3.14)
project(nuclearrt-prebuilt-deps C CXX)

set(NUCLEARRT_RUNTIME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${NUCLEARRT_RUNTIME_DIR}/cmake")

set(NUCLEARRT_BUILDING_PREBUILT_DEPS ON)
include(${NUCLEARRT_RUNTIME_DIR}/cmake/platform_setup.cmake)
include(${NUCLEARRT_RUNTIME_DIR}/cmake/dependencies.cmake)
include(${NUCLEARRT_RUNTIME_DIR}/cmake/backend_sdl3_setup.cmake)

# Store version we built so the output app can check if it matches
nuclearrt_prebuilt_versions(SDL3 _versions)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/nuclearrt-deps-versions.txt" "${_versions}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/nuclearrt-deps-versions.txt" DESTINATION .)
