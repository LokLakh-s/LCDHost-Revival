cmake_minimum_required(VERSION 3.21)

# The version of LCDHost: packaging/release/package.sh checks the release tag
# against it.
project(LCDHost VERSION 0.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)
# Headers next to the sources, for the code uic generates (promoted widgets).
set(CMAKE_INCLUDE_CURRENT_DIR ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets Network Xml)

option(LH_BUILD_TESTS "Build the unit tests (tests/)" OFF)

include(cmake/LCDHost.cmake)

add_subdirectory(linkdata)
add_subdirectory(codeleap)
add_subdirectory(applications)
add_subdirectory(plugins)

if(LH_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
