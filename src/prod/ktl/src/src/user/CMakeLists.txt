#
# Only enable this when you want to enable allocation tracking on retail build
#
#add_definitions(-DTRACK_ALLOCATIONS)

set( CORE_SOURCES
    ../KtlTrackedMutex.cpp
    ../KtlUtf.cpp
    ../kevent.cpp
    ../KtlCoreAllocator.cpp
    ../KtlSystemCoreImp.cpp
    ../kmemchannel.cpp
   )

set( FULL_SOURCES
    ../kbuffer.cpp
    ../ktlbase.cpp
    ../KtlSystemBase.cpp
    ../kwstring.cpp
    ../kchecksum.cpp
    ../kvariant.cpp

    ../ksynchronizer.cpp
    ../kstringview.cpp
    ../KTrace.cpp
    ../kiobuffer.cpp
    ../KAsyncContext.cpp
    ../KResumable.cpp
    ../KAsyncEvent.cpp
    ../KAsyncService.cpp
    ../kvolumenamespace.cpp
    ../kuri.cpp

    ../KQuotaGate.cpp
    ../kblockfile.cpp
    ../KTimer.cpp
    ../KBlockDevice.cpp

    ../kinstrumentop.cpp

    ../KXmlParser.cpp
    ../KDom.cpp
    ../kdompath.cpp

    ../KTpl.cpp
    ../kfilestream.cpp

    ../kthreadpool.cpp

    ../KtlFileStatus.cpp
    ../KtlAsyncFile.cpp
    ../BlockFileBackend.cpp
)

if(NOT BUILD_SF_NATIVE)
    message(FATAL_ERROR "KTL requires the OpenSF worker pool. Configure from the repository root with cmake --preset linux-dev or linux-release.")
