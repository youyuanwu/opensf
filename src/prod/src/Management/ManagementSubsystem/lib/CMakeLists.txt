set( LINUX_SOURCES
  ../ManagementSubsystem.cpp
)

include_directories("..")

add_library(objects_ManagementSubsystem OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    # Service descriptions use these settings and load metrics, not the managed service agents.
    target_sources(objects_ManagementSubsystem PRIVATE
        ../../BackupRestoreService/BackupRestoreServiceConfig.cpp
        ../../CentralSecretService/Constants.cpp
        ../../FaultAnalysisService/Constants.cpp
        ../../FaultAnalysisService/FaultAnalysisServiceConfig.cpp
        ../../GatewayResourceManager/Constants.cpp
        ../../GatewayResourceManager/GatewayResourceManagerConfig.cpp
        ../../LocalSecretService/LocalSecretServiceConfig.cpp
        ../../UpgradeOrchestrationService/Constants.cpp
        ../../UpgradeOrchestrationService/UpgradeOrchestrationServiceConfig.cpp
        ../../UpgradeService/UpgradeServiceConfig.cpp)
else()
    add_precompiled_header(objects_ManagementSubsystem ../stdafx.h)
endif()
add_library(${lib_ManagementSubsystem} STATIC $<TARGET_OBJECTS:objects_ManagementSubsystem>)

set_target_properties(${lib_ManagementSubsystem} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

if(NOT BUILD_SF_NATIVE)
    target_link_libraries(${lib_ManagementSubsystem}
        ${lib_CentralSecretService}
        ${lib_LocalSecretService})
endif()
