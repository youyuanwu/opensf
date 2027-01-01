find_package(ut 2.3.1 CONFIG REQUIRED)

# The standalone OS build and the SF test package run the same contracts.
set(OPENSF_OS_TESTS Os)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" OR WIN32)
    list(APPEND OPENSF_OS_TESTS Os.AsyncFile Os.BlockFile Os.IpcEvent "Os.${CMAKE_SYSTEM_NAME}")
endif()

# vcpkg installs the module source but exports only a header target.
get_target_property(ut_includes Boost::ut INTERFACE_INCLUDE_DIRECTORIES)
add_library(OpenSFTestModules STATIC "${CMAKE_CURRENT_LIST_DIR}/common/UtReporter.cpp")
set_property(TARGET OpenSFTestModules PROPERTY CXX_SCAN_FOR_MODULES ON)
set_property(TARGET OpenSFTestModules PROPERTY CXX_COMPILER_LAUNCHER "")
set_property(TARGET OpenSFTestModules PROPERTY OPENSF_EAGER_TEMPLATES ON)
if(WIN32)
    target_link_libraries(OpenSFTestModules PRIVATE Boost::ut)
    target_sources(OpenSFTestModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_CURRENT_LIST_DIR}/common" FILES "${CMAKE_CURRENT_LIST_DIR}/common/Ut.Windows.cppm")
else()
    find_file(ut_module boost/ut.cppm PATHS ${ut_includes} NO_DEFAULT_PATH REQUIRED)
    target_sources(OpenSFTestModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS ${ut_includes} FILES "${ut_module}")
endif()
