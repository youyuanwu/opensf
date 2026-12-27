set( LINUX_SOURCES
    ../Constants.cpp
    ../FaultAnalysisServiceAgent.cpp
    ../FaultAnalysisServiceAgentFactory.cpp
    ../FaultAnalysisServiceConfig.cpp
    ../FaultAnalysisServiceMessage.cpp
    ../ProcessQueryAsyncOperation.cpp
    ../ClientRequestAsyncOperation.cpp
    ../FaultAnalysisServiceAgentQueryMessageHandler.cpp
)

include_directories("..")

add_library(objects_FaultAnalysisService OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_property(TARGET objects_FaultAnalysisService PROPERTY CXX_SCAN_FOR_MODULES ON)
    set_source_files_properties(../Constants.cpp ../FaultAnalysisServiceConfig.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES OFF)
else()
    add_precompiled_header(objects_FaultAnalysisService ../stdafx.h)
endif()

add_library(${lib_FaultAnalysisService} STATIC $<TARGET_OBJECTS:objects_FaultAnalysisService>)

set_target_properties(${lib_FaultAnalysisService} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

