set_property(DIRECTORY PROPERTY OPENSF_EAGER_TEMPLATES ON)
add_compile_definitions(UNICODE=1 NDEBUG "$<$<CONFIG:Debug>:DBG=1>")

add_library(objects_KtlLoggerInit OBJECT ../ktlloggerktl.cpp)
target_sources(objects_KtlLoggerInit PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
    FILES "${CMAKE_SOURCE_DIR}/opensf/modules/ktllogger/initialization.cppm")
set_target_properties(objects_KtlLoggerInit PROPERTIES
    OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON CXX_COMPILER_LAUNCHER "")
target_include_directories(objects_KtlLoggerInit PRIVATE ../..)
target_link_libraries(objects_KtlLoggerInit PUBLIC KtlLoggerModules)

if(BUILD_TESTING)
    add_executable(KtlLoggerInitTest "${OPENSF_TEST_DIR}/ktl/KLoggerInit.Test.cpp")
    set_target_properties(KtlLoggerInitTest PROPERTIES
        OPENSF_SDK_FREE TRUE CXX_SCAN_FOR_MODULES ON
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/test")
    target_link_libraries(KtlLoggerInitTest PRIVATE objects_KtlLoggerInit KtlLoggerShimUnify KtlTestMain)
    set_property(GLOBAL APPEND PROPERTY SF_TEST_TARGETS KtlLoggerInitTest)
    add_test(NAME KtlLoggerInit COMMAND KtlLoggerInitTest)
    set_tests_properties(KtlLoggerInit PROPERTIES TIMEOUT 30)
endif()
