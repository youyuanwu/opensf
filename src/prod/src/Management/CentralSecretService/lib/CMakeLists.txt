set( LINUX_SOURCES
    ../Constants.cpp
    ../CentralSecretServiceConfig.cpp
    ../ClientRequestAsyncOperation.cpp
    ../GetSecretsAsyncOperation.cpp
    ../GetSecretVersionsAsyncOperation.cpp
    ../SetSecretsAsyncOperation.cpp
    ../RemoveSecretsAsyncOperation.cpp
    ../CentralSecretServiceReplica.cpp
    ../CentralSecretServiceFactory.cpp
    ../SecretMetadataDataItem.cpp
    ../SecretDataItem.cpp
    ../Crypto.cpp
    ../SecretManager.cpp
    ../SecretManager.AutoRetryAsyncOperation.cpp
    ../SecretManager.SecretsAsyncOperation.cpp
    ../SecretManager.GetSecretsAsyncOperation.cpp
    ../SecretManager.SetSecretsAsyncOperation.cpp
    ../SecretManager.RemoveSecretsAsyncOperation.cpp
    ../SecretManager.GetSecretVersionsAsyncOperation.cpp
)

include_directories("..")

if(BUILD_SF_NATIVE)
    # Hosting and node configuration need these without the service implementation.
    set(config_sources ../Constants.cpp ../CentralSecretServiceConfig.cpp)
    list(REMOVE_ITEM LINUX_SOURCES ${config_sources})
    add_library(CentralSecretServiceConfig STATIC ${config_sources})
    target_link_libraries(CentralSecretServiceConfig PUBLIC ServiceModel)
    set_target_properties(CentralSecretServiceConfig PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
endif()

add_library(objects_CentralSecretService OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_property(TARGET objects_CentralSecretService PROPERTY CXX_SCAN_FOR_MODULES ON)
else()
    add_precompiled_header(objects_CentralSecretService ../stdafx.h)
endif()

add_library(${lib_CentralSecretService} STATIC $<TARGET_OBJECTS:objects_CentralSecretService>)

set_target_properties(${lib_CentralSecretService} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

target_link_libraries(${lib_CentralSecretService} PUBLIC
  ${lib_ResourceManager}
)
