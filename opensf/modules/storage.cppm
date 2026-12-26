module;

#include "Common/Atomics.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/ISizeEstimator.h"
#include "Common/JsonReaderHelper.h"
#include "Common/JsonWriter.h"
#include "Common/NamingUri.h"
#include "Common/ScopedHeap.h"
#include "Common/StringCollection.h"
#include "ServiceModel/Constants.h"
#include "Common/CommonConfig.h"
#include "Common/FormatHandler.h"
#include "ServiceModel/ServiceModelConfig.h"
#include "ServiceModel/ProgressUnitType.h"
#include "ServiceModel/ProgressUnit.h"
#include "ServiceModel/store/RestoreSettings.h"
#include "ServiceModel/StringList.h"
#include "ServiceModel/management/ImageStore/Constants.h"
#include "ServiceModel/management/ImageStore/CopyFlag.h"
#include "ServiceModel/management/ImageStore/ImageStoreCopyDescription.h"
#include "ServiceModel/management/ImageStore/ImageStoreListDescription.h"
#include "ServiceModel/management/FileStoreService/FileState.h"
#include "ServiceModel/management/FileStoreService/StoreFileVersion.h"
#include "ServiceModel/management/FileStoreService/StoreFileInfo.h"
#include "ServiceModel/management/FileStoreService/StoreFolderInfo.h"
#include "ServiceModel/management/FileStoreService/storecontentinfo.h"
#include "ServiceModel/management/FileStoreService/uploadsessioninfo.h"
#include "ServiceModel/management/FileStoreService/uploadsession.h"
#include "ServiceModel/management/FileStoreService/StorePagedContentInfo.h"
#include "ServiceModel/management/FileStoreService/UploadChunkContentDescription.h"

export module opensf.servicemodel.storage;

// Parse the delayed formatting overloads before importers instantiate them.
template std::wstring Common::detail::wformat_handler::operator()(
    std::wstring const &, Management::FileStoreService::StoreFolderInfo const &) const;

export namespace Common
{
    using ::Common::DateTime;
    using ::Common::Guid;
    using ::Common::NamingUri;
    using ::Common::StringCollection;
}

export namespace ServiceModel
{
    using ::ServiceModel::ProgressUnit;
    using ::ServiceModel::ProgressUnitSPtr;
    using ::ServiceModel::ServiceModelConfig;
    using ::ServiceModel::StringList;
}

export namespace Store
{
    using ::Store::RestoreSettings;
}

export namespace Management::ImageStore
{
    using ::Management::ImageStore::Constants;
    using ::Management::ImageStore::ImageStoreCopyDescription;
    using ::Management::ImageStore::ImageStoreListDescription;
}

export namespace Management::FileStoreService
{
    using ::Management::FileStoreService::StoreContentInfo;
    using ::Management::FileStoreService::StoreFileInfo;
    using ::Management::FileStoreService::StoreFileVersion;
    using ::Management::FileStoreService::StoreFolderInfo;
    using ::Management::FileStoreService::StorePagedContentInfo;
    using ::Management::FileStoreService::UploadChunkContentDescription;
    using ::Management::FileStoreService::UploadSession;
    using ::Management::FileStoreService::UploadSessionInfo;
}
