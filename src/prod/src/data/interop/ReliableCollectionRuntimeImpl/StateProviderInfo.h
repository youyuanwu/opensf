// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
struct StateProvider_Info;

#define STATE_PROVIDER_ENCODED_INFO_MARKER L'0'
namespace Data
{
    namespace Interop
    {
        class StateProviderInfo :
            public KObject<StateProviderInfo>,
            public KShared<StateProviderInfo>
        {

        public:
            typedef KSharedPtr<StateProviderInfo> SPtr;

            __declspec(property(get = get_Version)) wchar_t Version;
            wchar_t get_Version() const;

            __declspec(property(get = get_Kind)) StateProviderKind Kind;
            StateProviderKind get_Kind() const;

            __declspec(property(get = get_Lang)) KString::SPtr Lang;
            KString::SPtr get_Lang() const;

            __declspec(property(get = get_LangMetadata)) KString::SPtr LangMetadata;
            KString::SPtr get_LangMetadata() const;

            static ktl::StatusCode FromPublicApi(
                /* [in] */ KAllocator& allocator,
                /* [in] */ KStringView const & lang,
                /* [in] */ StateProvider_Info& stateProvider_Info,
                /* [out] */ StateProviderInfo::SPtr& stateProviderInfo);

            static ktl::StatusCode FromStateProvider(
                /* [in] */ TxnReplicator::IStateProvider2* stateProvider,
                /* [in] */ KStringView const & lang,
                /* [out] */ StateProviderInfo& stateProviderInfo);

            ktl::StatusCode ToPublicApi(
                /* [out] */ StateProvider_Info& stateProvider_Info);

            ktl::StatusCode Encode(
                /* [out] */ KString::SPtr& encodedString);

            static ktl::StatusCode Decode(
                /* [in] */ KAllocator& allocator,
                /* [in] */ KString const & encodedString,
                /* [out] */ StateProviderInfo::SPtr& stateProviderInfo);

        private:

            wchar_t version_;
            StateProviderKind kind_;
            KString::SPtr lang_;
            KString::SPtr langMetadata_;
        };
    }
}
