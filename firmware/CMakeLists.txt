cmake_minimum_required(VERSION 3.16)
set(COMPONENTS main)
# Set by tools/setup-idf.sh when the ESP component registry is not reachable.
if(DEFINED ENV{SB_COMPONENTS_DIR} AND NOT "$ENV{IDF_TARGET}" STREQUAL "linux")
  set(EXTRA_COMPONENT_DIRS $ENV{SB_COMPONENTS_DIR})
  list(APPEND CMAKE_MODULE_PATH $ENV{SB_COMPONENTS_DIR}/cmake_utilities)
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(soundbox)
