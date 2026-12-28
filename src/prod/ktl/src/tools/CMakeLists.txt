include_directories("./inc")
add_definitions(-DTESTNAME=L"NA")
if (BUILD_SF_NATIVE)
    add_subdirectory(tests/userlib)
    add_subdirectory(tests/kbufferuser)
    add_subdirectory(tests/kchecksumuser)
    add_subdirectory(tests/knodetableuser)
    add_subdirectory(tests/kvolumenamespace)
    add_test(NAME KBuffer COMMAND ${exe_KBufferUserTests})
    add_test(NAME KChecksum COMMAND ${exe_KChecksumUserTests})
    add_test(NAME KNodeTable COMMAND ${exe_KNodeTableUserTests})
    add_test(NAME KVolumeNamespaceIntegration COMMAND ${exe_KVolumeNamespaceUserTests})

    add_executable(KTimerTest "${OPENSF_TEST_DIR}/ktl/KTimer.Test.cpp" tests/kasyncqueue/KTimerTests.cpp)
    target_include_directories(KTimerTest PRIVATE tests/kasyncqueue/inc)
    target_link_libraries(KTimerTest PRIVATE ${lib_KmUnitUser} ${lib_ktlfull})
    set_target_properties(KTimerTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${TEST_OUTPUT_DIR}")
    add_test(NAME KTimer COMMAND KTimerTest)

    add_executable(KThreadPoolTest tests/kthreadpool/KThreadPoolTests.cpp tests/kthreadpool/KThreadPoolTestCases.cpp)
    target_compile_definitions(KThreadPoolTest PRIVATE CONSOLE_TEST=1)
    target_link_libraries(KThreadPoolTest PRIVATE ${lib_KmUnitUser} ${lib_ktlfull})
    set_target_properties(KThreadPoolTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${TEST_OUTPUT_DIR}")
    add_test(NAME KThreadPool COMMAND KThreadPoolTest)

    # The console tests write the same trace file in the working directory.
    set_tests_properties(KBuffer KChecksum KNodeTable KTimer KThreadPool KVolumeNamespaceIntegration
        PROPERTIES RESOURCE_LOCK ktl_trace TIMEOUT 30)

    foreach(test KTimerAwaitable KThreading KCore KText KVolumeNamespace KBlockFile)
        add_executable(${test}Test "${OPENSF_TEST_DIR}/ktl/${test}Test.cpp")
        set_target_properties(${test}Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${TEST_OUTPUT_DIR}")
        target_link_libraries(${test}Test PRIVATE ${lib_ktlfull})
        add_test(NAME ${test} COMMAND ${test}Test)
        set_tests_properties(${test} PROPERTIES TIMEOUT 30)
        set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS ${test}Test)
    endforeach()
    # Exercise the public thread and event names after ktl.h removes private PAL macros.
    target_compile_options(KThreadingTest PRIVATE -UKTL_BUILD)
    target_link_libraries(KTextTest PRIVATE ${lib_KmUnitUser})
    set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS
        ${exe_KBufferUserTests} ${exe_KChecksumUserTests} ${exe_KNodeTableUserTests}
        ${exe_KVolumeNamespaceUserTests} KTimerTest KThreadPoolTest)
    return()
endif()

add_subdirectory(tests)
add_subdirectory(DiskPerfTool)
add_subdirectory(linux)
