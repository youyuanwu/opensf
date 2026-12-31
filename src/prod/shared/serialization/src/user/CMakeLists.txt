set( LINUX_SOURCES
    ../FabricStream.cpp
    ../FabricSerializable.cpp
    ../FabricSerializableStream.cpp
    ../FabricSerializationTypes.cpp
    ../fabricserializationcommon.cpp
)

set( SOURCES
    ../sample.cpp
    ../FabricStream.cpp
    ../FabricSerializable.cpp
    ../FabricSerializableStream.cpp
    ../FabricSerializationTypes.cpp
    ../fabricserializationcommon.cpp
)

include_directories("../../inc")
include_directories("../../../../src/inc")

add_library(objects_serialization OBJECT ${LINUX_SOURCES})
target_compile_definitions(objects_serialization PUBLIC KTL_CORE_LIB)
add_library(${lib_Serialization} STATIC $<TARGET_OBJECTS:objects_serialization>)

if(BUILD_SF_NATIVE)
    set_property(TARGET objects_serialization PROPERTY CXX_SCAN_FOR_MODULES ON)
    # The Linux KTL PAL references KXM and KBitmap from the full archive.
    target_link_libraries(${lib_Serialization} ${Ktlfull})
else()
    target_link_libraries(${lib_Serialization} ${Ktlcore})
endif()
set_target_properties(${lib_Serialization} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
