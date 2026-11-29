# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2025 - Present Romain Augier
# All rights reserved.

# python

cmake_minimum_required(VERSION 3.18)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Python 3.10
             COMPONENTS Interpreter Development.Module
             OPTIONAL_COMPONENTS Development.SABIModule
             REQUIRED)

add_subdirectory(${PROJECT_SOURCE_DIR}/ext/nanobind ${CMAKE_CURRENT_BINARY_DIR}/nanobind)

nanobind_add_module(_graphiti
                    STABLE_ABI
                    NB_STATIC
                    src/graphiti_python.cpp
                    src/graphiti_impl.c)

target_include_directories(_graphiti PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_compile_definitions(_graphiti PRIVATE GRAPHITI_VERSION="${PROJECT_VERSION}")

set_source_files_properties(src/graphiti_impl.c PROPERTIES LANGUAGE C)
set_property(SOURCE src/graphiti_impl.c PROPERTY C_STANDARD 99)

nanobind_add_stub(_graphiti_stub
                  MODULE _graphiti
                  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/_graphiti.pyi
                  PYTHON_PATH $<TARGET_FILE_DIR:_graphiti>
                  MARKER_FILE ${CMAKE_CURRENT_BINARY_DIR}/py.typed
                  DEPENDS _graphiti)

install(TARGETS _graphiti LIBRARY DESTINATION graphiti)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/_graphiti.pyi ${CMAKE_CURRENT_BINARY_DIR}/py.typed DESTINATION graphiti)
