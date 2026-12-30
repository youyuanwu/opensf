#include "data/interop/ReliableCollectionRuntimeImpl/RuntimeApiTypes.h"
#include "data/txnreplicator/statemanager/MetadataTypes.h"
#include "data/common/DataCommon.h"
#include "data/interop/ReliableCollectionRuntimeImpl/StateProviderInfo.h"

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;
    using Data::Interop::StateProviderInfo;

    const suite<"ProviderMetadata"> tests = []
    {
        "ProviderMetadata/CompactFormatPreservesUtf16AndPublicKind"_test = []
        {
            KtlSystem * system = nullptr;
            expect(KtlSystem::Initialize(false, &system) == STATUS_SUCCESS) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto & allocator = system->NonPagedAllocator();
            StateProvider_Info info{opensf::data::StateProviderInfoV1Size, StateProvider_Kind_ConcurrentQueue, L"key-\u03bb"};
            StateProviderInfo::SPtr provider;
            expect(StateProviderInfo::FromPublicApi(allocator, L"CSHARP", info, provider) == STATUS_SUCCESS) << fatal;
            KString::SPtr encoded;
            expect(provider->Encode(encoded) == STATUS_SUCCESS) << fatal;
            expect(encoded->Compare(L"0\1\2CSHARP\nkey-\u03bb") == 0);
            StateProviderInfo::SPtr decoded;
            expect(StateProviderInfo::Decode(allocator, *encoded, decoded) == STATUS_SUCCESS) << fatal;
            expect(decoded->Lang->Compare(L"CSHARP") == 0);
            StateProvider_Info output{};
            expect(decoded->ToPublicApi(output) == STATUS_SUCCESS) << fatal;
            expect(output.Size == info.Size && output.Kind == info.Kind);
            expect(output.LangMetadata && std::wstring_view(output.LangMetadata) == info.LangMetadata);
        };

        "ProviderMetadata/ManagedNamesAndInvalidHeaders"_test = []
        {
            KtlSystem * system = nullptr;
            expect(KtlSystem::Initialize(false, &system) == STATUS_SUCCESS) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto & allocator = system->NonPagedAllocator();
            auto decode = [&](wchar_t const * value, ktl::StatusCode status) {
                KString::SPtr encoded;
                expect(KString::Create(encoded, allocator, value) == STATUS_SUCCESS) << fatal;
                StateProviderInfo::SPtr decoded;
                expect(StateProviderInfo::Decode(allocator, *encoded, decoded) == status) << fatal;
                return decoded;
            };
            auto dictionary = decode(L"Microsoft.ServiceFabric.Data.Collections.DistributedDictionary`2", STATUS_SUCCESS);
            expect(dictionary->Kind == Data::StateProviderKind::ReliableDictionary_Compat);
            auto queue = decode(L"Microsoft.ServiceFabric.Data.Collections.ReliableConcurrentQueue.ReliableConcurrentQueue`1", STATUS_SUCCESS);
            expect(queue->Kind == Data::StateProviderKind::ConcurrentQueue);
            decode(L"Microsoft.ServiceFabric.Data.Collections.DistributedQueue", STATUS_NOT_IMPLEMENTED);
            decode(L"0\1\1missing-separator", STATUS_INVALID_PARAMETER);
            decode(L"0\2\1\n", STATUS_INVALID_PARAMETER);
        };
    };
}
