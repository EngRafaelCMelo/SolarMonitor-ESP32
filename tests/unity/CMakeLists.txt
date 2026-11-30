cmake_minimum_required(VERSION 3.16)
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../components/solar_core")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(solar_core_unity_tests)
