// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "data/txnreplicator/statemanager/MetadataTypes.h"
#include "data/common/DataCommon.h"
#include "StateProviderInfo.h"

import std;
import opensf.common.tracing;

using namespace Data::Interop;

ktl::StatusCode StateProviderInfo::FromStateProvider(
    /* [in] */ TxnReplicator::IStateProvider2* stateProvider,
    /* [in] */ KStringView const & lang,
    /* [out] */ StateProviderInfo& stateProviderInfo)
{
    IStateProviderInfo* stateProviderInfoPtr = dynamic_cast<IStateProviderInfo*>(stateProvider);
    if (stateProviderInfoPtr == nullptr)
        return STATUS_INVALID_PARAMETER;

    stateProviderInfo.version_ = L'\1';

    stateProviderInfo.kind_ = stateProviderInfoPtr->GetKind();
    // Not Setting Lang when caller already asked data for a particular lang
    stateProviderInfo.langMetadata_ = stateProviderInfoPtr->GetLangTypeInfo(lang);

    return STATUS_SUCCESS;
}

ktl::StatusCode StateProviderInfo::Encode(
    /* [out] */ KString::SPtr& encodedString)
{
    if (Kind == StateProviderKind::ReliableDictionary_Compat)
    { 
        encodedString = LangMetadata;
    }
    else
    {
        KString::SPtr result;
        ktl::StatusCode status = KString::Create(result, GetThisAllocator());
        if (!ktl::status::succeeded(status))
            return status;

        if (!result->AppendChar(STATE_PROVIDER_ENCODED_INFO_MARKER))
            return STATUS_INSUFFICIENT_RESOURCES;

        if (!result->AppendChar(version_))
            return STATUS_INSUFFICIENT_RESOURCES;

        if (!result->AppendChar((wchar_t)kind_))
            return STATUS_INSUFFICIENT_RESOURCES;

        if (lang_ != nullptr && !result->Concat(const_cast<KString &>(*lang_)))
            return STATUS_INSUFFICIENT_RESOURCES;

        if (!result->AppendChar(L'\n'))
            return STATUS_INSUFFICIENT_RESOURCES;

        if (langMetadata_ != nullptr && !result->Concat(const_cast<KString &>(*langMetadata_)))
            return STATUS_INSUFFICIENT_RESOURCES;

        encodedString = result;
    }

    return STATUS_SUCCESS;
}

ktl::StatusCode StateProviderInfo::Decode(
    /* [in] */ KAllocator& allocator,
    /* [in] */ KString const & encodedString,
    /* [out] */ StateProviderInfo::SPtr& stateProviderInfo)
{
    wchar_t* ptr;
    std::uint32_t pos;
    std::uint32_t termCharPos;
    if (encodedString.IsNull() || encodedString.IsEmpty())
        return STATUS_INVALID_PARAMETER;

    StateProviderInfo* created = _new(RELIABLECOLLECTIONRUNTIME_TAG, allocator) StateProviderInfo();
    if (!created)
        return Common::HResultValues::OutOfMemory;

    stateProviderInfo = created;

    ptr = static_cast<wchar_t*>(encodedString);
    pos = 0;
    if (*ptr == STATE_PROVIDER_ENCODED_INFO_MARKER)
    {
        pos++;

        // new Encoding Format
        // 1 char Marker('0') to idenfity new encoding format. '0' has been used because existing typename strings are C# identifiers and C# identifiers do not start with number 
        // 1 wchar Version
        // 1 wchar kind
        // language name terminated by '\n'
        // language metadata 

        if (encodedString.Length() < 3) // 1 - marker, 1 - version, 1 - kind
            return STATUS_INVALID_PARAMETER;


        if (*(ptr + pos) != L'\1')
            return STATUS_INVALID_PARAMETER;

        created->version_ = L'\1'; pos++;

        created->kind_ = (StateProviderKind)(*(ptr + pos)); pos++;

        if (encodedString.Find('\n', termCharPos))
        {
            ktl::StatusCode status = KString::Create(created->lang_, allocator, termCharPos - pos + 1); // +1 for null term
            if (!ktl::status::succeeded(status))
                return status;

            while (pos < termCharPos)
            {
                created->lang_->AppendChar(*(ptr + pos));
                pos++;
            }

            if (!created->lang_->SetNullTerminator())
                return STATUS_INSUFFICIENT_RESOURCES;

            pos++; // skip terminating char '\n'

            if (pos < encodedString.Length())
            {
                status = KString::Create(created->langMetadata_, allocator, ptr + pos);
                if (!ktl::status::succeeded(status))
                    return status;
            }
        }
        else
            return STATUS_INVALID_PARAMETER;
    }
    else // Compat
    {
        created->version_ = L'\1';

        std::wstring_view typeName(ptr, encodedString.Length());
        if (typeName.starts_with(L"Microsoft.ServiceFabric.Data.Collections.DistributedDictionary"))
            created->kind_ = StateProviderKind::ReliableDictionary_Compat;
        else if (typeName.starts_with(L"Microsoft.ServiceFabric.Data.Collections.ReliableConcurrentQueue.ReliableConcurrentQueue"))
            created->kind_ = StateProviderKind::ConcurrentQueue;
        else if (typeName.starts_with(L"Microsoft.ServiceFabric.Data.Collections.DistributedQueue"))
            return STATUS_NOT_IMPLEMENTED;
        else
            return STATUS_INVALID_PARAMETER;

        ktl::StatusCode status = KString::Create(created->lang_, allocator, L"CSHARP");
        if (!ktl::status::succeeded(status))
            return status;

        status = KString::Create(created->langMetadata_, allocator, ptr);
        if (!ktl::status::succeeded(status))
            return status;
    }

    return STATUS_SUCCESS;
}

wchar_t StateProviderInfo::get_Version() const { return version_; }

Data::StateProviderKind StateProviderInfo::get_Kind() const { return kind_; }

KString::SPtr StateProviderInfo::get_Lang() const { return lang_; }

KString::SPtr StateProviderInfo::get_LangMetadata() const { return langMetadata_; }
