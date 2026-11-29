# SPDX-License-Identifier: BSD-3-Clause
# Copyright (c) 2025 - Present Romain Augier
# All rights reserved.

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64|i.86)$")
    set(GRAPHITI_X86 ON)
else()
    set(GRAPHITI_X86 OFF)
endif()

function(set_target_options target_name)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        if(${ADDRSAN})
            target_compile_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=address>)
            target_link_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=address>)
        endif()

        if(${LEAKSAN})
            target_compile_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=leak>)
            target_link_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=leak>)
        endif()

        if(${UBSAN})
            target_compile_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=undefined>)
            target_link_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=undefined>)
        endif()

        if(${THREADSAN})
            target_compile_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=thread>)
            target_link_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=thread>)
        endif()

        set(COMPILE_OPTIONS -D_FORTIFY_SOURCES=2 -pipe -Wall -pedantic-errors $<$<CONFIG:Release,RelWithDebInfo>:-O3>)

        if(GRAPHITI_X86)
            list(APPEND COMPILE_OPTIONS -mavx2 -mfma)
        endif()

        target_compile_options(${target_name} PRIVATE ${COMPILE_OPTIONS})
    elseif(CMAKE_C_COMPILER_ID STREQUAL "GNU")
        if(${ADDRSAN})
            target_compile_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=address>)
            target_link_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=address>)
        endif()

        if(${LEAKSAN})
            target_compile_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=leak>)
            target_link_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=leak>)
        endif()

        if(${UBSAN})
            target_compile_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=undefined>)
            target_link_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=undefined>)
        endif()

        if(${THREADSAN})
            target_compile_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=thread>)
            target_link_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:-fsanitize=thread>)
        endif()

        set(COMPILE_OPTIONS -D_FORTIFY_SOURCES=2 -pipe -Wall -pedantic-errors -rdynamic $<$<CONFIG:Release,RelWithDebInfo>:-O3 -ftree-vectorizer-verbose=2>)

        if(GRAPHITI_X86)
            list(APPEND COMPILE_OPTIONS -mveclibabi=svml -mavx2 -mfma)
        endif()

        target_compile_options(${target_name} PRIVATE ${COMPILE_OPTIONS})
    elseif(CMAKE_C_COMPILER_ID STREQUAL "Intel")
        message(FATAL_ERROR "Intel C Compiler is not supported")
    elseif(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
        if(GRAPHITI_X86)
            include(find_avx)
        endif()

        if(${ADDRSAN})
            target_compile_options(${target_name} PRIVATE $<$<CONFIG:Debug,RelWithDebInfo>:/fsanitize=address>)
        endif()

        # 4710 is "Function not inlined", we don't care it pollutes more than tells useful information about the code
        # 5045 is "Compiler will insert Spectre mitigation for memory load if /Qspectre switch specified", again we don't care
        # 4324 is " structure was padded due to alignment specifier", again we don't care (it appears only in HashSet::Bucket for now)
        # 4146 is " unary minus operator applied to unsigned type", again we don't care (it appears only in lsb_u64)
        set(COMPILE_OPTIONS /W4 /wd4710 /wd5045 /wd4324 /wd4146 /utf-8 ${AVX_FLAGS} /Zi
                            $<$<CONFIG:Release,RelWithDebInfo>:/O2 /GF /Ot /Oy /GT /GL /Oi /Gm->
                            $<$<CONFIG:Debug>:/Ob0>)

        target_compile_options(${target_name} PRIVATE ${COMPILE_OPTIONS})

        # 4300 is "ignoring '/INCREMENTAL' because input module contains ASAN metadata", and we do not care
        target_link_options(${target_name} PRIVATE /ignore:4300 /NODEFAULTLIB:library $<$<CONFIG:Debug,RelWithDebInfo>:/PROFILE /OPT:NOREF>)
    endif()

    # Provides the macro definition DEBUG_BUILD
    target_compile_definitions(${target_name} PRIVATE $<$<CONFIG:Debug>:DEBUG_BUILD>)
endfunction()
