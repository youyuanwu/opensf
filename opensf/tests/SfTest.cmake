find_package(Boost CONFIG REQUIRED)
add_library(SfBoostTestMain OBJECT "${PROJECT_SOURCE_DIR}/test/BoostUnitTest/btest.cpp")
target_compile_definitions(SfBoostTestMain PUBLIC BOOST_TEST_ENABLED)
target_link_libraries(SfBoostTestMain PUBLIC Boost::headers)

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
    cmake_parse_arguments(test "UT" "CONFIG" "RESCAN" ${ARGN})
    add_executable(${name} ${test_UNPARSED_ARGUMENTS})
    if(test_UT)
        target_link_libraries(${name} PRIVATE OpenSFTestModules)
        set_property(TARGET ${name} PROPERTY CXX_SCAN_FOR_MODULES ON)
    else()
        target_link_libraries(${name} PRIVATE SfBoostTestMain)
    endif()
    # The static archives have mutual dependencies, including PAL -> Common -> Transport.
    set(archives ${SF_BASE_ARCHIVES} ${test_RESCAN})
    list(JOIN archives "," group)
    target_link_libraries(${name} PRIVATE SfTestHost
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
