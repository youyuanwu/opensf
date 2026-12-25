add_executable(sfctl main.cpp)
configure_sf_service_executable(sfctl sfctl FabricUUID)
target_link_libraries(sfctl PRIVATE FabricClient)
target_compile_definitions(sfctl PRIVATE ONEBOX_DIR="${CMAKE_SOURCE_DIR}/out/onebox")
