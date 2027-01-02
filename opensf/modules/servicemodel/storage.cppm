module;

#include "Serialization.h"

#include "ServiceModel/StorageTypes.h"
#include "ServiceModel/ProgressUnitType.h"
#include "ServiceModel/management/ImageStore/CopyFlag.h"
#include "ServiceModel/store/MigrationPhase.h"
#include "ServiceModel/store/MigrationState.h"
#include "ServiceModel/store/ProviderKind.h"

export module opensf.servicemodel.storage;
import std;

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
    namespace FileState
    {
        using ::Management::FileStoreService::FileState::Enum;
        using enum ::Management::FileStoreService::FileState::Enum;
        using ::Management::FileStoreService::FileState::WriteToTextWriter;
    }

    using ::Management::FileStoreService::StoreContentInfo;
    using ::Management::FileStoreService::StoreFileInfo;
    using ::Management::FileStoreService::StoreFileVersion;
    using ::Management::FileStoreService::StoreFolderInfo;
    using ::Management::FileStoreService::StorePagedContentInfo;
    using ::Management::FileStoreService::UploadChunkContentDescription;
    using ::Management::FileStoreService::UploadSession;
    using ::Management::FileStoreService::UploadSessionInfo;
}

export namespace ServiceModel::ProgressUnitType
{
    using ::ServiceModel::ProgressUnitType::Enum;
    using enum ::ServiceModel::ProgressUnitType::Enum;
    using ::ServiceModel::ProgressUnitType::ToPublicApi;
    using ::ServiceModel::ProgressUnitType::FromPublicApi;
    using ::ServiceModel::ProgressUnitType::WriteToTextWriter;
    using ::ServiceModel::ProgressUnitType::Trace;
}

export namespace Management::ImageStore::CopyFlag
{
    using ::Management::ImageStore::CopyFlag::Enum;
    using enum ::Management::ImageStore::CopyFlag::Enum;
    using ::Management::ImageStore::CopyFlag::EnumFromString;
    using ::Management::ImageStore::CopyFlag::EnumToString;
    using ::Management::ImageStore::CopyFlag::WriteToTextWriter;
    using ::Management::ImageStore::CopyFlag::FromPublicApi;
    using ::Management::ImageStore::CopyFlag::ToPublicApi;
}

export namespace Store::MigrationPhase
{
    using ::Store::MigrationPhase::Enum;
    using enum ::Store::MigrationPhase::Enum;
    using ::Store::MigrationPhase::WriteToTextWriter;
    using ::Store::MigrationPhase::ToPublic;
    using ::Store::MigrationPhase::FromPublic;
    using ::Store::MigrationPhase::Trace;
}

export namespace Store::MigrationState
{
    using ::Store::MigrationState::Enum;
    using enum ::Store::MigrationState::Enum;
    using ::Store::MigrationState::WriteToTextWriter;
    using ::Store::MigrationState::ToPublic;
    using ::Store::MigrationState::FromPublic;
    using ::Store::MigrationState::Trace;
}

export namespace Store::ProviderKind
{
    using ::Store::ProviderKind::Enum;
    using enum ::Store::ProviderKind::Enum;
    using ::Store::ProviderKind::WriteToTextWriter;
    using ::Store::ProviderKind::ToPublic;
    using ::Store::ProviderKind::FromPublic;
    using ::Store::ProviderKind::Trace;
}
