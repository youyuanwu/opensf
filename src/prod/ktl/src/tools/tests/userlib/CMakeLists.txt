include_directories("./")

add_library(objects_KmUnitUser OBJECT ../KTestPrintf.cpp ../CommandLineParser.cpp)
if(NOT BUILD_SF_NATIVE)
    target_sources(objects_KmUnitUser PRIVATE ../kmuser.cpp)
    target_compile_definitions(objects_KmUnitUser PRIVATE KM_LIBRARY)
endif()

add_library(${lib_KmUnitUser} STATIC $<TARGET_OBJECTS:objects_KmUnitUser>)

set_target_properties(${lib_KmUnitUser} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

