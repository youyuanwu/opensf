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
add_library(${lib_Serialization} STATIC $<TARGET_OBJECTS:objects_serialization>)

if(BUILD_SF_NATIVE)
    set_target_properties(objects_serialization PROPERTIES CXX_SCAN_FOR_MODULES ON OPENSF_EAGER_TEMPLATES ON)
    target_include_directories(objects_serialization PRIVATE "${CMAKE_SOURCE_DIR}/opensf/include")
    target_link_libraries(objects_serialization PRIVATE ${Ktlcore})
endif()
target_link_libraries(${lib_Serialization} ${Ktlcore})
set_target_properties(${lib_Serialization} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
