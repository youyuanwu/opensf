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
                KAllocator& allocator,
                KStringView const & lang,
                StateProvider_Info& stateProvider_Info,
                StateProviderInfo::SPtr& stateProviderInfo);

            static ktl::StatusCode FromStateProvider(
                TxnReplicator::IStateProvider2* stateProvider,
                KStringView const & lang,
                StateProviderInfo& stateProviderInfo);

            ktl::StatusCode ToPublicApi(
                StateProvider_Info& stateProvider_Info);

            ktl::StatusCode Encode(
                KString::SPtr& encodedString);

            static ktl::StatusCode Decode(
                KAllocator& allocator,
                KString const & encodedString,
                StateProviderInfo::SPtr& stateProviderInfo);

        private:

            wchar_t version_;
            StateProviderKind kind_;
            KString::SPtr lang_;
            KString::SPtr langMetadata_;
        };
    }
}
