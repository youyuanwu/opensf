if(BUILD_SF_NATIVE)
    set_property(DIRECTORY PROPERTY OPENSF_EAGER_TEMPLATES ON)
    add_compile_definitions(UNICODE=1 NDEBUG "$<$<CONFIG:Debug>:DBG=1>")
endif()
if(NOT BUILD_SF_NATIVE)
    include_directories(".")
    add_subdirectory(../legacy/ktlshim/udriver udriver)
endif()
add_subdirectory(unify)

if(BUILD_SF_NATIVE)
    # A standalone archive keeps the Full providers in Ninja's graph even
    # when the physical interfaces were built in a previous invocation.
    add_library(KtlLoggerModules STATIC)
    target_sources(KtlLoggerModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/ktl/logger.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/ktl/logical_log.cppm")
    set_target_properties(KtlLoggerModules PROPERTIES
        OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON CXX_COMPILER_LAUNCHER ""
        ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")
    # Import the physical interfaces without archiving their objects a second time.
    add_library(KtlPhysicalLogImports INTERFACE)
    target_link_libraries(KtlPhysicalLogImports INTERFACE KtlPhysicalLogModules)
    target_link_libraries(KtlLoggerModules PUBLIC KtlPhysicalLogImports)

    add_library(KtlLoggerShimInternals OBJECT)
    target_sources(KtlLoggerShimInternals PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/ktl/logger/service.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/ktl/logger/metadata.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/ktl/logger/shim.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/ktl/logger/shim/overlay.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/ktl/logger/shim/tables.cppm")
    set_target_properties(KtlLoggerShimInternals PROPERTIES
        OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON CXX_COMPILER_LAUNCHER "")
    target_link_libraries(KtlLoggerShimInternals PUBLIC KtlLoggerModules)
    target_link_libraries(objects_KtlLoggerShimUnify PRIVATE KtlLoggerShimInternals)
    target_compile_definitions(objects_KtlLoggerShimUnify PRIVATE KTL_LOG_METADATA_IS_STREAM=$<BOOL:${WIN32}>)
    target_link_libraries(KtlLoggerShimUnify PUBLIC KtlLoggerModules KtlLoggerUser PRIVATE KtlLoggerShimInternals)
    set_target_properties(objects_KtlLoggerShimUnify
        PROPERTIES OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON)

    if(BUILD_TESTING)
        add_executable(KtlLoggerShimUnifyTest "${OPENSF_TEST_DIR}/ktl/KLoggerShimTest.cpp"
            "${OPENSF_TEST_DIR}/ktl/KLoggerInternals.Test.cpp"
            "${OPENSF_TEST_DIR}/ktl/KLoggerModule.Test.cpp")
        set_target_properties(KtlLoggerShimUnifyTest PROPERTIES
            CXX_SCAN_FOR_MODULES ON
            OPENSF_SDK_FREE TRUE
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
        target_link_libraries(KtlLoggerShimUnifyTest PRIVATE KtlLoggerShimUnify KtlLoggerShimInternals KtlTestMain)
        set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS KtlLoggerShimUnifyTest)
        add_test(NAME KtlLoggerShimUnify COMMAND KtlLoggerShimUnifyTest)
        set_tests_properties(KtlLoggerShimUnify PROPERTIES TIMEOUT 30)
    endif()
endif()
