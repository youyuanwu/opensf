#include "RuntimeApiTypes.h"
#include "AllocationTags.h"
#include "data/txnreplicator/statemanager/MetadataTypes.h"
#include "data/common/DataCommon.h"
#include "StateProviderInfo.h"

using namespace Data::Interop;

ktl::StatusCode StateProviderInfo::FromPublicApi(
    /* [in] */ KAllocator & allocator,
    /* [in] */ KStringView const & lang,
    /* [in] */ StateProvider_Info & info,
    /* [out] */ StateProviderInfo::SPtr & result)
{
    if (info.Size != opensf::data::StateProviderInfoV1Size)
        return STATUS_INVALID_PARAMETER;

    auto created = _new(RELIABLECOLLECTIONRUNTIME_TAG, allocator) StateProviderInfo();
    if (!created)
        return Common::HResultValues::OutOfMemory;

    result = created;
    created->version_ = L'\1';
    created->kind_ = static_cast<StateProviderKind>(info.Kind);
    if (!lang.IsEmpty())
    {
        auto status = KString::Create(created->lang_, allocator, lang);
        RETURN_ON_FAILURE(status);
    }

    if (info.LangMetadata != nullptr)
    {
        auto status = KString::Create(created->langMetadata_, allocator, info.LangMetadata);
        RETURN_ON_FAILURE(status);
    }

    return STATUS_SUCCESS;
}

ktl::StatusCode StateProviderInfo::ToPublicApi(/* [out] */ StateProvider_Info & info)
{
    info.Size = opensf::data::StateProviderInfoV1Size;
    info.Kind = static_cast<StateProvider_Kind>(kind_);
    info.LangMetadata = langMetadata_ ? static_cast<LPCWSTR>(*langMetadata_) : nullptr;
    return STATUS_SUCCESS;
}
