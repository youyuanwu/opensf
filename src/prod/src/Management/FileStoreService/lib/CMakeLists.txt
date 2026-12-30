set( LINUX_SOURCES
    ../CopyDescription.cpp
    ../Constants.cpp
    ../FileAsyncOperation.cpp
    ../FileCopyAsyncOperation.cpp
    ../FileDeleteAsyncOperation.cpp
    ../FileMetadata.cpp
    ../FileStoreClient.cpp
    ../FileStoreServiceConfig.cpp
    ../FileStoreServiceFactory.cpp
    ../FileStoreServiceMessage.cpp
    ../FileStoreServiceReplica.cpp
    ../FileUploadAsyncOperation.cpp
    ../ImpersonatedSMBCopyContext.cpp
    ../InternalFileStoreClient.cpp
    ../PartitionContext.cpp
    ../PendingWriteOperations.cpp
    ../ProcessRequestAsyncOperation.cpp
    ../ProcessCopyRequestAsyncOperation.cpp
    ../ProcessDeleteRequestAsyncOperation.cpp
    ../ProcessInternalListRequestAsyncOperation.cpp
    ../ProcessListRequestAsyncOperation.cpp
    ../ProcessUploadRequestAsyncOperation.cpp
    ../ReplicatedStoreWrapper.cpp
    ../ReplicationManager.cpp
    ../RequestManager.cpp
    ../StagingLocationInfo.cpp
    ../StoreTransactionAsyncOperation.cpp
    ../Utility.cpp
    ../VersionNumber.cpp
    ../UploadSessionMetadata.cpp
    ../uploadsessionmap.cpp
    ../processcommituploadsessionrequestasyncoperation.cpp
    ../processcreateuploadsessionrequestasyncoperation.cpp
    ../processdeleteuploadsessionrequestasyncoperation.cpp
    ../processlistuploadsessionrequestasyncoperation.cpp
    ../processuploadchunkrequestasyncoperation.cpp
    ../processuploadchunkcontentrequestasyncoperation.cpp
    ../processcheckexistencerequestasyncoperation.cpp
    ../FileStoreService.PerformanceCounters.cpp
)

include_directories("..")

add_library(objects_FileStoreService OBJECT ${LINUX_SOURCES})

if(BUILD_SF_NATIVE)
    set_target_properties(objects_FileStoreService PROPERTIES
        CXX_COMPILER_LAUNCHER "" CXX_SCAN_FOR_MODULES ON)
    target_link_libraries(objects_FileStoreService PRIVATE SfStoreRuntime)
    target_sources(objects_FileStoreService PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/filestore/metadata.cppm")
else()
    add_precompiled_header(objects_FileStoreService ../stdafx.h)
endif()

add_library(${lib_FileStoreService} STATIC $<TARGET_OBJECTS:objects_FileStoreService>)

set_target_properties(${lib_FileStoreService} PROPERTIES 
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR}) 

