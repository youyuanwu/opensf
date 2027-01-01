set( SOURCES
  ./KXMApi.cpp
  ./KXMApiUser.cpp
  ./KXMApiKernel.cpp
)

add_library(${lib_KxmUser} STATIC ${SOURCES})
target_include_directories(${lib_KxmUser} PUBLIC inc ../common)
target_link_libraries(${lib_KxmUser} PRIVATE ${lib_ktlfull} opensf::os_module opensf::utf16)
set_target_properties(${lib_KxmUser} PROPERTIES
    CXX_SCAN_FOR_MODULES ON
    ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")
