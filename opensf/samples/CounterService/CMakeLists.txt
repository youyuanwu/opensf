set(package "${CMAKE_BINARY_DIR}/samples/CounterPackage")
configure_file(ApplicationManifest.xml "${package}/ApplicationManifest.xml" COPYONLY)
configure_file(Counter/ServiceManifest.xml "${package}/Counter/ServiceManifest.xml" COPYONLY)

add_executable(CounterService main.cpp)
configure_sf_service_executable(CounterService CounterService FabricUUID InternalFabricUUID)
target_link_libraries(CounterService PRIVATE opensf::com FabricRuntimeShared)
set_target_properties(CounterService PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${package}/Counter/Code")
