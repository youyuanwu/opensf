set(package "${CMAKE_BINARY_DIR}/samples/EchoPackage")
configure_file(ApplicationManifest.xml "${package}/ApplicationManifest.xml" COPYONLY)
configure_file(Echo/ServiceManifest.xml "${package}/Echo/ServiceManifest.xml" COPYONLY)

add_executable(EchoService main.cpp)
configure_sf_service_executable(EchoService EchoService FabricUUID)
set_property(TARGET EchoService PROPERTY CXX_SCAN_FOR_MODULES ON)
target_link_libraries(EchoService PRIVATE OpenSFTcpServer opensf::runtime_module)
set_target_properties(EchoService PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${package}/Echo/Code")
