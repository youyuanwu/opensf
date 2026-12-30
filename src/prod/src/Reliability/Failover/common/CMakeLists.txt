set( LINUX_SOURCES
    ActivateMessageBody.cpp
    ConfigurationMessageBody.cpp
    ConfigurationReplyMessageBody.cpp
    Constants.cpp
    DoReconfigurationMessageBody.cpp
    DeactivateMessageBody.cpp
    DeleteReplicaMessageBody.cpp
    FailoverConfig.cpp
    FailoverManagerId.cpp
    FailoverUnitDescription.cpp
    FailoverUnitFlags.cpp
    FailoverUnitInfo.cpp
    FailoverUnitMessageBody.cpp
    FailoverUnitReplyMessageBody.cpp
    GetLSNReplyMessageBody.cpp
    NodeActivateReplyMessageBody.cpp
    NodeActivateRequestMessageBody.cpp
    NodeDeactivateRequestMessageBody.cpp
    NodeDeactivateReplyMessageBody.cpp
    NodeDescription.cpp
    NodeFabricUpgradeReplyMessageBody.cpp
    NodeUpAckMessageBody.cpp
    NodeUpdateServiceReplyMessageBody.cpp
    NodeUpgradeMessageReplyBody.cpp
    NodeUpOperation.cpp
    NodeUpOperationFactory.cpp
    PersistenceState.cpp
    PlbMovementIgnoredReasons.cpp
    RALFUMUploadOperation.cpp
    RAReplicaMessageBody.cpp
    ReliabilityEventSource.cpp
    ReplicaDeactivationInfo.cpp
    ReplicaDescription.cpp
    ReplicaFlags.cpp
    ReplicaInfo.cpp
    ReplicaListMessageBody.cpp
    ReplicaMessageBody.cpp
    ReplicaReplyMessageBody.cpp
    ReplicaRole.cpp
    ReplicaStates.cpp
    ReplicaStatus.cpp
    ReplicaUpMessageBody.cpp
    RSMessage.cpp
    SendReceiveToFMOperation.cpp
    ServiceTypeInfo.cpp
    ServiceTypeNotificationReplyMessageBody.cpp
    ServiceTypeNotificationRequestMessageBody.cpp
    UpgradeDescription.cpp
)

add_library(objects_FailoverCommon OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    add_library(SfFailoverModules OBJECT)
    set_property(TARGET objects_FailoverCommon PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_import_serialization(ReplicaDescription.cpp RSMessage.cpp)
    set_property(TARGET objects_FailoverCommon SfFailoverModules PROPERTY CXX_COMPILER_LAUNCHER "")
    set(failover_modules "${CMAKE_SOURCE_DIR}/opensf/modules/failover")
    set_source_files_properties(NodeUpOperation.cpp SendReceiveToFMOperation.cpp
        "${failover_modules}/requests.cppm" "${failover_modules}/config.cppm" "${failover_modules}/events.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    target_sources(SfFailoverModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${failover_modules}/requests.cppm" "${failover_modules}/config.cppm"
            "${failover_modules}/events.cppm")
    target_sources(objects_FailoverCommon PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES
            "${failover_modules}/replicas.cppm"
            "${failover_modules}/operations.cppm"
            "${failover_modules}/reconfiguration.cppm"
            "${failover_modules}/nodes.cppm"
            "${failover_modules}/messages.cppm")
    target_link_libraries(objects_FailoverCommon PRIVATE SfFailoverModules)
else()
    add_precompiled_header(objects_FailoverCommon Common.Stdafx.h)
endif()

add_library(${lib_FailoverCommon} STATIC $<TARGET_OBJECTS:objects_FailoverCommon>)

set_target_properties(${lib_FailoverCommon} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})       
