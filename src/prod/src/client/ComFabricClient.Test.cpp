// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentConfig.h"
#include "client/ClientConfig.h"
#include "Common/WaitHandle.h"
#include "api/wrappers/FabricClientTypes.h"
#include <FabricRuntime.h>
#include <FabricImageStore_.h>
#include <FabricTokenValidationService_.h>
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
#include "api/wrappers/ComProxyNativeImageStoreProgressEventHandler.h"
#include "api/wrappers/ComProxySecondaryEventHandler.h"
#include "api/wrappers/ComTokenValidationServiceAgentFactory.h"

#include "TestClientFactory.h"
#include "Naming/ComCallbackWaiter.h"
#include <boost/test/unit_test.hpp>
#include "Common/boost-taef.h"

import std;
import opensf.api.proxies;
import opensf.common.tracing;

namespace ClientTest
{
    using namespace Common;
    using namespace Client;
    using namespace std;
    using namespace ServiceModel;
    using namespace Api;
    using namespace Naming;

    const StringLiteral ComFabricClientTestSource = "ComFabricClientTest";

    class ComFabricClientTest
    {
    protected:
        ~ComFabricClientTest() { BOOST_REQUIRE(MethodCleanup()); }
        TEST_METHOD_CLEANUP( MethodCleanup );

    };


    //
    // This test verifies that the comfabricclient reference count is properly maintained
    // across begin and end calls.
    //
    BOOST_FIXTURE_TEST_SUITE(ComFabricClientTestSuite,ComFabricClientTest)

    BOOST_AUTO_TEST_CASE(PagedApplicationTypesOwnPublicItems)
    {
        ComPointer<IFabricGetApplicationTypePagedListResult> result;
        {
            vector<ApplicationTypeQueryResult> types;
            types.emplace_back(L"Worker", L"2.1", map<wstring, wstring>{{L"Port", L"8080"}},
                ApplicationTypeStatus::Available, L"");
            types.emplace_back(L"Gateway", L"3.0", map<wstring, wstring>{},
                ApplicationTypeStatus::Available, L"");
            auto paging = make_unique<PagingStatus>(L"page+2");
            auto wrapper = make_com<ComGetApplicationTypePagedListResult>(move(types), move(paging));
            BOOST_REQUIRE_EQUAL(wrapper->QueryInterface(
                IID_IFabricGetApplicationTypePagedListResult, result.VoidInitializationAddress()), S_OK);
        }

        auto list = result->get_ApplicationTypePagedList();
        BOOST_REQUIRE(list != nullptr);
        BOOST_REQUIRE_EQUAL(list->Count, 2u);
        BOOST_REQUIRE(list->Items != nullptr);
        BOOST_CHECK(wstring(list->Items[0].ApplicationTypeName) == L"Worker");
        BOOST_CHECK(wstring(list->Items[1].ApplicationTypeVersion) == L"3.0");
        auto parameters = list->Items[0].DefaultParameters;
        BOOST_REQUIRE(parameters != nullptr);
        BOOST_REQUIRE_EQUAL(parameters->Count, 1u);
        BOOST_CHECK(wstring(parameters->Items[0].Value) == L"8080");
        BOOST_REQUIRE(result->get_PagingStatus() != nullptr);
        BOOST_CHECK(wstring(result->get_PagingStatus()->ContinuationToken) == L"page+2");

        auto empty = make_com<ComGetApplicationTypePagedListResult>(
            vector<ApplicationTypeQueryResult>{}, PagingStatusUPtr{});
        BOOST_REQUIRE(empty->get_ApplicationTypePagedList() != nullptr);
        BOOST_CHECK_EQUAL(empty->get_ApplicationTypePagedList()->Count, 0u);
        BOOST_CHECK(empty->get_ApplicationTypePagedList()->Items == nullptr);
        BOOST_CHECK(empty->get_PagingStatus() == nullptr);
    }

