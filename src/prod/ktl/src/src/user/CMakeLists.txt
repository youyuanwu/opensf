#
# Only enable this when you want to enable allocation tracking on retail build
#
#add_definitions(-DTRACK_ALLOCATIONS)

set( CORE_SOURCES
    ../kevent.cpp
    ../kallocator.cpp
    ../KtlCoreAllocator.cpp
    ../KGuid.cpp
    ../KPointer.cpp
    ../KtlSystemCoreImp.cpp
    ../kmemchannel.cpp
   )

set( FULL_SOURCES
    ../kbuffer.cpp
    ../knodetable.cpp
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
    ../KAsyncEvent.cpp
    ../KAsyncService.cpp
    ../kvolumenamespace.cpp
    ../kuri.cpp
    ../kserial.cpp

    ../KQuotaGate.cpp
    ../kblockfile.cpp
    ../kbitmap.cpp
    ../KTimer.cpp
    ../KTextFile.cpp
    ../KBlockDevice.cpp
    ../kcachedblockfile.cpp
    ../krangelock.cpp
    ../kreadcache.cpp

    ../kinstrumentop.cpp

    ../KXmlParser.cpp
    ../KDom.cpp
    ../kdompath.cpp
    ../KDomPipe.cpp

    ../kresourcelock.cpp
    ../ktask.cpp

    ../KTpl.cpp
    ../kfilestream.cpp

    ../kthreadpool.cpp

    ../knetworkendpoint.cpp
    ../palerr.cpp
    ../KtlAsyncFile.cpp
    ../BlockFileBackend.cpp
)

if(NOT BUILD_SF_NATIVE)
    message(FATAL_ERROR "KTL requires the OpenSF worker pool. Configure from the repository root with cmake --preset linux-dev or linux-release.")
endif()
set_source_files_properties(../kthreadpool.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/opensf/threadpool;${CMAKE_SOURCE_DIR}/src/prod/src")
set_source_files_properties(../KtlAsyncFile.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/src/prod/src")

include_directories("../../inc")

################################### KTL CORE ##################################
find_package(stduuid CONFIG REQUIRED)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND CORE_SOURCES ../IUnknown.Linux.cpp)
endif()
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    # Keep the broker's 16-byte atomic operations lock-free.
    set_source_files_properties(../KPointer.cpp PROPERTIES COMPILE_OPTIONS "-mcx16")
endif()
add_library(opensf_utf16 OBJECT "${CMAKE_SOURCE_DIR}/opensf/Utf16.cpp" ../wc16.c)
add_library(opensf::utf16 ALIAS opensf_utf16)
set_property(TARGET opensf_utf16 PROPERTY INCLUDE_DIRECTORIES "")
target_include_directories(opensf_utf16 PUBLIC "${CMAKE_SOURCE_DIR}/opensf/include")
target_link_libraries(opensf_utf16 PUBLIC SfWideString PkgConfig::ICU_UC)
add_library(objects_ktlnative OBJECT ../KtlTrackedMutex.cpp ../KtlUtf.cpp)
target_link_libraries(objects_ktlnative PRIVATE opensf::utf16 Threads::Threads)
add_library(objects_ktlcore OBJECT ${CORE_SOURCES})
target_link_libraries(objects_ktlcore PRIVATE PkgConfig::ICU_UC stduuid opensf::os_module)
target_compile_definitions(objects_ktlcore PUBLIC KTL_CORE_LIB)
add_library(${lib_ktlcore} STATIC $<TARGET_OBJECTS:objects_ktlnative> $<TARGET_OBJECTS:objects_ktlcore>)

set_target_properties(${lib_ktlcore} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

################################### KTL FULL ##################################
add_library(objects_ktlfile OBJECT ../KtlNativeFile.cpp)
target_link_libraries(objects_ktlfile PRIVATE opensf::utf16 opensf::os_module)
add_library(objects_ktlfull OBJECT ${FULL_SOURCES})
target_compile_definitions(objects_ktlfull PUBLIC KTL_FULL_LIB)
add_library(${lib_ktlfull} STATIC $<TARGET_OBJECTS:objects_ktlnative>
                                  $<TARGET_OBJECTS:objects_ktlfile>
                                  $<TARGET_OBJECTS:objects_ktlcore>
                                  $<TARGET_OBJECTS:objects_ktlfull>)

set_source_files_properties(../KTimer.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/opensf/threadpool")
target_link_libraries(objects_ktlfull PRIVATE opensf::os_module opensf::utf16)
# Keep SF's 16-bit wide functions local; system libraries expect 32-bit wchar_t.
set_source_files_properties(../wc16.c PROPERTIES COMPILE_OPTIONS "-fvisibility=hidden")
add_library(SfWideString STATIC ../WideString.Linux.cpp)
set_target_properties(opensf_utf16 SfWideString objects_ktlnative objects_ktlcore objects_ktlfile
    objects_ktlfull PROPERTIES CXX_SCAN_FOR_MODULES ON)
set_target_properties(SfWideString PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")
target_link_options(SfWideString INTERFACE "LINKER:--exclude-libs,$<TARGET_FILE_NAME:SfWideString>")
foreach(target objects_ktlcore objects_ktlfull ${lib_ktlcore} ${lib_ktlfull})
    target_link_libraries(${target} PRIVATE Threads::Threads)
endforeach()
target_link_libraries(${lib_ktlcore} PRIVATE opensf::utf16 opensf::os_module)
target_link_libraries(${lib_ktlfull} PRIVATE opensf::utf16)
target_link_libraries(${lib_ktlfull} PRIVATE opensf::os_module OpenSFWorkerPool OpenSFTimerService rt ktltrace)
set_target_properties(${lib_ktlfull} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_library(KtlIpc STATIC EXCLUDE_FROM_ALL
        ../kawipcclient.cpp
        ../kawipcclientpipe.cpp
        ../kawipcclientserverconnection.cpp
        ../kawipceventwaiter.cpp
        ../kawipcheap.cpp
        ../kawipclifolist.cpp
        ../kawipcpipe.cpp
        ../kawipcringconsumer.cpp
        ../kawipcringproducer.cpp
        ../kawipcring.cpp
        ../kawipcserver.cpp
        ../kawipcserverclientconnection.cpp
        ../kawipcserverpipe.cpp
        ../kawipcserverpipeendpoint.cpp
        ../kawipcsharedmemory.cpp
    )
    target_compile_definitions(KtlIpc PRIVATE KTL_FULL_LIB)
    target_include_directories(KtlIpc PRIVATE "${CMAKE_SOURCE_DIR}/src/prod/src")
    target_link_libraries(KtlIpc PUBLIC ${lib_ktlfull} PRIVATE opensf::os_module Threads::Threads)
    set_target_properties(KtlIpc PROPERTIES
        CXX_SCAN_FOR_MODULES ON
        ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")
endif()
