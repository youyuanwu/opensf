// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentConfig.h"
#include "client/ClientConfig.h"
#include "Common/WaitHandle.h"
#include "api/wrappers/FabricClientTypes.h"
import opensf.fabricruntime;
import opensf.fabricimagestore.internal;
import opensf.fabrictokenvalidationservice.internal;
#include "ServiceModel/ProgressUnitType.h"
#include "ServiceModel/QueryResultTypes.h"
#include "api/definitions/INativeImageStoreProgressEventHandler.h"
#include "api/definitions/ISecondaryEventHandler.h"
#include "api/definitions/IStoreEnumerator.h"
#include "api/definitions/IStoreItemMetadataEnumerator.h"
#include "api/definitions/IStoreItemEnumerator.h"
#include "api/definitions/IStoreNotificationEnumerator.h"
#include "api/definitions/ITokenValidationService.h"
#include "api/definitions/ITokenValidationServiceAgent.h"
#include "api/definitions/ITokenValidationServiceAgentFactory.h"
#include "api/wrappers/ComGetApplicationTypePagedListResult.h"
#include "api/wrappers/ComGetNodeListResult.h"
#include "api/wrappers/ComProxyNativeImageStoreProgressEventHandler.h"
#include "api/wrappers/ComProxySecondaryEventHandler.h"
#include "api/wrappers/ComTokenValidationServiceAgentFactory.h"

#include "TestClientFactory.h"
#include "Naming/ComCallbackWaiter.h"

