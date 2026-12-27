module;

#include "ServiceModel/StorageTypes.h"
#include "Management/FileStoreService/CopyDescription.h"
#include "Management/FileStoreService/StagingLocationInfo.h"

export module opensf.filestore.metadata;

export namespace Management::FileStoreService
{
    using ::Management::FileStoreService::CopyDescription;
    using ::Management::FileStoreService::StagingLocationInfo;
    using ::Management::FileStoreService::StoreFileVersion;
}
