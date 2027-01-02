if(BUILD_SF_NATIVE)
    set(lib_data_utilities data.utilities)
    set(lib_LogicalLog LogicalLog)
    set(lib_txnreplicator_common txnreplicator.common)
    set(lib_statemanager statemanager)
    set(lib_LogRecordLib LogRecordLib)
    set(lib_LoggingReplicator LoggingReplicator)
    set(lib_TransactionalReplicator TransactionalReplicator)
    set(lib_TStore TStore)
    set(lib_ReliableCollectionRuntimeImpl ReliableCollectionRuntimeImpl)

    add_library(SfDataDiagnostics OBJECT)
    target_sources(SfDataDiagnostics PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/data/diagnostics.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/data/monitoring.cppm"
              "${CMAKE_SOURCE_DIR}/opensf/modules/data/paths.cppm")
    target_link_libraries(SfDataDiagnostics PRIVATE SfFormatting opensf::win32_errors_module opensf::win32_records_module)
    set_property(TARGET SfDataDiagnostics PROPERTY OPENSF_EAGER_TEMPLATES ON)

    function(opensf_storage_objects target)
        add_library(${target} OBJECT ${ARGN})
        set_target_properties(${target} PROPERTIES
            OPENSF_SDK_MODULES_ONLY TRUE CXX_SCAN_FOR_MODULES ON
            CXX_COMPILER_LAUNCHER "")
        set_property(TARGET ${target} PROPERTY INCLUDE_DIRECTORIES
            "${CMAKE_SOURCE_DIR}/opensf/include"
            "${PROJECT_SOURCE_DIR}/src"
            "${PROJECT_SOURCE_DIR}/ktl/src/inc")
        target_link_libraries(${target} PRIVATE SfFormatting SfDataDiagnostics)
        target_compile_definitions(${target} PRIVATE OPENSF_STORAGE_CORE)
    endfunction()

    function(opensf_replicator_includes target)
        target_include_directories(${target} PRIVATE
            "${PROJECT_SOURCE_DIR}/shared" "${PROJECT_SOURCE_DIR}/shared/serialization/inc")
    endfunction()

    function(opensf_storage_policy_objects target)
        opensf_storage_objects(${target} ${ARGN})
        set_target_properties(${target} PROPERTIES
            OPENSF_SDK_MODULES_ONLY FALSE OPENSF_SDK_INTERNAL_TYPES_ONLY TRUE)
    endfunction()

    # These consumers mix KTL module imports with textual libc++ headers.
    foreach(dir IN ITEMS utilities/lib logicallog/lib txnreplicator/common/lib
            txnreplicator/statemanager/lib txnreplicator/logrecordlib/lib
            txnreplicator/loggingreplicator/lib txnreplicator/lib)
        add_subdirectory(${dir})
        set_property(DIRECTORY ${dir} PROPERTY OPENSF_EAGER_TEMPLATES ON)
    endforeach()
    add_subdirectory(tstore/lib)
    add_subdirectory(reliableconcurrentqueue/lib)
    add_subdirectory(interop/ReliableCollectionRuntimeImpl/lib)
    foreach(target IN ITEMS objects_data_utilities_native objects_LogicalLogNative
            objects_txnreplicator_common_native objects_statemanager_native objects_LoggingReplicatorNative)
        target_link_libraries(${target} PRIVATE KtlLoggerModules)
    endforeach()
    foreach(target IN ITEMS data_utilities txnreplicator_common
                            LoggingReplicator TransactionalReplicator
                            ReliableCollectionRuntimeImpl)
        target_link_libraries(objects_${target} PRIVATE ServiceModel)
    endforeach()
    target_link_libraries(data.utilities Common)
    target_sources(data.utilities PRIVATE $<TARGET_OBJECTS:SfDataDiagnostics>)
    target_link_libraries(txnreplicator.common ServiceModel)
    target_link_libraries(TransactionalReplicator Replication)

    if(BUILD_TESTING)
        set(lib_data_testcommon data.testcommon)
        set(lib_txnreplicator_testcommon txnreplicator.testcommon)
        add_subdirectory(testcommon/lib)
        add_subdirectory(txnreplicator/testcommon/lib)
        target_link_libraries(objects_data_testcommon PRIVATE ServiceModel)
        target_link_libraries(objects_txnreplicator_testcommon PRIVATE ServiceModel)
        target_link_libraries(data.testcommon PUBLIC data.utilities ServiceModel)
        target_link_libraries(txnreplicator.testcommon PUBLIC data.testcommon TransactionalReplicator)
        add_subdirectory(txnreplicator/test)
        add_subdirectory(tstore/test)
    endif()
    return()
endif()

add_subdirectory(tstore)
add_subdirectory(logicallog)
add_subdirectory(txnreplicator)
add_subdirectory(utilities)
add_subdirectory(testcommon)
add_subdirectory(integration)
add_subdirectory(interop)
add_subdirectory(reliableconcurrentqueue)