import std;
import boost.ut;
import opensf.api.proxies;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace ClientTest
{
    using namespace Common;
    using namespace Client;
    using namespace ServiceModel;
    using namespace Api;
    using namespace Naming;

    const StringLiteral ComFabricClientTestSource = "ComFabricClientTest";

    class ComFabricClientTest
    {
    protected:
        ~ComFabricClientTest() { expect(MethodCleanup()) << fatal; }
        bool MethodCleanup();

    };


    //
    // This test verifies that the comfabricclient reference count is properly maintained
    // across begin and end calls.
    //
    namespace ComFabricClientTestSuite
    {
    struct Cases : ComFabricClientTest
    {
        void NodeListSupportsBothInterfaceVersions();
        void PagedApplicationTypesOwnPublicItems();
        void ImageStoreProgressProxyRetainsHandler();
        void SecondaryCallbackRetainsEnumerators();
        void ServiceAgentRetainsProxyUntilUnregister();
        void InvalidNetworkCompletesWithoutDispatch();
        void RefCountTest();
    };

    void Cases::NodeListSupportsBothInterfaceVersions()
    {
        auto wrapper = make_com<ComGetNodeListResult>(
            std::vector<NodeQueryResult>{}, std::make_unique<PagingStatus>(L"next"));
        ComPointer<IFabricGetNodeListResult> nodes;
        expect(wrapper->QueryInterface(IID_IFabricGetNodeListResult, nodes.VoidInitializationAddress()) == S_OK) << fatal;
        wrapper.Release();

        ComPointer<IFabricGetNodeListResult2> paged;
        expect(nodes->QueryInterface(IID_IFabricGetNodeListResult2, paged.VoidInitializationAddress()) == S_OK) << fatal;
        expect(nodes->get_NodeList() == paged->get_NodeList());
        nodes.Release();
        expect(paged->get_PagingStatus() != nullptr) << fatal;
        expect(std::wstring(paged->get_PagingStatus()->ContinuationToken) == L"next");
    }

    void Cases::PagedApplicationTypesOwnPublicItems()
    {
        ComPointer<IFabricGetApplicationTypePagedListResult> result;
        {
            std::vector<ApplicationTypeQueryResult> types;
            types.emplace_back(L"Worker", L"2.1", std::map<std::wstring, std::wstring>{{L"Port", L"8080"}},
                ApplicationTypeStatus::Available, L"");
            types.emplace_back(L"Gateway", L"3.0", std::map<std::wstring, std::wstring>{},
                ApplicationTypeStatus::Available, L"");
            auto paging = std::make_unique<PagingStatus>(L"page+2");
            auto wrapper = make_com<ComGetApplicationTypePagedListResult>(std::move(types), std::move(paging));
            expect(wrapper->QueryInterface(
                IID_IFabricGetApplicationTypePagedListResult, result.VoidInitializationAddress()) == S_OK) << fatal;
        }

        auto list = result->get_ApplicationTypePagedList();
        expect(list != nullptr) << fatal;
        expect(list->Count == 2u) << fatal;
        expect(list->Items != nullptr) << fatal;
        expect(std::wstring(list->Items[0].ApplicationTypeName) == L"Worker");
        expect(std::wstring(list->Items[1].ApplicationTypeVersion) == L"3.0");
        auto parameters = list->Items[0].DefaultParameters;
        expect(parameters != nullptr) << fatal;
        expect(parameters->Count == 1u) << fatal;
        expect(std::wstring(parameters->Items[0].Value) == L"8080");
        expect(result->get_PagingStatus() != nullptr) << fatal;
        expect(std::wstring(result->get_PagingStatus()->ContinuationToken) == L"page+2");

        auto empty = make_com<ComGetApplicationTypePagedListResult>(
            std::vector<ApplicationTypeQueryResult>{}, PagingStatusUPtr{});
        expect(empty->get_ApplicationTypePagedList() != nullptr) << fatal;
        expect(empty->get_ApplicationTypePagedList()->Count == 0u);
        expect(empty->get_ApplicationTypePagedList()->Items == nullptr);
        expect(empty->get_PagingStatus() == nullptr);
    }

    void Cases::ImageStoreProgressProxyRetainsHandler()
    {
        class ProgressHandler final : public IFabricNativeImageStoreProgressEventHandler, private ComUnknownBase
        {
            COM_INTERFACE_LIST1(ProgressHandler, IID_IFabricNativeImageStoreProgressEventHandler,
                IFabricNativeImageStoreProgressEventHandler)

        public:
            explicit ProgressHandler(bool & destroyed) : destroyed_(destroyed) {}
            ~ProgressHandler() override { destroyed_ = true; }

            HRESULT STDMETHODCALLTYPE GetUpdateInterval(DWORD * milliseconds) override
            {
                *milliseconds = 125;
                return S_OK;
            }

            HRESULT STDMETHODCALLTYPE OnUpdateProgress(
                ULONGLONG completed, ULONGLONG total, FABRIC_PROGRESS_UNIT_TYPE unit) override
            {
                expect(completed == 0x100000001ULL);
                expect(total == 0x200000002ULL);
                expect(unit == FABRIC_PROGRESS_UNIT_TYPE_BYTES);
                return E_ABORT;
            }

        private:
            bool & destroyed_;
        };

        expect(ComProxyNativeImageStoreProgressEventHandler::Create(nullptr).get() == nullptr);
        bool destroyed = false;
        {
            auto handler = make_com<ProgressHandler>(destroyed);
            auto proxy = ComProxyNativeImageStoreProgressEventHandler::Create(handler.GetRawPointer());
            handler.Release();
            expect(!destroyed) << fatal;
            TimeSpan interval;
            expect(proxy->GetUpdateInterval(interval).IsSuccess()) << fatal;
            expect(interval == TimeSpan::FromMilliseconds(125));
            expect(proxy->OnUpdateProgress(
                0x100000001ULL, 0x200000002ULL, ProgressUnitType::Bytes).ToHResult() == E_ABORT);
        }
        expect(destroyed);
    }

    void Cases::SecondaryCallbackRetainsEnumerators()
    {
        class EmptyStore final : public ComponentRoot, public IStoreEnumerator, public IStoreNotificationEnumerator
        {
        public:
            ErrorCode Enumerate(std::wstring const &, std::wstring const &, bool, IStoreItemEnumeratorPtr &) override
            {
                return ErrorCodeValue::NotImplemented;
            }
            ErrorCode EnumerateMetadata(std::wstring const &, std::wstring const &, bool, IStoreItemMetadataEnumeratorPtr &) override
            {
                return ErrorCodeValue::NotImplemented;
            }
            ErrorCode EnumerateKeyValueStore(std::wstring const & prefix, bool strict, IStoreItemEnumeratorPtr & items) override
            {
                expect(prefix == L"orders");
                expect(!strict);
                items = IStoreItemEnumeratorPtr(this, CreateComponentRoot());
                return ErrorCodeValue::Success;
            }
            ErrorCode EnumerateKeyValueStoreMetadata(
                std::wstring const & prefix, bool strict, IStoreItemMetadataEnumeratorPtr & items) override
            {
                expect(prefix == L"stock");
                expect(strict);
                items = IStoreItemMetadataEnumeratorPtr(this, CreateComponentRoot());
                return ErrorCodeValue::Success;
            }
            ErrorCode MoveNext() override { return ErrorCodeValue::EnumerationCompleted; }
            ErrorCode TryMoveNext(bool & success) override
            {
                success = false;
                return ErrorCodeValue::Success;
            }
            IStoreItemMetadataPtr GetCurrentItemMetadata() override { return {}; }
            IStoreItemPtr GetCurrentItem() override { return {}; }
            void Reset() override { ++resets; }
            int resets = 0;
        };

        class Secondary final : public IFabricSecondaryEventHandler, private ComUnknownBase
        {
            COM_INTERFACE_LIST1(Secondary, IID_IFabricSecondaryEventHandler, IFabricSecondaryEventHandler)

        public:
            HRESULT STDMETHODCALLTYPE OnCopyComplete(IFabricKeyValueStoreEnumerator * items) override
            {
                return items->QueryInterface(IID_IFabricKeyValueStoreEnumerator2, copy.VoidInitializationAddress());
            }
            HRESULT STDMETHODCALLTYPE OnReplicationOperation(IFabricKeyValueStoreNotificationEnumerator * items) override
            {
                return items->QueryInterface(IID_IFabricKeyValueStoreNotificationEnumerator2,
                    notifications.VoidInitializationAddress());
            }
            ComPointer<IFabricKeyValueStoreEnumerator2> copy;
            ComPointer<IFabricKeyValueStoreNotificationEnumerator2> notifications;
        };

        auto handler = make_com<Secondary>();
        std::weak_ptr<EmptyStore> borrowed;
        {
            auto store = std::make_shared<EmptyStore>();
            borrowed = store;
            auto proxy = CreateRootedProxy<ISecondaryEventHandler, ComProxySecondaryEventHandler>(
                static_cast<IFabricSecondaryEventHandler *>(handler.GetRawPointer()));
            expect(proxy->OnCopyComplete(IStoreEnumeratorPtr(store.get(), store)).IsSuccess()) << fatal;
            expect(proxy->OnReplicationOperation(IStoreNotificationEnumeratorPtr(store.get(), store)).IsSuccess()) << fatal;
        }

        expect(!borrowed.expired()) << fatal;
        BOOLEAN more = true;
        expect(handler->notifications->TryMoveNext(&more) == S_OK) << fatal;
        expect(!more);
        handler->notifications->Reset();
        expect(borrowed.lock()->resets == 1);
        handler->notifications.Release();

        ComPointer<IFabricKeyValueStoreItemEnumerator> items;
        ComPointer<IFabricKeyValueStoreItemMetadataEnumerator> metadata;
        expect(handler->copy->EnumerateByKey2(L"orders", false, items.InitializationAddress()) == S_OK) << fatal;
        expect(handler->copy->EnumerateMetadataByKey(L"stock", metadata.InitializationAddress()) == S_OK) << fatal;
        handler->copy.Release();
        expect(items->MoveNext() == FABRIC_E_ENUMERATION_COMPLETED);
        expect(metadata->MoveNext() == FABRIC_E_ENUMERATION_COMPLETED);

        ComPointer<IFabricKeyValueStoreItemEnumerator2> items2(items, IID_IFabricKeyValueStoreItemEnumerator2);
        ComPointer<IFabricKeyValueStoreItemMetadataEnumerator2> metadata2(
            metadata, IID_IFabricKeyValueStoreItemMetadataEnumerator2);
        expect(items2.GetRawPointer() != nullptr) << fatal;
        expect(metadata2.GetRawPointer() != nullptr) << fatal;
        items.Release();
        metadata.Release();
        more = true;
        expect(items2->TryMoveNext(&more) == S_OK) << fatal;
        expect(!more);
        items2.Release();
        expect(!borrowed.expired());
        more = true;
        expect(metadata2->TryMoveNext(&more) == S_OK) << fatal;
        expect(!more);
        metadata2.Release();
        expect(borrowed.expired());
    }

    void Cases::ServiceAgentRetainsProxyUntilUnregister()
    {
        class Service final : public IFabricTokenValidationService, private ComUnknownBase
        {
            COM_INTERFACE_LIST1(Service, IID_IFabricTokenValidationService, IFabricTokenValidationService)

        public:
            explicit Service(bool & destroyed) : destroyed_(destroyed) {}
            ~Service() override { destroyed_ = true; }
            HRESULT STDMETHODCALLTYPE BeginValidateToken(
                LPCWSTR, DWORD, IFabricAsyncOperationCallback *, IFabricAsyncOperationContext **) override
            {
                return E_NOTIMPL;
            }
            HRESULT STDMETHODCALLTYPE EndValidateToken(IFabricAsyncOperationContext *, void **) override
            {
                return E_NOTIMPL;
            }
            HRESULT STDMETHODCALLTYPE GetTokenServiceMetadata(IFabricTokenServiceMetadataResult **) override
            {
                return E_ABORT;
            }

        private:
            bool & destroyed_;
        };

        class Agent final : public ComponentRoot, public ITokenValidationServiceAgentFactory, public ITokenValidationServiceAgent
        {
        public:
            ErrorCode CreateTokenValidationServiceAgent(ITokenValidationServiceAgentPtr & result) override
            {
                result = ITokenValidationServiceAgentPtr(this, CreateComponentRoot());
                return ErrorCodeValue::Success;
            }
            void RegisterTokenValidationService(
                FABRIC_PARTITION_ID, FABRIC_REPLICA_ID id, ITokenValidationServicePtr const & handler, std::wstring & address) override
            {
                expect(id == 0x100000007LL);
                service = handler;
                address = L"service-address";
            }
            void UnregisterTokenValidationService(FABRIC_PARTITION_ID, FABRIC_REPLICA_ID) override
            {
                service = ITokenValidationServicePtr();
            }
            void Release() override { ++releases; }

            ITokenValidationServicePtr service;
            int releases = 0;
        };

        bool destroyed = false;
        auto native = std::make_shared<Agent>();
        ComTokenValidationServiceAgentFactory factory(ITokenValidationServiceAgentFactoryPtr(native.get(), native));
        ComPointer<IFabricTokenValidationServiceAgent> agent;
        expect(factory.CreateFabricTokenValidationServiceAgent(
            IID_IFabricTokenValidationServiceAgent, agent.VoidInitializationAddress()) == S_OK) << fatal;
        auto service = make_com<Service>(destroyed);
        ComPointer<IFabricStringResult> address;
        expect(agent->RegisterTokenValidationService(
            {}, 0x100000007LL, service.GetRawPointer(), address.InitializationAddress()) == S_OK) << fatal;
        service.Release();
        expect(!destroyed) << fatal;
        expect(native->service.get() != nullptr) << fatal;
        ComPointer<IFabricTokenServiceMetadataResult> metadata;
        expect(native->service->GetTokenServiceMetadata(metadata.InitializationAddress()).ToHResult() == E_ABORT);
        expect(agent->UnregisterTokenValidationService({}, 0x100000007LL) == S_OK) << fatal;
        expect(destroyed);
        agent.Release();
        expect(native->releases == 1);
        expect(std::wstring(address->get_String()) == L"service-address");
    }

    void Cases::InvalidNetworkCompletesWithoutDispatch()
    {
        auto client = make_com<ComFabricClient>(IClientFactoryPtr{});
        auto callback = make_com<ComCallbackWaiter>();
        ComPointer<IFabricAsyncOperationContext> context;
        FABRIC_NETWORK_DESCRIPTION description{};
        description.NetworkType = FABRIC_NETWORK_TYPE_LOCAL;
        expect(client->BeginCreateNetwork(L"test", &description, 1000,
            callback.GetRawPointer(), context.InitializationAddress()) == S_OK) << fatal;
        expect(context.GetRawPointer() != nullptr) << fatal;
        expect(context->IsCompleted());
        expect(callback->WaitOne(1000));
        expect(client->EndCreateNetwork(context.GetRawPointer()) == E_INVALIDARG);
    }

    void Cases::RefCountTest()
    {
        FabricNodeConfigSPtr config = std::make_shared<FabricNodeConfig>();
        IClientFactoryPtr factoryPtr;
        DWORD timeout = 2000;
        auto error = TestClientFactory::CreateLocalClientFactory(config, factoryPtr);
        expect(error.IsSuccess()) << fatal;

        ComPointer<ComFabricClient> comClient;
        auto hr = ComFabricClient::CreateComFabricClient(factoryPtr, comClient);
        expect(!FAILED(hr)) << fatal;

        ComPointer<ComCallbackWaiter> callbackWaiter = make_com<ComCallbackWaiter>();
        ComPointer<IFabricAsyncOperationContext> asyncOperation;

        comClient->BeginResolveServicePartition(
            L"fabric:/System",
            FABRIC_PARTITION_KEY_TYPE_STRING,
            (void*)L"dummy",
            nullptr,
            timeout, // wait for 2 seconds
            callbackWaiter.GetRawPointer(), // callback
            asyncOperation.InitializationAddress()); // context

        // set the com pointer to null before the callback fires(2 seconds)
        comClient.Release();

        // wait for 10 seconds for the callback to finish successfully.
        bool callbackSuccessful = callbackWaiter->WaitOne(timeout + 8000);

        expect(callbackSuccessful) << fatal;
    }

    static const boost::ut::suite<"ComFabricClientTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "ComFabricClientTestSuite/NodeListSupportsBothInterfaceVersions"_test = [] { Cases().NodeListSupportsBothInterfaceVersions(); };
        "ComFabricClientTestSuite/PagedApplicationTypesOwnPublicItems"_test = [] { Cases().PagedApplicationTypesOwnPublicItems(); };
        "ComFabricClientTestSuite/ImageStoreProgressProxyRetainsHandler"_test = [] { Cases().ImageStoreProgressProxyRetainsHandler(); };
        "ComFabricClientTestSuite/SecondaryCallbackRetainsEnumerators"_test = [] { Cases().SecondaryCallbackRetainsEnumerators(); };
        "ComFabricClientTestSuite/ServiceAgentRetainsProxyUntilUnregister"_test = [] { Cases().ServiceAgentRetainsProxyUntilUnregister(); };
        "ComFabricClientTestSuite/InvalidNetworkCompletesWithoutDispatch"_test = [] { Cases().InvalidNetworkCompletesWithoutDispatch(); };
        "ComFabricClientTestSuite/RefCountTest"_test = [] { Cases().RefCountTest(); };
    };
    }

    bool ComFabricClientTest::MethodCleanup()
    {
        ClientConfig::GetConfig().Test_Reset();

        return true;
    }

}
