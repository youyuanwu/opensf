set( LINUX_SOURCES
  ../Api.cpp
  ../generictable.cpp
  ../isvalid.cpp
  ../LeaseLayerIo.cpp
  ../LeaseTransport.cpp
  ../LeasLayr.cpp
  ../Leases.cpp
  ../LeaseAgent.cpp
  ../leaseapp.cpp
)

set(headers
)

include_directories("..")
include_directories("../../inc/public")

add_library(objects_Lease OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_property(SOURCE ../Api.cpp ../isvalid.cpp ../LeaseLayerIo.cpp ../LeaseTransport.cpp
        ../LeasLayr.cpp ../Leases.cpp ../LeaseAgent.cpp ../leaseapp.cpp
        APPEND PROPERTY INCLUDE_DIRECTORIES "${OPENSF_SDK_DIR}")
    set_property(TARGET objects_Lease PROPERTY CXX_SCAN_FOR_MODULES ON)
else()
    target_sources(objects_Lease PRIVATE ../stdafx.cpp)
    add_precompiled_header(objects_Lease ../stdafx.h)
endif()
add_library(${lib_Lease} STATIC $<TARGET_OBJECTS:objects_Lease>)

if(BUILD_SF_NATIVE)
    target_link_libraries(objects_Lease PRIVATE Transport opensf::os_module)
    # Lease transport reads FederationConfig, creating a static archive cycle.
    target_link_libraries(${lib_Lease} PUBLIC Transport PRIVATE Federation opensf::os_module)
endif()

set_target_properties(${lib_Lease} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

