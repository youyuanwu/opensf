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
  ../ListenSocket.cpp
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
add_library(${lib_Transport} STATIC $<TARGET_OBJECTS:objects_Transport>)

if(BUILD_SF_NATIVE)
    set_property(TARGET objects_Transport PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(objects_Transport PRIVATE ../InternalEvents.cpp ../SecurityContextSsc.cpp)
    set_property(SOURCE ../TcpDatagramTransport.cpp APPEND PROPERTY COMPILE_DEFINITIONS OPENSF_HAS_SSC_TLS)
    target_sources(objects_Transport PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/transport/memory.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transport/internal/events.cppm")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/transport/memory.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/transport/internal/events.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    add_library(SfTransportModules OBJECT)
    set_property(TARGET SfTransportModules PROPERTY CXX_COMPILER_LAUNCHER "")
    set_source_files_properties("${CMAKE_SOURCE_DIR}/opensf/modules/transport/buffers.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/transport/endpoints.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/transport/headers.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/transport/messages.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/transport/events.cppm"
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    target_sources(SfTransportModules PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/transport/headers.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transport/buffers.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transport/endpoints.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transport/events.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/transport/messages.cppm")
    target_link_libraries(SfTransportModules PUBLIC SfComponentModules SfServiceModelModules)
    target_link_libraries(objects_Transport PRIVATE ServiceModel SfTransportModules opensf::net_tcp_module opensf::os_module
        opensf::transport_tls_module opensf::transport_authorization_module)
    target_link_libraries(${lib_Transport} PUBLIC ServiceModel SfTransportModules PRIVATE opensf::net_tcp_module
        opensf::transport_tls_module opensf::transport_authorization_module)
    set_property(TARGET objects_Transport PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_eager_sources(../FabricActivityHeader.cpp ../SecurityContextSsc.cpp)
else()
    target_sources(objects_Transport PRIVATE ../stdafx.cpp)
    add_precompiled_header(objects_Transport ../stdafx.h)
endif()

set_target_properties(${lib_Transport} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

