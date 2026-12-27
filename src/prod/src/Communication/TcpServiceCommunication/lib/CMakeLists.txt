set( LINUX_SOURCES
    ../servicecommunicationclientfactory.cpp
    ../ServiceCommunicationListener.cpp
    ../ServiceCommunicationListenerFactory.cpp
    ../servicecommunicationtransportsettings.cpp
    ../ServiceMethodCallDispatcher.cpp
    ../Constants.cpp
    ../ServiceCommunicationClient.cpp
    ../ServiceCommunicationClient.SendRequestAsyncOperation.cpp
    ../ServiceCommunicationTransport.cpp
    ../ServiceCommunicationMessageHandlerCollection.cpp
    ../ServiceCommunicationHelper.cpp
	../ServiceCommunicationClient.DisconnectAsyncOperation.cpp
	../ServiceCommunicationClient.TryConnectAsyncOperation.cpp
	
)

include_directories("..")

add_library(objects_TcpServiceCommunication OBJECT ${LINUX_SOURCES})
add_library(${lib_TcpServiceCommunication} STATIC $<TARGET_OBJECTS:objects_TcpServiceCommunication>)

if(BUILD_SF_NATIVE)
    add_library(SfTcpProtocol OBJECT)
    set_property(TARGET SfTcpProtocol PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(SfTcpProtocol PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/communication/tcp/protocol.cppm")
    target_compile_options(SfTcpProtocol PRIVATE -fno-delayed-template-parsing)
    target_link_libraries(objects_TcpServiceCommunication PRIVATE SfTcpProtocol)
    target_link_libraries(${lib_TcpServiceCommunication} PUBLIC SfTcpProtocol)
    set_property(TARGET objects_TcpServiceCommunication PROPERTY CXX_SCAN_FOR_MODULES ON)
    set_source_files_properties(../ServiceCommunicationClient.DisconnectAsyncOperation.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES OFF)
else()
    add_precompiled_header(objects_TcpServiceCommunication ../stdafx.h)
endif()

set_target_properties(${lib_TcpServiceCommunication} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
