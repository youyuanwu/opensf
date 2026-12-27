set( LINUX_SOURCES
    ../ArbitrationOperation.cpp
    ../ArbitrationReplyBody.cpp
    ../ArbitrationRequestBody.cpp
    ../ArbitrationTable.cpp
    ../ArbitrationType.cpp
    ../BroadcastManager.cpp
    ../BroadcastReplyContext.cpp
    ../BroadcastAckReceiverContext.cpp
    ../BroadcastRequestReceiverContext.cpp
    ../BroadcastForwardContext.cpp
    ../Constants.cpp
    ../FederationConfig.cpp
    ../FederationEventSource.cpp
    ../FederationMessage.cpp
    ../FederationSubsystem.cpp
    ../GlobalStore.cpp
    ../GlobalTimeManager.cpp
    ../IMessageFilter.cpp
    ../IRouter.cpp
    ../JoinLockManager.cpp
    ../JoinManager.cpp
    ../Multicast.cpp
    ../MulticastAckReceiverContext.cpp
    ../MulticastForwardContext.cpp
    ../MulticastManager.cpp
    ../NodeIdRange.cpp
    ../NodeIdRangeTable.cpp
    ../NodePhase.cpp
    ../NodeRing.cpp
    ../OneWayReceiverContext.cpp
    ../PartnerNode.cpp
    ../PingManager.cpp
    ../PointToPointManager.cpp
    ../PToPActor.cpp
    ../ReceiverContext.cpp
    ../RequestReceiverContext.cpp
    ../RouteAsyncOperation.cpp
    ../RoutedOneWayReceiverContext.cpp
    ../RoutedRequestReceiverContext.cpp
    ../RoutingManager.cpp
    ../RoutingTable.cpp
    ../RoutingToken.cpp
    ../SeedNodeProxy.cpp
    ../SendMessageAction.cpp
    ../SerializableActivationFactory.cpp
    ../SerializableWithActivation.cpp    
    ../SharableProxy.cpp
    ../SiteNode.cpp
    ../StateMachineAction.cpp
    ../TicketGap.cpp
    ../ThrottleManager.cpp
    ../TimeRange.cpp
    ../UpdateManager.cpp
    ../VoteEntry.cpp
    ../VoteManager.cpp
    ../VoteProxy.cpp
    ../VoterStore.cpp
    ../WindowsAzureProxy.cpp
)

include_directories("..")

add_library(objects_Federation OBJECT ${LINUX_SOURCES})
add_library(${lib_Federation} STATIC $<TARGET_OBJECTS:objects_Federation>)

if(BUILD_SF_NATIVE)
    add_library(SfFederationRanges OBJECT)
    set_property(TARGET SfFederationRanges PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(SfFederationRanges PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/federation/ranges.cppm")
    target_compile_options(SfFederationRanges PRIVATE -fno-delayed-template-parsing)
    set_property(TARGET objects_Federation PROPERTY CXX_COMPILER_LAUNCHER "")
    set_property(TARGET objects_Federation PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_import_serialization(../NodeIdRange.cpp)
    set_source_files_properties(../IMessageFilter.cpp ../ReceiverContext.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES OFF)
    target_sources(objects_Federation PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/federation/events.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/federation/receivers.cppm")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/federation/events.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/federation/receivers.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    target_link_libraries(objects_Federation PRIVATE Transport SfFederationRanges opensf::os_module)
    target_link_libraries(${lib_Federation} PUBLIC LeaseAgent SfFederationRanges PRIVATE Client opensf::os_module)
else()
    include_directories("../pch")
    add_precompiled_header(objects_Federation ../stdafx.h)
endif()

set_target_properties(${lib_Federation} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

