module;

#include "ServiceModel/StorageTypes.h"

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
