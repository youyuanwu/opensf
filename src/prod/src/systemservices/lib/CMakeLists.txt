set( LINUX_SOURCES
    ../ServiceDirectMessagingAgent.cpp
    ../ServiceDirectMessagingAgentMessage.cpp
    ../ServiceDirectMessagingClient.cpp
    ../ServiceRoutingAgent.cpp
    ../ServiceRoutingAgentMessage.cpp
    ../ServiceRoutingAgentProxy.cpp
    ../SystemServiceFilterHeader.cpp
    ../SystemServiceLocation.cpp
    ../SystemServiceMessageFilter.cpp
    ../SystemServiceMessageHandlers.cpp
    ../SystemServiceResolver.cpp
    ../ExtractedEndpointList.cpp
)

include_directories("..")

add_library(objects_SystemServices OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_property(TARGET objects_SystemServices PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_import_serialization(../ServiceDirectMessagingClient.cpp)
else()
    add_precompiled_header(objects_SystemServices ../stdafx.h)
endif()

add_library(${lib_SystemServices} STATIC $<TARGET_OBJECTS:objects_SystemServices>)

set_target_properties(${lib_SystemServices} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

