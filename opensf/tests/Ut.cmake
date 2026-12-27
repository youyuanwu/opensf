find_package(ut 2.3.1 CONFIG REQUIRED)

# vcpkg installs the module source but exports only a header target.
get_target_property(ut_includes Boost::ut INTERFACE_INCLUDE_DIRECTORIES)
find_file(ut_module boost/ut.cppm PATHS ${ut_includes} NO_DEFAULT_PATH REQUIRED)
add_library(OpenSFTestModules STATIC "${CMAKE_CURRENT_LIST_DIR}/common/UtReporter.cpp")
set_property(TARGET OpenSFTestModules PROPERTY CXX_SCAN_FOR_MODULES ON)
set_property(TARGET OpenSFTestModules PROPERTY CXX_COMPILER_LAUNCHER "")
target_compile_options(OpenSFTestModules PRIVATE "$<$<CXX_COMPILER_ID:Clang>:-fno-delayed-template-parsing>")
target_sources(OpenSFTestModules PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS ${ut_includes} FILES "${ut_module}")
