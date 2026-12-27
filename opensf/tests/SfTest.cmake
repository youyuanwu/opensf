find_package(ut 2.3.1 CONFIG REQUIRED)

# vcpkg installs the module source but exports only a header target.
get_target_property(ut_includes Boost::ut INTERFACE_INCLUDE_DIRECTORIES)
find_file(ut_module boost/ut.cppm PATHS ${ut_includes} NO_DEFAULT_PATH REQUIRED)
add_library(OpenSFTestModules STATIC "${CMAKE_CURRENT_LIST_DIR}/common/UtReporter.cpp")
set_property(TARGET OpenSFTestModules PROPERTY CXX_SCAN_FOR_MODULES ON)
set_property(TARGET OpenSFTestModules PROPERTY CXX_COMPILER_LAUNCHER "")
target_compile_options(OpenSFTestModules PRIVATE -fno-delayed-template-parsing)
target_sources(OpenSFTestModules PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS ${ut_includes} FILES "${ut_module}")

foreach(main IN ITEMS SfTestMain SfConfigTestMain SfTraceTestMain)
    add_library(${main} OBJECT "${CMAKE_CURRENT_LIST_DIR}/common/NativeTestMain.cpp")
    set_property(TARGET ${main} PROPERTY CXX_SCAN_FOR_MODULES ON)
    target_link_libraries(${main} PRIVATE OpenSFTestModules)
endforeach()
target_compile_definitions(SfConfigTestMain PRIVATE SF_TEST_LOAD_CONFIG)
target_compile_definitions(SfTraceTestMain PRIVATE SF_TEST_LOAD_CONFIG SF_TEST_LOAD_TRACING)
target_link_libraries(SfTraceTestMain PRIVATE Common)

set(fabric_common "${PROJECT_SOURCE_DIR}/src/retail/native/FabricCommon")
add_library(SfTestHost OBJECT
    "${CMAKE_CURRENT_LIST_DIR}/common/NativeTestConfig.cpp"
    ${fabric_common}/CommonRuntime.cpp
    ${fabric_common}/lib/TraceTemplates.Linux.c
    ${fabric_common}/TraceWrapper.Linux.c
    ${fabric_common}/TraceBinaryWrapper.Linux.c)
target_include_directories(SfTestHost PRIVATE "${PROJECT_SOURCE_DIR}/src/Common")
target_compile_definitions(SfTestHost PUBLIC NO_INLINE_EVENTDESCCREATE
    PRIVATE "$<$<COMPILE_LANGUAGE:C>:SF_USE_SYSTEM_LTTNG>")
target_link_libraries(SfTestHost PRIVATE Common)
set_source_files_properties("${fabric_common}/CommonRuntime.cpp" PROPERTIES CXX_SCAN_FOR_MODULES ON)
# Pull in Common's PAL startup (including SIGPIPE handling) and SF trace bridge
# before the standalone KTL tracing archive can satisfy this symbol.
target_link_options(SfTestHost INTERFACE "LINKER:--undefined=LttngTraceWrapper")

function(configure_sf_test_file input output)
    configure_file("${input}" "${output}" ${ARGN})
    cmake_path(ABSOLUTE_PATH output BASE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}" NORMALIZE)
    set_property(GLOBAL APPEND PROPERTY SF_TEST_FILES "${output}")
endfunction()

function(add_sf_test name)
    cmake_parse_arguments(test "CUSTOM_MAIN;LOAD_CONFIG;LOAD_TRACING;NO_PAL" "CONFIG" "RESCAN" ${ARGN})
    add_executable(${name} ${test_UNPARSED_ARGUMENTS})
    set_property(TARGET ${name} PROPERTY CXX_SCAN_FOR_MODULES ON)
    if(test_LOAD_TRACING)
        target_link_libraries(${name} PRIVATE SfTraceTestMain)
    elseif(test_LOAD_CONFIG)
        target_link_libraries(${name} PRIVATE SfConfigTestMain)
    elseif(NOT test_CUSTOM_MAIN)
        target_link_libraries(${name} PRIVATE SfTestMain)
    endif()
    # The static archives have mutual dependencies, including PAL -> Common -> Transport.
    set(archives ${SF_BASE_ARCHIVES} ${test_RESCAN})
    if(test_NO_PAL)
        list(REMOVE_ITEM archives Pal)
    endif()
    list(JOIN archives "," group)
    target_link_libraries(${name} PRIVATE OpenSFTestModules SfTestHost
        "$<LINK_GROUP:RESCAN,${group}>" FabricResources)
    set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
    if(NOT test_CONFIG)
        set(test_CONFIG "${name}.exe.cfg")
    endif()
    configure_sf_test_file("${test_CONFIG}" "${CMAKE_BINARY_DIR}/test/${name}.exe.cfg" COPYONLY)
    set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS ${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 60)
endfunction()
