set( LINUX_SOURCES
    ../Constants.cpp
    ../UpgradeOrchestrationServiceAgent.cpp
    ../UpgradeOrchestrationServiceAgentFactory.cpp
    ../UpgradeOrchestrationServiceConfig.cpp
)

include_directories("..")

add_library(objects_UpgradeOrchestrationService OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_source_files_properties(../UpgradeOrchestrationServiceAgent.cpp
        ../UpgradeOrchestrationServiceAgentFactory.cpp ../UpgradeOrchestrationServiceMessage.cpp
        PROPERTIES CXX_SCAN_FOR_MODULES ON)
    target_sources(objects_UpgradeOrchestrationService PRIVATE ../UpgradeOrchestrationServiceMessage.cpp)
else()
    add_precompiled_header(objects_UpgradeOrchestrationService ../stdafx.h)
endif()

add_library(${lib_UpgradeOrchestrationService} STATIC $<TARGET_OBJECTS:objects_UpgradeOrchestrationService>)

set_target_properties(${lib_UpgradeOrchestrationService} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
