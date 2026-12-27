cmake_minimum_required(VERSION 4.2)

if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.3)
    message(FATAL_ERROR "OpenSF requires CMake 4.2.x for its version-specific experimental import std support.")
endif()

set(vcpkg_toolchain "${CMAKE_CURRENT_SOURCE_DIR}/third_party/vcpkg/scripts/buildsystems/vcpkg.cmake")
set(CMAKE_TOOLCHAIN_FILE "${vcpkg_toolchain}" CACHE FILEPATH "OpenSF dependency toolchain")
set(VCPKG_BOOTSTRAP_OPTIONS "-disableMetrics" CACHE STRING "vcpkg bootstrap options")
set(VCPKG_TARGET_TRIPLET "x64-linux-opensf" CACHE STRING "OpenSF vcpkg target triplet")
if(CMAKE_TOOLCHAIN_FILE STREQUAL vcpkg_toolchain AND NOT EXISTS "${vcpkg_toolchain}")
    find_package(Git REQUIRED)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" submodule update --init --depth 1 -- third_party/vcpkg
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endif()

# The vcpkg toolchain reads manifest features during project(), before CTest.
option(BUILD_TESTING "Build the testing tree." ON)
if(BUILD_TESTING)
    list(APPEND VCPKG_MANIFEST_FEATURES tests)
endif()

# CMake creates its standard library module targets during compiler detection.
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_compile_options(-fshort-wchar -fms-extensions -fno-builtin -fstack-protector-all
    -Wno-macro-redefined "$<$<COMPILE_LANGUAGE:CXX>:-stdlib=libc++>")
include(opensf/cmake/ImportStd.cmake)

project(OpenSF LANGUAGES C CXX)

if(CMAKE_TOOLCHAIN_FILE STREQUAL vcpkg_toolchain AND NOT VCPKG_TOOLCHAIN)
    message(FATAL_ERROR "This build directory predates the vcpkg toolchain. Reconfigure once with cmake --fresh --preset <preset>.")
endif()

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT CMAKE_C_COMPILER_ID STREQUAL "Clang"
   OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "The native build requires Linux and Clang. Use the linux-release preset.")
endif()

if(NOT CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS)
    message(FATAL_ERROR "C++23 modules require clang-scan-deps matching ${CMAKE_CXX_COMPILER}.")
endif()

if(NOT 23 IN_LIST CMAKE_CXX_COMPILER_IMPORT_STD)
    message(FATAL_ERROR "C++23 import std support was not detected. Install matching libc++ development files and run cmake --fresh --preset linux-dev.")
endif()
set(CMAKE_CXX_MODULE_STD ON)

option(OPENSF_USE_SCCACHE "Cache native C and C++ compilations with sccache" OFF)
if(OPENSF_USE_SCCACHE)
    find_program(SCCACHE_EXECUTABLE sccache REQUIRED NO_CACHE)
    set(CMAKE_C_COMPILER_LAUNCHER "${SCCACHE_EXECUTABLE}")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${SCCACHE_EXECUTABLE}")
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(UUID REQUIRED IMPORTED_TARGET uuid)
set(UUID_LIBRARY PkgConfig::UUID)
find_package(Threads REQUIRED)

include(CTest)
set(BUILD_SF_NATIVE ON)
set(OPENSF_TEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/opensf/tests")
set(LIBRARY_OUTPUT_DIR "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Only module interfaces and sources with imports need dependency scanning.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# Opt in per source: other users of these value headers still need the KTL definitions.
function(opensf_import_serialization)
    set_property(SOURCE ${ARGN} PROPERTY CXX_SCAN_FOR_MODULES ON)
    set_property(SOURCE ${ARGN} APPEND PROPERTY COMPILE_DEFINITIONS OPENSF_IMPORT_SERIALIZATION)
endfunction()

add_compile_definitions(K_UseResumable)
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:-fdelayed-template-parsing>")

find_program(SF_LLD ld.lld REQUIRED)
# Ignore PAL's Windows strsafe.lib directive on Linux.
add_link_options(-stdlib=libc++ "--ld-path=${SF_LLD}" "LINKER:--no-dependent-libraries")
add_subdirectory(src/prod)
opensf_configure_std_targets("${CMAKE_CURRENT_SOURCE_DIR}")
