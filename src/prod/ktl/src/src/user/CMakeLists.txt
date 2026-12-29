#
# Only enable this when you want to enable allocation tracking on retail build
#
#add_definitions(-DTRACK_ALLOCATIONS)

set( CORE_SOURCES
    ../kevent.cpp
    ../kspinlock.cpp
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
    ../kthread.cpp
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

    # KXM APIs used by kthreadpool
    ../kxm/user/KXMApi.cpp
    ../kxm/user/KXMApiUser.cpp
    ../kxm/user/KXMApiKernel.cpp

    ../kthreadpool.cpp

    ../knetworkendpoint.cpp
    ../palerr.cpp
    ../LinuxBlockFile.cpp
)

if(NOT BUILD_SF_NATIVE)
    message(FATAL_ERROR "KTL requires the OpenSF worker pool. Configure from the repository root with cmake --preset linux-dev or linux-release.")
endif()
set_source_files_properties(../kstringview.cpp ../kwstring.cpp ../kinstrumentop.cpp ../kawipcsharedmemory.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/opensf/include")
set_source_files_properties(../kthreadpool.cpp ../kxm/user/KXMApiUser.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/opensf/threadpool;${CMAKE_SOURCE_DIR}/src/prod/src")

include_directories("../../inc")
include_directories("../kxm/common/")
include_directories("../kxm/user/inc")

################################### KTL CORE ##################################
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
    # Keep the broker's 16-byte atomic operations lock-free.
    set_source_files_properties(../KPointer.cpp PROPERTIES COMPILE_OPTIONS "-mcx16")
endif()
add_library(objects_ktlnative OBJECT ../KtlUtf.cpp ../wc16.c)
target_link_libraries(objects_ktlnative PRIVATE PkgConfig::ICU_UC)
add_library(objects_ktlcore OBJECT ${CORE_SOURCES})
target_link_libraries(objects_ktlcore PRIVATE KtlSdkHeaders PkgConfig::ICU_UC)
target_compile_definitions(objects_ktlcore PUBLIC KTL_CORE_LIB)
add_library(${lib_ktlcore} STATIC $<TARGET_OBJECTS:objects_ktlnative> $<TARGET_OBJECTS:objects_ktlcore>)

set_target_properties(${lib_ktlcore} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

################################### KTL FULL ##################################
add_library(objects_ktlfull OBJECT ${FULL_SOURCES})
target_compile_definitions(objects_ktlfull PUBLIC KTL_FULL_LIB)
add_library(${lib_ktlfull} STATIC $<TARGET_OBJECTS:objects_ktlnative>
                                  $<TARGET_OBJECTS:objects_ktlcore>
                                  $<TARGET_OBJECTS:objects_ktlfull>)

set_source_files_properties(../KTimer.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/opensf/threadpool")
set_source_files_properties(../kthread.cpp ../KTpl.cpp ../kxm/user/KXMApi.cpp
    ../kxm/user/KXMApiKernel.cpp ../kxm/user/KXMApiUser.cpp PROPERTIES CXX_SCAN_FOR_MODULES ON)
target_link_libraries(objects_ktlfull PRIVATE KtlSdkHeaders opensf::os_module)
# Keep SF's 16-bit wide functions local; system libraries expect 32-bit wchar_t.
set_source_files_properties(../wc16.c PROPERTIES COMPILE_OPTIONS "-fvisibility=hidden")
add_library(SfWideString STATIC ../WideString.Linux.cpp)
set_target_properties(SfWideString PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${LIBRARY_OUTPUT_DIR}")
target_link_options(SfWideString INTERFACE "LINKER:--exclude-libs,$<TARGET_FILE_NAME:SfWideString>")
target_link_libraries(${lib_ktlcore} PRIVATE SfWideString PkgConfig::ICU_UC)
target_link_libraries(${lib_ktlfull} PRIVATE SfWideString PkgConfig::ICU_UC)
foreach(target objects_ktlcore objects_ktlfull ${lib_ktlcore} ${lib_ktlfull})
    target_link_libraries(${target} PRIVATE ${UUID_LIBRARY} Threads::Threads)
endforeach()
target_link_libraries(${lib_ktlfull} PRIVATE opensf::os_module OpenSFWorkerPool OpenSFTimerService rt ${lib_KtlLttng})
set_target_properties(${lib_ktlfull} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

