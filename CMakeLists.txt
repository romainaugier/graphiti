# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2025 - Present Romain Augier
# All rights reserved.

# root

cmake_minimum_required(VERSION 3.15)

project(graphiti VERSION 0.1.0 LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

option(RUN_TESTS "Build and run tests for graphiti library" ON)
option(BUILD_PYTHON "Build the graphiti Python bindings" OFF)
option(ADDRSAN "Use address sanitizer when building and running tests" ON)
option(LEAKSAN "Use leak sanitizer when building and running tests" OFF)
option(UBSAN "Use ub sanitizer when building and running tests" OFF)
option(THREADSAN "Use thread sanitizer when building and running tests" OFF)

include_directories("${CMAKE_SOURCE_DIR}/include")

if(RUN_TESTS)
    message(STATUS "RUN_TESTS enabled, building and running tests")
    enable_testing()

    if(ADDRSAN)
        message(STATUS "Building tests using address sanitizer")
    endif()

    if(LEAKSAN)
        message(STATUS "Building tests using leak sanitizer")
    endif()

    if(UBSAN)
        message(STATUS "Building tests using ub sanitizer")
    endif()

    if(THREADSAN)
        message(STATUS "Building tests using thread sanitizer")
    endif()

    add_subdirectory(tests)
endif()

if(BUILD_PYTHON OR SKBUILD)
    message(STATUS "Building graphiti Python bindings")
    enable_language(CXX)
    add_subdirectory(python)
endif()
