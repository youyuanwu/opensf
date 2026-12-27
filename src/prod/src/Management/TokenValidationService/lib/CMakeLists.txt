set( LINUX_SOURCES
    ../Constants.cpp		
    ../GetServiceMetadataReply.cpp	
    ../TokenValidationServiceAgent.cpp
    ../TokenValidationServiceAgentFactory.cpp
    ../TokenValidationServiceConfig.cpp
    ../stdafx.cpp			
)

include_directories("..")

if(BUILD_SF_NATIVE)
    list(REMOVE_ITEM LINUX_SOURCES ../stdafx.cpp)
endif()

add_library(objects_TokenValidationService OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_property(TARGET objects_TokenValidationService PROPERTY CXX_SCAN_FOR_MODULES ON)
    set_source_files_properties(../Constants.cpp ../TokenValidationServiceConfig.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES OFF)
else()
    add_precompiled_header(objects_TokenValidationService ../stdafx.h)
endif()

add_library(${lib_TokenValidationService} STATIC $<TARGET_OBJECTS:objects_TokenValidationService>)

set_target_properties(${lib_TokenValidationService} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

