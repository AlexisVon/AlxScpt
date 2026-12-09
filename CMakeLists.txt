cmake_minimum_required(VERSION 3.16)
project(AlxScpt VERSION 2.1.2 LANGUAGES C CXX)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "AlxScpt requires a 64-bit platform.")
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_CXX_STANDARD)
    if(MSVC)
        set(CMAKE_CXX_STANDARD 14) # MSVC's lowest /std: switch is c++14
    else()
        set(CMAKE_CXX_STANDARD 11)
    endif()
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep DLLs and executables in the same output directory on Windows
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

option(ALXSCPT_SHARED "Build shared libraries (libalxbase + libalxscpt)" OFF)
option(ALXSCPT_SPLIT_BASE "Split alxbase into a separate library (implied when ALXSCPT_SHARED=ON)" OFF)
option(ALXSCPT_BUILD_EXAMPLE "Build minimal zero-dependency example" ON)

if(ALXSCPT_SHARED)
    set(ALXSCPT_SPLIT_BASE ON)
endif()

# Sources
file(GLOB ALXBASE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/alxbase/*.cpp")
set(ALXCORE_MIN_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core/afile.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core/aplatform.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core/acompress.cpp"
)
set(ALXLZ4_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/lz4/lz4.c")
file(GLOB ALXSCPT_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/alxscpt/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/alxscpt/script/*.cpp"
)

# SIMD hardware acceleration flags on x86_64
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    if(NOT MSVC)
        set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/src/alxbase/aaes.cpp"
            PROPERTIES COMPILE_OPTIONS "-maes;-mpclmul;-msse4.1")
        set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/src/alxbase/averify.cpp"
            PROPERTIES COMPILE_OPTIONS "-msha;-msse4.1;-mcrc32")
        set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/src/alxbase/ahash.cpp"
            PROPERTIES COMPILE_OPTIONS "-maes;-msse4.1")
    endif()
endif()

set(ALXSCPT_PUBLIC_INCS
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
set(ALXSCPT_PRIVATE_INCS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/alxbase"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/lz4"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/alxscpt"
)

if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/bigobj> /utf-8 $<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>)
    add_compile_definitions(NOMINMAX _CRT_SECURE_NO_WARNINGS)
endif()

set(ALXSCPT_SYS_LIBS "")
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    list(APPEND ALXSCPT_SYS_LIBS bcrypt) # BCryptGenRandom in aplatform.cpp
elseif(UNIX)
    list(APPEND ALXSCPT_SYS_LIBS pthread)
    if(ALXSCPT_SHARED)
        list(APPEND ALXSCPT_SYS_LIBS ${CMAKE_DL_LIBS})
    endif()
endif()

include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-fno-semantic-interposition ALXSCPT_HAS_NO_SEMANTIC_INTERPOSITION)

if(ALXSCPT_SPLIT_BASE)
    if(ALXSCPT_SHARED)
        set(_LIB_KIND SHARED)
    else()
        set(_LIB_KIND STATIC)
    endif()

    add_library(alxbase ${_LIB_KIND} ${ALXBASE_SOURCES})
    target_include_directories(alxbase PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_include_directories(alxbase PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/alxbase")
    set_target_properties(alxbase PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(ALXSCPT_SHARED)
        target_compile_definitions(alxbase PRIVATE ALXBASELIB_EXPORTS)
    else()
        target_compile_definitions(alxbase PUBLIC ALEXISLIB_STATIC=1)
    endif()

    add_library(alxscpt ${_LIB_KIND} ${ALXCORE_MIN_SOURCES} ${ALXLZ4_SOURCES} ${ALXSCPT_SOURCES})
    target_include_directories(alxscpt PUBLIC ${ALXSCPT_PUBLIC_INCS})
    target_include_directories(alxscpt PRIVATE ${ALXSCPT_PRIVATE_INCS})
    set_target_properties(alxscpt PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(ALXSCPT_HAS_NO_SEMANTIC_INTERPOSITION)
        target_compile_options(alxscpt PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-fno-semantic-interposition>)
    endif()
    if(ALXSCPT_SHARED)
        target_compile_definitions(alxscpt PRIVATE ALXCORELIB_EXPORTS ALXSCPTLIB_EXPORTS)
    else()
        target_compile_definitions(alxscpt PUBLIC ALEXISLIB_STATIC=1)
    endif()
    target_link_libraries(alxscpt PUBLIC alxbase PRIVATE ${ALXSCPT_SYS_LIBS})
else()
    # Mode A (default): single self-contained static archive libalxscpt.a
    add_library(alxscpt STATIC
        ${ALXBASE_SOURCES}
        ${ALXCORE_MIN_SOURCES}
        ${ALXLZ4_SOURCES}
        ${ALXSCPT_SOURCES}
    )
    target_include_directories(alxscpt PUBLIC ${ALXSCPT_PUBLIC_INCS})
    target_include_directories(alxscpt PRIVATE ${ALXSCPT_PRIVATE_INCS})
    set_target_properties(alxscpt PROPERTIES POSITION_INDEPENDENT_CODE ON)
    if(ALXSCPT_HAS_NO_SEMANTIC_INTERPOSITION)
        target_compile_options(alxscpt PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-fno-semantic-interposition>)
    endif()
    target_compile_definitions(alxscpt PUBLIC ALEXISLIB_STATIC=1)
    target_link_libraries(alxscpt PUBLIC ${ALXSCPT_SYS_LIBS})
endif()

if(ALXSCPT_BUILD_EXAMPLE)
    add_executable(alxscpt_minimal "${CMAKE_CURRENT_SOURCE_DIR}/example/minimal.cpp")
    target_link_libraries(alxscpt_minimal PRIVATE alxscpt)
endif()
