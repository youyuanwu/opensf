cmake_minimum_required(VERSION 4.5)

set(vcpkg_toolchain "${CMAKE_CURRENT_SOURCE_DIR}/third_party/vcpkg/scripts/buildsystems/vcpkg.cmake")
set(CMAKE_TOOLCHAIN_FILE "${vcpkg_toolchain}" CACHE FILEPATH "OpenSF dependency toolchain")
set(VCPKG_BOOTSTRAP_OPTIONS "-disableMetrics" CACHE STRING "vcpkg bootstrap options")
# The vcpkg toolchain reads manifest features during project(), before CTest.
if(CMAKE_HOST_WIN32)
    set(VCPKG_TARGET_TRIPLET "x64-windows" CACHE STRING "OpenSF vcpkg target triplet")
    set(VCPKG_MANIFEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/opensf/vcpkg/windows-ktl")
    list(APPEND VCPKG_OVERLAY_PORTS "${CMAKE_CURRENT_SOURCE_DIR}/opensf/vcpkg/ports/stdexec")
    option(BUILD_TESTING "Build the testing tree." OFF)
else()
    set(VCPKG_TARGET_TRIPLET "x64-linux-opensf" CACHE STRING "OpenSF vcpkg target triplet")
    option(BUILD_TESTING "Build the testing tree." ON)
endif()
if(BUILD_TESTING)
    list(APPEND VCPKG_MANIFEST_FEATURES tests)
endif()
if(VCPKG_TARGET_TRIPLET STREQUAL "x64-linux-opensf")
    list(APPEND VCPKG_OVERLAY_PORTS "${CMAKE_CURRENT_SOURCE_DIR}/opensf/vcpkg/linux-ports")
    list(REMOVE_DUPLICATES VCPKG_OVERLAY_PORTS)
endif()
function(opensf_init_submodule path)
    find_package(Git REQUIRED)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" submodule update --init --depth 1 -- "${path}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endfunction()

if(CMAKE_TOOLCHAIN_FILE STREQUAL vcpkg_toolchain AND NOT EXISTS "${vcpkg_toolchain}")
    opensf_init_submodule(third_party/vcpkg)
endif()
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ssc/CMakeLists.txt")
    opensf_init_submodule(third_party/ssc)
endif()

# Match the standard library module and its consumers during compiler detection.
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_HOST_WIN32)
    add_compile_options(-fshort-wchar -fms-extensions -fno-builtin -fstack-protector-all
        -Wno-macro-redefined "$<$<COMPILE_LANGUAGE:CXX>:-stdlib=libc++>")
    include(opensf/cmake/ImportStd.cmake)
endif()

project(OpenSF LANGUAGES C CXX)

if(CMAKE_TOOLCHAIN_FILE STREQUAL vcpkg_toolchain AND NOT VCPKG_TOOLCHAIN)
    message(FATAL_ERROR "This build directory predates the vcpkg toolchain. Reconfigure once with cmake --fresh --preset <preset>.")
endif()

if(NOT CMAKE_C_COMPILER_ID STREQUAL "Clang" OR NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "OpenSF requires Clang. On Windows, run cmake --fresh --preset windows-ktl to select clang-cl.")
endif()
if(NOT CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS)
    message(FATAL_ERROR "C++23 modules require clang-scan-deps matching ${CMAKE_CXX_COMPILER}.")
endif()

find_package(Threads REQUIRED)
include(CTest)
set(BUILD_SF_NATIVE ON)
set(OPENSF_TEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/opensf/tests")
set(LIBRARY_OUTPUT_DIR "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Only module interfaces and sources with imports need dependency scanning.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

if(WIN32)
    if(NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" OR NOT CMAKE_GENERATOR MATCHES "^Ninja")
        message(FATAL_ERROR "Windows KTL requires clang-cl and Ninja. Use the windows-ktl preset in an x64 developer prompt.")
    endif()
    # CMake adds -TP even for .cppm inputs, where the module map supplies -x c++-module.
    string(REPLACE " -TP " " " CMAKE_CXX_COMPILE_OBJECT "${CMAKE_CXX_COMPILE_OBJECT}")
elseif(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "The full native build requires Linux. Use the linux-release preset.")
endif()

if(NOT CMAKE_CXX_STDLIB_MODULES_JSON)
    message(FATAL_ERROR "C++23 import std support was not detected. Install matching standard library modules and reconfigure with --fresh.")
endif()

if(WIN32)
    set(SSC_ENABLE_TLS_SCHANNEL ON)
else()
    set(SSC_ENABLE_TLS_OPENSSL ON)
endif()
add_subdirectory(third_party/ssc)

add_compile_definitions(K_UseResumable)
if(WIN32)
    set(Ktlcore ktlcore)
    set(lib_KtlLoggerShimUnify KtlLoggerShimUnify)
    set(lib_Serialization Serialization)
    if(BUILD_TESTING)
        include("${OPENSF_TEST_DIR}/Ut.cmake")
    endif()
    add_subdirectory(opensf)
    add_subdirectory(src/prod/ktl)
    add_subdirectory(src/prod/src/ktllogger/sys/ktlshim)
    add_subdirectory(src/prod/src/ktllogger/init)
    add_subdirectory(src/prod/shared/serialization)
    return()
endif()

option(OPENSF_USE_SCCACHE "Cache native C and C++ compilations with sccache" OFF)
if(OPENSF_USE_SCCACHE)
    find_program(SCCACHE_EXECUTABLE sccache REQUIRED NO_CACHE)
    set(CMAKE_C_COMPILER_LAUNCHER "${SCCACHE_EXECUTABLE}")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${SCCACHE_EXECUTABLE}")
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(ICU_UC REQUIRED IMPORTED_TARGET icu-uc)

# Parse native value types eagerly in targets that still use delayed parsing.
function(opensf_eager_sources)
    set_property(SOURCE ${ARGN} PROPERTY CXX_SCAN_FOR_MODULES ON)
    set_property(SOURCE ${ARGN} APPEND PROPERTY COMPILE_OPTIONS -fno-delayed-template-parsing)
endfunction()

find_program(SF_LLD ld.lld REQUIRED)
add_link_options(-stdlib=libc++ "--ld-path=${SF_LLD}")
add_subdirectory(src/prod)
opensf_configure_legacy_templates("${CMAKE_CURRENT_SOURCE_DIR}/src/prod")
