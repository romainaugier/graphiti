# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2025 - Present Romain Augier
# All rights reserved.

# tests

include(target_options)

file(GLOB_RECURSE TEST_FILES test*.c)

foreach(TEST_FILE ${TEST_FILES})
    get_filename_component(TEST_NAME ${TEST_FILE} NAME_WLE)

    message(STATUS "Adding graphiti test: ${TEST_NAME}")

    add_executable(${TEST_NAME} ${TEST_FILE})
    set_target_options(${TEST_NAME})

set_target_properties(${TEST_NAME} PROPERTIES C_STANDARD 99)

    add_test(${TEST_NAME} ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${TEST_NAME})
endforeach()

# When building with address sanitizer on Windows, we need to copy the
# clang asan dll to the runtime directory otherwise the dll can't be found
if(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    get_filename_component(CL_DIR ${CMAKE_C_COMPILER} DIRECTORY)

    set(ASAN_DLL_COPY_COMMAND
        ${CMAKE_COMMAND} -E copy_if_different ${CL_DIR}/clang_rt.asan_dynamic-x86_64.dll $<TARGET_FILE_DIR:${TEST_NAME}>)

    add_custom_command(TARGET ${TEST_NAME} POST_BUILD
                       COMMAND "$<$<BOOL:ADDRSAN>:${ASAN_DLL_COPY_COMMAND}>"
                       COMMAND_EXPAND_LISTS)
endif()
