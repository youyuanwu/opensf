set( LINUX_SOURCES
  ../AcceptThrottle.cpp
  ../ActionHeader.cpp
  ../Actor.cpp
  ../ActorHeader.cpp
  ../BiqueChunkIterator.cpp
  ../BiqueRangeStream.cpp
  ../BiqueWriteStream.cpp
  ../ByteBique.cpp
  ../ClaimsMessage.cpp
  ../ClientAuthHeader.cpp
  ../ClientRoleHeader.cpp
  ../Constants.cpp
  ../CredentialType.cpp
  ../DatagramTransportFactory.cpp
  ../Demuxer.cpp
  ../DuplexRequestReply.cpp
  ../FabricActivityHeader.cpp
  ../IConnection.cpp
  ../IDatagramTransport.cpp
  ../IdempotentHeader.cpp
  ../IListenSocket.cpp
  ../IpcClient.cpp
  ../IpcDemuxer.cpp
  ../IpcHeader.cpp
  ../IpcReceiverContext.cpp
  ../IpcServer.cpp
  ../ISendTarget.cpp
  ../ListenInstance.cpp
  ../ListenSocket.Linux.cpp
  ../LTBufferFactory.cpp
  ../LTReceiveBuffer.cpp
  ../LTSendBuffer.cpp
  ../MemoryTransport.cpp
  ../Message.cpp
  ../MessageHeadersCollection.cpp
  ../MessageHeaderId.cpp
  ../MessageHeaders.cpp
  ../MessageHeaderTrace.cpp
  ../MessageId.cpp
  ../MessageIdHeader.cpp
  ../MulticastDatagramSender.cpp
  ../MulticastSendTarget.cpp
  ../PerfCounters.cpp
  ../ReceiveBuffer.cpp
  ../ReceiverContext.cpp
  ../RequestAsyncOperation.cpp
  ../RequestInstanceHeader.cpp
  ../requestreply.cpp
  ../RequestTable.cpp
#  ../SecurityBuffers.cpp
  ../SecurityContext.cpp
  ../SecurityContextSsl.cpp
#  ../SecurityContextWin.cpp
  ../SecurityCredentials.cpp
  ../SecurityNegotiationHeader.cpp
  ../SecurityUtil.cpp
  ../SendBuffer.cpp
  ../ServerAuthHeader.cpp
  ../stdafx.cpp
  ../TcpBufferFactory.cpp
  ../TcpConnection.cpp
  ../TcpConnectionState.cpp
  ../TcpDatagramTransport.cpp
  ../TcpFrameHeader.cpp
  ../TcpReceiveBuffer.cpp
  ../TcpSendBuffer.cpp
  ../TcpSendTarget.cpp
  ../TcpTransportUtility.cpp
  ../Throttle.cpp
  ../TimeoutHeader.cpp
  ../Trace.cpp
  ../TransportConfig.cpp
  ../TransportFlags.cpp
  ../TransportPriority.cpp
  ../TransportSecurity.cpp
  ../TransportTable.cpp
  ../UnreliableTransportConfig.cpp
  ../UnreliableTransportConfiguration.cpp
  ../UnreliableTransport.cpp
  ../UnreliableTransportSpecification.cpp
)

set(headers
  ../MessageHeader.h
)

include_directories("..")

add_library(objects_Transport OBJECT ${LINUX_SOURCES})
add_precompiled_header(objects_Transport ../stdafx.h)
add_library(${lib_Transport} STATIC $<TARGET_OBJECTS:objects_Transport>)

if(BUILD_SF_NATIVE)
    target_sources(objects_Transport PRIVATE ../InternalEvents.cpp)
    target_sources(objects_Transport PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/transportmemory.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transportinternalevents.cppm")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/transportmemory.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/transportinternalevents.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing SKIP_PRECOMPILE_HEADERS ON)
    add_library(SfTransportModules OBJECT)
    set_property(TARGET SfTransportModules PROPERTY CXX_COMPILER_LAUNCHER "")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/transportbuffers.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/transportendpoints.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    target_sources(SfTransportModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/transportheaders.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transportbuffers.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transportendpoints.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transportevents.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transportmessages.cppm")
    target_link_libraries(objects_Transport PRIVATE ServiceModel SfTransportModules)
    target_link_libraries(${lib_Transport} PUBLIC ServiceModel SfTransportModules)
    set_source_files_properties(
        ../ActionHeader.cpp
        ../Actor.cpp
        ../ActorHeader.cpp
        ../BiqueChunkIterator.cpp
        ../BiqueRangeStream.cpp
        ../BiqueWriteStream.cpp
        ../ByteBique.cpp
        ../ClaimsMessage.cpp
        ../ClientAuthHeader.cpp
        ../ClientRoleHeader.cpp
        ../Constants.cpp
        ../CredentialType.cpp
        ../DatagramTransportFactory.cpp
        ../Demuxer.cpp
        ../DuplexRequestReply.cpp
        ../FabricActivityHeader.cpp
        ../IConnection.cpp
        ../IDatagramTransport.cpp
        ../IdempotentHeader.cpp
        ../IListenSocket.cpp
        ../IpcClient.cpp
        ../IpcDemuxer.cpp
        ../InternalEvents.cpp
        ../IpcHeader.cpp
        ../IpcReceiverContext.cpp
        ../IpcServer.cpp
        ../ISendTarget.cpp
        ../ListenInstance.cpp
        ../ListenSocket.Linux.cpp
        ../MemoryTransport.cpp
        ../Message.cpp
        ../MessageHeaders.cpp
        ../MessageHeadersCollection.cpp
        ../MessageHeaderId.cpp
        ../MessageHeaderTrace.cpp
        ../MessageId.cpp
        ../MessageIdHeader.cpp
        ../MulticastDatagramSender.cpp
        ../MulticastSendTarget.cpp
        ../ReceiverContext.cpp
        ../RequestAsyncOperation.cpp
        ../RequestInstanceHeader.cpp
        ../requestreply.cpp
        ../RequestTable.cpp
        ../SecurityNegotiationHeader.cpp
        ../ServerAuthHeader.cpp
        ../TcpConnectionState.cpp
        ../TcpFrameHeader.cpp
        ../TcpTransportUtility.cpp
        ../TimeoutHeader.cpp
        ../Trace.cpp
        ../TransportFlags.cpp
        ../TransportPriority.cpp
        ../TransportTable.cpp
        ../UnreliableTransport.cpp
        ../UnreliableTransportConfig.cpp
        ../UnreliableTransportConfiguration.cpp
        ../UnreliableTransportSpecification.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES ON SKIP_PRECOMPILE_HEADERS ON)
    set_source_files_properties(../TransportConfig.cpp ../PerfCounters.cpp
        PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
endif()

set_target_properties(${lib_Transport} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

