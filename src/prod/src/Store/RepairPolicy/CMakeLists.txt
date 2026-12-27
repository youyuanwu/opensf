set( LINUX_SOURCES
EseReplicatedStoreRepairPolicy.cpp
RepairAction.cpp
RepairCondition.cpp
)

include_directories("..")
include_directories("../pch")

add_library(objects_store_repairpolicy OBJECT ${LINUX_SOURCES})
if(BUILD_SF_NATIVE)
    set_property(TARGET objects_store_repairpolicy PROPERTY CXX_SCAN_FOR_MODULES ON)
else()
    add_precompiled_header(objects_store_repairpolicy ../stdafx.h)
endif()
add_library(${lib_StoreRepairPolicy} STATIC $<TARGET_OBJECTS:objects_store_repairpolicy>)


set_target_properties(${lib_StoreRepairPolicy} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 
