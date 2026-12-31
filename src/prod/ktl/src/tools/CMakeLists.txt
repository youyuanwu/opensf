include_directories("./inc")
add_definitions(-DTESTNAME=L"NA")
if (BUILD_SF_NATIVE)
    set(CMAKE_CXX_SCAN_FOR_MODULES ON)
    foreach(test KTimerAwaitable KThreading KCompletionQueue KCore KText KVolumeNamespace KBlockFile KLogPath)
        add_executable(${test}Test "${OPENSF_TEST_DIR}/ktl/${test}Test.cpp")
        set_target_properties(${test}Test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${TEST_OUTPUT_DIR}")
        target_link_libraries(${test}Test PRIVATE ${lib_ktlfull})
        add_test(NAME ${test} COMMAND ${test}Test)
        set_tests_properties(${test} PROPERTIES TIMEOUT 30)
        set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS ${test}Test)
    endforeach()
    # Compare native behavior with SDK types, HRESULTs and KXM sentinels.
    target_link_libraries(KCoreTest PRIVATE opensf::win32_scalars_module opensf::os_module)
    target_link_libraries(KTextTest PRIVATE opensf::win32_scalars_module opensf::win32_errors_module)
    target_link_libraries(KCompletionQueueTest PRIVATE opensf::win32_records_module opensf::win32_errors_module)

    # The legacy test harness still declares its entry points in SDK types.
    link_libraries(opensf::win32_scalars_module opensf::win32_errors_module)
    add_subdirectory(tests/userlib)
    add_subdirectory(tests/kbufferuser)
    add_subdirectory(tests/kchecksumuser)
    add_subdirectory(tests/knodetableuser)
    add_subdirectory(tests/kstringview/user)
    add_subdirectory(tests/kuri/user)
    add_subdirectory(tests/kvariant/user)
    add_subdirectory(tests/khashtable/user)
    add_subdirectory(tests/kmemchannel/user)
    add_subdirectory(tests/kvolumenamespace)
    add_test(NAME KBuffer COMMAND ${exe_KBufferUserTests})
    add_test(NAME KChecksum COMMAND ${exe_KChecksumUserTests})
    add_test(NAME KNodeTable COMMAND ${exe_KNodeTableUserTests})
    add_test(NAME KStringView COMMAND ${exe_KStringViewUserTests})
    add_test(NAME KUri COMMAND ${exe_KUriUserTests})
    add_test(NAME KVariant COMMAND ${exe_KVariantUserTests})
    add_test(NAME KHashTable COMMAND ${exe_KHashTableUserTests})
    add_test(NAME KMemChannel COMMAND ${exe_KMemChannelUserTests})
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
    set_tests_properties(KBuffer KChecksum KNodeTable KStringView KUri KVariant KHashTable KMemChannel KTimer KThreadPool KVolumeNamespaceIntegration
        PROPERTIES RESOURCE_LOCK ktl_trace TIMEOUT 30)

    # Exercise the public thread and event names after ktl.h removes private PAL macros.
    target_compile_options(KThreadingTest PRIVATE -UKTL_BUILD)
    target_link_options(KThreadingTest PRIVATE "LINKER:--wrap=sched_getaffinity" "LINKER:--wrap=sched_setaffinity"
        "LINKER:--wrap=accept4")
    target_sources(KCoreTest PRIVATE "${OPENSF_TEST_DIR}/ktl/KStatusInterop.cpp")
    target_link_options(KCompletionQueueTest PRIVATE "LINKER:--wrap=open" "LINKER:--wrap=ioctl")
    target_link_libraries(KCompletionQueueTest PRIVATE ${lib_KxmUser} opensf::os_module)
    target_link_libraries(KTextTest PRIVATE ${lib_KmUnitUser} opensf::os_module)
    target_compile_definitions(KTextTest PRIVATE OPENSF_KTL_LTTNG=$<BOOL:${OPENSF_KTL_LTTNG}>)
    if(OPENSF_KTL_LTTNG)
        target_link_options(KTextTest PRIVATE "LINKER:--wrap=LttngTraceWrapper")
    endif()
    target_link_options(KBlockFileTest PRIVATE "LINKER:--wrap=pwritev" "LINKER:--wrap=fsync" "LINKER:--wrap=fstat"
        "LINKER:--wrap=io_uring_queue_init_params")
    target_include_directories(KLogPathTest PRIVATE ../logger/inc)
    target_link_libraries(KLogPathTest PRIVATE ${lib_KtlLoggerUser})
    set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS
        ${exe_KBufferUserTests} ${exe_KChecksumUserTests} ${exe_KNodeTableUserTests}
        ${exe_KStringViewUserTests} ${exe_KUriUserTests} ${exe_KVariantUserTests} ${exe_KHashTableUserTests}
        ${exe_KMemChannelUserTests} ${exe_KVolumeNamespaceUserTests} KTimerTest KThreadPoolTest)
    return()
endif()

add_subdirectory(tests)
add_subdirectory(DiskPerfTool)
add_subdirectory(linux)