endif()
set_source_files_properties(../kthreadpool.cpp ../KTimer.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/opensf/threadpool")

################################### KTL CORE ##################################
if(LINUX)
    list(APPEND CORE_SOURCES ../IUnknown.Linux.cpp)
endif()
add_library(opensf_utf16 OBJECT "${CMAKE_SOURCE_DIR}/opensf/Utf16.cpp")
add_library(opensf::utf16 ALIAS opensf_utf16)
set_property(TARGET opensf_utf16 PROPERTY INCLUDE_DIRECTORIES "")
target_include_directories(opensf_utf16 PUBLIC "${CMAKE_SOURCE_DIR}/opensf/include")
if(LINUX)
    target_link_libraries(opensf_utf16 PUBLIC PkgConfig::ICU_UC)
    # Keep SF's 16-bit wide functions local; system libraries expect 32-bit wchar_t.
    target_sources(opensf_utf16 PRIVATE ../wc16.c)
    set_source_files_properties(../wc16.c PROPERTIES COMPILE_OPTIONS "-fvisibility=hidden")
    add_library(SfWideString STATIC ../WideString.Linux.cpp)
    set_target_properties(SfWideString PROPERTIES CXX_SCAN_FOR_MODULES ON
        ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")
    target_link_options(SfWideString INTERFACE "LINKER:--exclude-libs,$<TARGET_FILE_NAME:SfWideString>")
    target_link_libraries(opensf_utf16 PUBLIC SfWideString)
endif()
add_library(${lib_ktlcore} STATIC ${CORE_SOURCES})
target_sources(${lib_ktlcore} PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS "${ktl_modules}"
    FILES "${ktl_modules}/ktl/core.cppm" "${ktl_modules}/ktl/core/channel.cppm"
          "${ktl_modules}/ktl/utf.cppm")
target_include_directories(${lib_ktlcore} PRIVATE ../../inc)
target_link_libraries(${lib_ktlcore} PUBLIC KtlFoundation PRIVATE opensf::utf16 opensf::os_system_module)
set_target_properties(${lib_ktlcore} PROPERTIES
    CXX_SCAN_FOR_MODULES ON CXX_COMPILER_LAUNCHER ""
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

################################### KTL FULL ##################################
add_library(objects_ktlfile OBJECT ../KtlNativeFile.cpp)
target_link_libraries(objects_ktlfile PRIVATE opensf::utf16 opensf::os_module)
add_library(objects_ktlfull OBJECT ${FULL_SOURCES})
target_sources(objects_ktlfull PUBLIC FILE_SET CXX_MODULES
    BASE_DIRS "${ktl_modules}"
    FILES "${ktl_modules}/ktl.cppm"
          "${ktl_modules}/ktl/threadpool.cppm" "${ktl_modules}/ktl/async.cppm"
          "${ktl_modules}/ktl/coroutines.cppm"
          "${ktl_modules}/ktl/events.cppm" "${ktl_modules}/ktl/service.cppm"
          "${ktl_modules}/ktl/timer.cppm" "${ktl_modules}/ktl/tasks.cppm"
          "${ktl_modules}/ktl/deferred.cppm" "${ktl_modules}/ktl/queues.cppm"
          "${ktl_modules}/ktl/quota.cppm"
          "${ktl_modules}/ktl/file_status.cppm" "${ktl_modules}/ktl/volume.cppm"
          "${ktl_modules}/ktl/blockfile.cppm" "${ktl_modules}/ktl/blockdevice.cppm"
          "${ktl_modules}/ktl/stream.cppm" "${ktl_modules}/ktl/filestream.cppm"
          "${ktl_modules}/ktl/system.cppm" "${ktl_modules}/ktl/buffers.cppm"
          "${ktl_modules}/ktl/runtime.cppm" "${ktl_modules}/ktl/instrumentation.cppm"
          "${ktl_modules}/ktl/trace.cppm"
          "${ktl_modules}/ktl/buffers/checksum.cppm" "${ktl_modules}/ktl/buffers/io.cppm"
          "${ktl_modules}/ktl/text.cppm" "${ktl_modules}/ktl/text/strings.cppm"
          "${ktl_modules}/ktl/text/datetime.cppm" "${ktl_modules}/ktl/uri.cppm"
          "${ktl_modules}/ktl/xml.cppm" "${ktl_modules}/ktl/dom.cppm"
          "${ktl_modules}/ktl/dom/path.cppm" "${ktl_modules}/ktl/dom/output.cppm"
          "${ktl_modules}/ktl/dom/nodes.cppm" "${ktl_modules}/ktl/dom/variant.cppm"
    PRIVATE FILE_SET ktl_internal TYPE CXX_MODULES
    BASE_DIRS "${ktl_modules}"
    FILES "${ktl_modules}/ktl/numbers.cppm" "${ktl_modules}/ktl/file_backend.cppm"
          "${ktl_modules}/ktl/win_error.cppm")
set_property(TARGET objects_ktlfull PROPERTY CXX_COMPILER_LAUNCHER "")
target_include_directories(objects_ktlfull PRIVATE ../../inc)
target_compile_definitions(objects_ktlfull PRIVATE KTL_FULL_LIB)
if(BUILD_TESTING)
    target_compile_definitions(objects_ktlfull PRIVATE OPENSF_KTL_COROUTINE_TESTS)
endif()
add_library(${lib_ktlfull} STATIC $<TARGET_OBJECTS:objects_ktlfile>
                                  $<TARGET_OBJECTS:objects_ktlfull>)

target_link_libraries(objects_ktlfull PUBLIC ${lib_ktlcore} ktltrace PRIVATE opensf::os_module opensf::utf16)
set_target_properties(opensf_utf16 objects_ktlfile
    objects_ktlfull PROPERTIES CXX_SCAN_FOR_MODULES ON)
foreach(target objects_ktlfull ${lib_ktlcore} ${lib_ktlfull})
    target_link_libraries(${target} PRIVATE Threads::Threads)
endforeach()
target_link_libraries(${lib_ktlfull} PUBLIC ktl_headers)
target_link_libraries(${lib_ktlfull} PRIVATE opensf::os_module OpenSFWorkerPool OpenSFTimerService)
set_target_properties(${lib_ktlfull} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