    BOOST_AUTO_TEST_CASE(ImageStoreProgressProxyRetainsHandler)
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
                BOOST_CHECK_EQUAL(completed, 0x100000001ULL);
                BOOST_CHECK_EQUAL(total, 0x200000002ULL);
                BOOST_CHECK(unit == FABRIC_PROGRESS_UNIT_TYPE_BYTES);
                return E_ABORT;
            }

        private:
            bool & destroyed_;
        };

        BOOST_CHECK(ComProxyNativeImageStoreProgressEventHandler::Create(nullptr).get() == nullptr);
        bool destroyed = false;
        {
            auto handler = make_com<ProgressHandler>(destroyed);
            auto proxy = ComProxyNativeImageStoreProgressEventHandler::Create(handler.GetRawPointer());
            handler.Release();
            BOOST_REQUIRE(!destroyed);
            TimeSpan interval;
            BOOST_REQUIRE(proxy->GetUpdateInterval(interval).IsSuccess());
            BOOST_CHECK(interval == TimeSpan::FromMilliseconds(125));
            BOOST_CHECK_EQUAL(proxy->OnUpdateProgress(
                0x100000001ULL, 0x200000002ULL, ProgressUnitType::Bytes).ToHResult(), E_ABORT);
        }
        BOOST_CHECK(destroyed);
    }

    BOOST_AUTO_TEST_CASE(SecondaryCallbackRetainsEnumerators)
    {
        class EmptyStore final : public ComponentRoot, public IStoreEnumerator, public IStoreNotificationEnumerator
        {
        public:
            ErrorCode Enumerate(wstring const &, wstring const &, bool, IStoreItemEnumeratorPtr &) override
            {
                return ErrorCodeValue::NotImplemented;
            }
            ErrorCode EnumerateMetadata(wstring const &, wstring const &, bool, IStoreItemMetadataEnumeratorPtr &) override
            {
                return ErrorCodeValue::NotImplemented;
            }
            ErrorCode EnumerateKeyValueStore(wstring const & prefix, bool strict, IStoreItemEnumeratorPtr & items) override
            {
                BOOST_CHECK(prefix == L"orders");
                BOOST_CHECK(!strict);
                items = IStoreItemEnumeratorPtr(this, CreateComponentRoot());
                return ErrorCodeValue::Success;
            }
            ErrorCode EnumerateKeyValueStoreMetadata(
                wstring const & prefix, bool strict, IStoreItemMetadataEnumeratorPtr & items) override
            {
                BOOST_CHECK(prefix == L"stock");
                BOOST_CHECK(strict);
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
        weak_ptr<EmptyStore> borrowed;
        {
            auto store = make_shared<EmptyStore>();
            borrowed = store;
            auto proxy = CreateRootedProxy<ISecondaryEventHandler, ComProxySecondaryEventHandler>(
                static_cast<IFabricSecondaryEventHandler *>(handler.GetRawPointer()));
            BOOST_REQUIRE(proxy->OnCopyComplete(IStoreEnumeratorPtr(store.get(), store)).IsSuccess());
            BOOST_REQUIRE(proxy->OnReplicationOperation(IStoreNotificationEnumeratorPtr(store.get(), store)).IsSuccess());
        }

        BOOST_REQUIRE(!borrowed.expired());
        BOOLEAN more = TRUE;
        BOOST_REQUIRE_EQUAL(handler->notifications->TryMoveNext(&more), S_OK);
        BOOST_CHECK(!more);
        handler->notifications->Reset();
        BOOST_CHECK_EQUAL(borrowed.lock()->resets, 1);
        handler->notifications.Release();

        ComPointer<IFabricKeyValueStoreItemEnumerator> items;
        ComPointer<IFabricKeyValueStoreItemMetadataEnumerator> metadata;
        BOOST_REQUIRE_EQUAL(handler->copy->EnumerateByKey2(L"orders", FALSE, items.InitializationAddress()), S_OK);
        BOOST_REQUIRE_EQUAL(handler->copy->EnumerateMetadataByKey(L"stock", metadata.InitializationAddress()), S_OK);
        handler->copy.Release();
        BOOST_CHECK_EQUAL(items->MoveNext(), FABRIC_E_ENUMERATION_COMPLETED);
        BOOST_CHECK_EQUAL(metadata->MoveNext(), FABRIC_E_ENUMERATION_COMPLETED);
        items.Release();
        BOOST_CHECK(!borrowed.expired());
        metadata.Release();
        BOOST_CHECK(borrowed.expired());
    }

    BOOST_AUTO_TEST_CASE(ServiceAgentRetainsProxyUntilUnregister)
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
                FABRIC_PARTITION_ID, FABRIC_REPLICA_ID id, ITokenValidationServicePtr const & handler, wstring & address) override
            {
                BOOST_CHECK_EQUAL(id, 0x100000007LL);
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
        auto native = make_shared<Agent>();
        ComTokenValidationServiceAgentFactory factory(ITokenValidationServiceAgentFactoryPtr(native.get(), native));
        ComPointer<IFabricTokenValidationServiceAgent> agent;
        BOOST_REQUIRE_EQUAL(factory.CreateFabricTokenValidationServiceAgent(
            IID_IFabricTokenValidationServiceAgent, agent.VoidInitializationAddress()), S_OK);
        auto service = make_com<Service>(destroyed);
        ComPointer<IFabricStringResult> address;
        BOOST_REQUIRE_EQUAL(agent->RegisterTokenValidationService(
            {}, 0x100000007LL, service.GetRawPointer(), address.InitializationAddress()), S_OK);
        service.Release();
        BOOST_REQUIRE(!destroyed);
        BOOST_REQUIRE(native->service.get() != nullptr);
        ComPointer<IFabricTokenServiceMetadataResult> metadata;
        BOOST_CHECK_EQUAL(native->service->GetTokenServiceMetadata(metadata.InitializationAddress()).ToHResult(), E_ABORT);
        BOOST_REQUIRE_EQUAL(agent->UnregisterTokenValidationService({}, 0x100000007LL), S_OK);
        BOOST_CHECK(destroyed);
        agent.Release();
        BOOST_CHECK_EQUAL(native->releases, 1);
        BOOST_CHECK(wstring(address->get_String()) == L"service-address");
    }

    BOOST_AUTO_TEST_CASE(InvalidNetworkCompletesWithoutDispatch)
    {
        auto client = make_com<ComFabricClient>(IClientFactoryPtr{});
        auto callback = make_com<ComCallbackWaiter>();
        ComPointer<IFabricAsyncOperationContext> context;
        FABRIC_NETWORK_DESCRIPTION description{};
        description.NetworkType = FABRIC_NETWORK_TYPE_LOCAL;
        BOOST_REQUIRE_EQUAL(client->BeginCreateNetwork(L"test", &description, 1000,
            callback.GetRawPointer(), context.InitializationAddress()), S_OK);
        BOOST_REQUIRE(context.GetRawPointer() != nullptr);
        BOOST_CHECK(context->IsCompleted());
        BOOST_CHECK(callback->WaitOne(1000));
        BOOST_CHECK_EQUAL(client->EndCreateNetwork(context.GetRawPointer()), E_INVALIDARG);
    }

    BOOST_AUTO_TEST_CASE(RefCountTest)
    {
        FabricNodeConfigSPtr config = make_shared<FabricNodeConfig>();
        IClientFactoryPtr factoryPtr;
        DWORD timeout = 2000;
        auto error = TestClientFactory::CreateLocalClientFactory(config, factoryPtr);
        VERIFY_IS_TRUE(error.IsSuccess());

        ComPointer<ComFabricClient> comClient;
        auto hr = ComFabricClient::CreateComFabricClient(factoryPtr, comClient);
        VERIFY_IS_TRUE(!FAILED(hr));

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

        VERIFY_IS_TRUE(callbackSuccessful);
    }

    BOOST_AUTO_TEST_SUITE_END()

    bool ComFabricClientTest::MethodCleanup()
    {
        ClientConfig::GetConfig().Test_Reset();

        return true;
    }

}
