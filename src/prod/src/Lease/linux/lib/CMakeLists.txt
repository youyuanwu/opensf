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

add_library(objects_Lease OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_property(TARGET objects_Lease PROPERTY CXX_SCAN_FOR_MODULES ON)
else()
    target_include_directories(objects_Lease PRIVATE "../../inc/public")
    target_sources(objects_Lease PRIVATE ../stdafx.cpp)
    add_precompiled_header(objects_Lease ../stdafx.h)
endif()
add_library(${lib_Lease} STATIC $<TARGET_OBJECTS:objects_Lease>)

if(BUILD_SF_NATIVE)
    set(lease_modules opensf::os_module opensf::lease_api_module
        opensf::win32_errors_module opensf::win32_records_module opensf::win32_security_module)
    target_link_libraries(objects_Lease PRIVATE Transport ${lease_modules})
    # Lease transport reads FederationConfig, creating a static archive cycle.
    target_link_libraries(${lib_Lease} PUBLIC Transport PRIVATE Federation ${lease_modules})
endif()

set_target_properties(${lib_Lease} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

