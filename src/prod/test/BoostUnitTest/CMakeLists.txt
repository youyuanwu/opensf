find_package(Boost CONFIG REQUIRED)
set(fabric_common ../../src/retail/native/FabricCommon)
add_library(SfTestHost OBJECT
    btest.cpp
    NativeTestConfig.cpp
    ${fabric_common}/CommonRuntime.cpp
    ${fabric_common}/lib/TraceTemplates.Linux.c
    ${fabric_common}/TraceWrapper.Linux.c
    ${fabric_common}/TraceBinaryWrapper.Linux.c)
target_include_directories(SfTestHost PRIVATE ../../src/Common)
target_compile_definitions(SfTestHost PUBLIC BOOST_TEST_ENABLED NO_INLINE_EVENTDESCCREATE
    PRIVATE "$<$<COMPILE_LANGUAGE:C>:SF_USE_SYSTEM_LTTNG>")
target_link_libraries(SfTestHost PUBLIC Boost::headers PRIVATE Common)
# Pull in Common's PAL startup (including SIGPIPE handling) and SF trace bridge
# before the standalone KTL tracing archive can satisfy this symbol.
target_link_options(SfTestHost INTERFACE "LINKER:--undefined=LttngTraceWrapper")
