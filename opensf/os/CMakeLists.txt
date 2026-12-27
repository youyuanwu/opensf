cmake_minimum_required(VERSION 4.2)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(CMAKE_CXX_EXTENSIONS OFF)
    if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
        include(../cmake/ImportStd.cmake)
        add_link_options(-stdlib=libc++)
    else()
        set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "d0edc3af-4c50-42ea-a356-e2862fe7a444")
    endif()
    project(OpenSFOs LANGUAGES CXX)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_MODULE_STD ON)
    include(CTest)
endif()

find_package(asio CONFIG REQUIRED)
find_package(reproc++ CONFIG REQUIRED)
find_package(unofficial-whereami CONFIG REQUIRED)
# The pinned whereami target does not publish its include directory.
find_path(WHEREAMI_INCLUDE_DIR whereami.h REQUIRED)

add_library(opensf_os_module STATIC)
add_library(opensf::os_module ALIAS opensf_os_module)
target_compile_features(opensf_os_module PUBLIC cxx_std_23)
# Do not inherit the SF/PAL include directories from src/prod.
set_target_properties(opensf_os_module PROPERTIES
    INCLUDE_DIRECTORIES "${WHEREAMI_INCLUDE_DIR}"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    CXX_COMPILER_LAUNCHER ""
    CXX_SCAN_FOR_MODULES ON)
target_compile_options(opensf_os_module PRIVATE "$<$<CXX_COMPILER_ID:Clang>:-fno-delayed-template-parsing>")
set(modules "${CMAKE_CURRENT_SOURCE_DIR}/../modules")
target_sources(opensf_os_module
    PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${modules}" FILES
        "${modules}/os.cppm"
        "${modules}/os/diagnostics.cppm"
        "${modules}/os/environment.cppm"
        "${modules}/os/error.cppm"
        "${modules}/os/identity.cppm"
        "${modules}/os/process.cppm"
        "${modules}/os/system.cppm"
    PRIVATE Environment.cpp Error.cpp RunProcess.cpp System.cpp)
target_link_libraries(opensf_os_module PRIVATE asio::asio reproc++ unofficial::whereami::whereami)
if(WIN32)
    set(backend windows)
    target_compile_definitions(opensf_os_module PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(opensf_os_module PRIVATE advapi32 netapi32 shell32 ole32 uuid)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR APPLE)
    set(backend posix)
else()
    message(FATAL_ERROR "No opensf.os backend for ${CMAKE_SYSTEM_NAME}")
endif()
target_sources(opensf_os_module PRIVATE
    ${backend}/Diagnostics.cpp ${backend}/Environment.cpp ${backend}/Error.cpp ${backend}/Identity.cpp
    ${backend}/Process.cpp ${backend}/System.cpp)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND BUILD_TESTING)
    include(../tests/Ut.cmake)
    add_executable(OpenSF.Os.Test ../tests/common/Os.Test.cpp)
    target_link_libraries(OpenSF.Os.Test PRIVATE OpenSFTestModules opensf::os_module)
    add_test(NAME OpenSF.Os.Test COMMAND OpenSF.Os.Test)
    set_tests_properties(OpenSF.Os.Test PROPERTIES TIMEOUT 15)
endif()
