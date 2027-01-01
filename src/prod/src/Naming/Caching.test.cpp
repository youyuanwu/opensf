// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "NamingTestTypes.h"

#include "Common/Config.h"
#include "Common/Random.h"

#include "FauxStore.h"
#include "FauxFM.h"
#include "RouterTestHelper.h"
#include "TestNodeWrapper.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Naming
{
    using namespace Common;
    using namespace Client;
    using namespace Transport;
    using namespace Federation;
    using namespace Reliability;
    using namespace TestHelper;
    using namespace Client;
    using namespace ServiceModel;

    class DummyGatewayManager : public IGatewayManager
    {
    public:
        bool RegisterGatewaySettingsUpdateHandler()
        {
            return true;
        }

        AsyncOperationSPtr BeginActivateGateway(
            std::wstring const&,
            TimeSpan const&,
            AsyncCallback const &callback,
            AsyncOperationSPtr const &parent)
        {
            return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
                ErrorCodeValue::Success,
                callback,
                parent);
        }

        ErrorCode EndActivateGateway(
            AsyncOperationSPtr const &)
        {
            return ErrorCodeValue::Success;
        }

        AsyncOperationSPtr BeginDeactivateGateway(
            TimeSpan const&,
            AsyncCallback const &callback,
            AsyncOperationSPtr const &parent)
        {
            return AsyncOperation::CreateAndStart<CompletedAsyncOperation>(
                ErrorCodeValue::Success,
                callback,
                parent);
        }

        ErrorCode EndDeactivateGateway(
            AsyncOperationSPtr const &)
        {
            return ErrorCodeValue::Success;
        }

        void AbortGateway()
        {
        }
    };

    struct GatewayRoot;
    typedef std::shared_ptr<GatewayRoot> RootSPtr;
    struct GatewayRoot : public ComponentRoot
    {
        static RootSPtr Create(
            NodeConfig const & nodeConfig,
            std::wstring const & entreeServiceAddress,
            std::wstring const & ipcServerAddress,
            NodeConfig const & fmNodeConfig)
        {
            RootSPtr result = std::make_shared<GatewayRoot>();
            result->namingServiceDescription_ = ServiceDescription(
                ServiceModel::SystemServiceApplicationNameHelper::InternalNamingServiceName,
                0,
                0,
                NamingConfig::GetConfig().PartitionCount,
                NamingConfig::GetConfig().TargetReplicaSetSize,
                NamingConfig::GetConfig().MinReplicaSetSize,
                true,
                true,
                NamingConfig::GetConfig().ReplicaRestartWaitDuration,
                TimeSpan::MaxValue,
                NamingConfig::GetConfig().StandByReplicaKeepDuration,
                *ServiceModel::ServiceTypeIdentifier::NamingStoreServiceTypeId,
                std::vector<Reliability::ServiceCorrelationDescription>(),
                L"",
                0,
                std::vector<Reliability::ServiceLoadMetricDescription>(),
                0,
                std::vector<std::byte>());

            Transport::SecuritySettings defaultSettings;
            result->fs_ = std::make_shared<FederationSubsystem>(nodeConfig, FabricCodeVersion(), nullptr, Common::Uri(), defaultSettings, *result);
            result->fsForFm_ = std::make_shared<FederationSubsystem>(fmNodeConfig, FabricCodeVersion(), nullptr, Common::Uri(), defaultSettings, *result);
            result->testNode_ = std::make_unique<TestHelper::TestNodeWrapper>(*(result->fs_), result->router_);
            result->adminClient_ = std::make_unique<ServiceAdminClient>(*(result->testNode_));
            result->resolver_ = std::make_unique<ServiceResolver>(*(result->testNode_), *result);

            NodeInstance nodeInstance(nodeConfig.Id, SequenceNumber::GetNext());

            result->nodeConfig_ = std::make_shared<FabricNodeConfig>();
            result->nodeConfig_->InstanceName = wformatString("{0}",  nodeInstance);

            result->entreeService_ = std::make_unique<EntreeServiceWrapper>(
                result->router_,
                *(result->resolver_),
                *(result->adminClient_),
                nodeInstance,
                result->nodeConfig_,
                entreeServiceAddress,
                ipcServerAddress,
                defaultSettings,
                *result);
            expect(result->entreeService_->Open().IsSuccess()) << fatal;

            return result;
        }

        AsyncOperationSPtr CreateMultiRoot(FabricClientImpl & client)
        {
            std::vector<ComponentRootSPtr> roots;
            roots.push_back(client.CreateComponentRoot());
            roots.push_back(this->CreateComponentRoot());

            return this->CreateAsyncOperationMultiRoot(std::move(roots));
        }

        void ServiceResolverProcessWouldBeBroadcastMessage(
            ConsistencyUnitId id, 
            std::wstring const & serviceName,
            FauxFM & fm)
        {
            std::int64_t oldVersion = 1;
            std::int64_t newVersion = fm.GetFMVersion();
            std::vector<ConsistencyUnitId> ids;
            ids.push_back(id);
            ServiceResolverProcessWouldBeBroadcastMessage(ids, serviceName, fm, oldVersion, newVersion);
        }

         void ServiceResolverProcessWouldBeBroadcastMessage(
            ConsistencyUnitId id, 
            std::wstring const & serviceName,
            FauxFM & fm,
            std::int64_t oldVersion,
            std::int64_t newVersion)
        {
            std::vector<ConsistencyUnitId> ids;
            ids.push_back(id);
            ServiceResolverProcessWouldBeBroadcastMessage(ids, serviceName, fm, oldVersion, newVersion);
        }
                
         void ServiceResolverProcessWouldBeBroadcastMessage(
            std::vector<ConsistencyUnitId> ids,
            std::wstring const & serviceName,
            FauxFM & fm,
            std::wstring const & primary = L"Location",
            std::vector<std::wstring> const & locations = std::vector<std::wstring>())
        {
            std::int64_t oldVersion = 1;
            std::int64_t newVersion = fm.GetFMVersion();
            ServiceResolverProcessWouldBeBroadcastMessage(ids, serviceName, fm, oldVersion, newVersion, primary, locations);
        }

        void ServiceResolverProcessWouldBeBroadcastMessage(
            std::vector<ConsistencyUnitId> ids,
            std::wstring const & serviceName,
            FauxFM & fm,
            std::int64_t oldVersion,
            std::int64_t newVersion,
            std::wstring const & primary = L"Location",
            std::vector<std::wstring> const & locations = std::vector<std::wstring>())
        {
            std::vector<ServiceTableEntry> entries;
            
            for (std::size_t i = 0; i < ids.size(); ++i)
            {
                std::wstring primaryLocation = primary;
                std::vector<std::wstring> replicaLocations = locations;

                ServiceTableEntry newOne(
                    ids[i],
                    serviceName,
                    ServiceReplicaSet(
                        true,
                        primary != L"",
                        std::move(primaryLocation),
                        std::move(replicaLocations),
                        fm.GetCuidFMVersion(ids[i])));
                entries.push_back(newOne);
            }

            ServiceTableUpdateMessageBody body(std::move(entries), GenerationNumber(), VersionRangeCollection(oldVersion, newVersion), newVersion, false);
            MessageUPtr message = RSMessage::GetServiceTableUpdate().CreateMessage<ServiceTableUpdateMessageBody>(body);
            resolver_->ProcessServiceTableUpdateBroadcast(*message, CreateComponentRoot());
        }

        bool WaitForNotificationRegisteredForBroadcastUpdates(
            NamingUri const & name,
            ConsistencyUnitId const & cuid, 
            TimeSpan const & timeout = TimeSpan::FromSeconds(30))
        {
            TimeoutHelper timeoutHelper(timeout);
            while (!timeoutHelper.IsExpired)
            {
                // Check whether broadcast event manager has registered updates for this name and cuids
                if (entreeService_->BroadcastEventManager.NotificationRequests.Test_Contains(name, cuid))
                {
                    return true;
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }

            return false;
        }        

        void Close()
        {
            expect(entreeService_->Close().IsSuccess()) << fatal;
            expect(router_.Close().IsSuccess()) << fatal;
        }

        class EntreeServiceWrapper : public FabricComponent, public RootedObject
        {
        public:
            EntreeServiceWrapper(
                /* [in] */ Federation::IRouter & innerRingCommunication,
                /* [in] */ Reliability::ServiceResolver & fmClient,
                /* [in] */ Reliability::ServiceAdminClient & adminClient,
                Federation::NodeInstance const & instance,
                FabricNodeConfigSPtr const & nodeConfig,
                std::wstring const & listenAddress,
                std::wstring const & ipcServerAddress,
                Transport::SecuritySettings const& securitySettings,
                Common::ComponentRoot const & root)
                : RootedObject(root)
            {
                proxyIpcClient_ = std::make_unique<ProxyToEntreeServiceIpcChannel>(root, instance.ToString(), ipcServerAddress);

                entreeServiceProxy_ = std::make_unique<EntreeServiceProxy>(
                    root,
                    listenAddress,
                    *proxyIpcClient_,
                    securitySettings);

                entreeService_ = std::make_unique<EntreeService>(
                    innerRingCommunication,
                    fmClient,
                    adminClient,
                    std::make_shared<DummyGatewayManager>(),
                    instance,
                    ipcServerAddress,
                    nodeConfig,
                    securitySettings,
                    root);
            }

            ErrorCode OnOpen()
            {
                // ipcClient and EntreeService should be open before the EntreeServiceProxy is opened.
                auto manualResetEvent = std::make_shared<ManualResetEvent>();
                manualResetEvent->Reset();
                auto operation = entreeService_->BeginOpen(
                    TimeSpan::FromSeconds(30),
                    [this, manualResetEvent](AsyncOperationSPtr const &)
                {
                    manualResetEvent->Set();
                },
                    Root.CreateAsyncOperationRoot());

                manualResetEvent->WaitOne();
                auto error = entreeService_->EndOpen(operation);
                expect(error.IsSuccess()) << fatal;

                manualResetEvent->Reset();
                operation = proxyIpcClient_->BeginOpen(
                    TimeSpan::FromSeconds(30), 
                    [this, manualResetEvent](AsyncOperationSPtr const &)
                    {
                        manualResetEvent->Set();
                    },
                    Root.CreateAsyncOperationRoot());

                manualResetEvent->WaitOne();
                error = proxyIpcClient_->EndOpen(operation);
                expect(error.IsSuccess()) << fatal;

                return entreeServiceProxy_->Open();
            }

            ErrorCode OnClose()
            {
                auto error = entreeServiceProxy_->Close();
                expect(error.IsSuccess()) << fatal;

                auto manualResetEvent = std::make_shared<ManualResetEvent>();
                manualResetEvent->Reset();
                auto operation = proxyIpcClient_->BeginClose(
                    TimeSpan::FromSeconds(30), 
                    [this, manualResetEvent](AsyncOperationSPtr const &)
                    {
                        manualResetEvent->Set();
                    },
                    Root.CreateAsyncOperationRoot());

                manualResetEvent->WaitOne();
                error = proxyIpcClient_->EndClose(operation);
                expect(error.IsSuccess()) << fatal;

                manualResetEvent->Reset();
                operation = entreeService_->BeginClose(
                    TimeSpan::FromSeconds(30),
                    [this, manualResetEvent](AsyncOperationSPtr const &)
                {
                    manualResetEvent->Set();
                },
                    Root.CreateAsyncOperationRoot());

                manualResetEvent->WaitOne();

                return entreeService_->EndClose(operation);
            }

            void OnAbort() {}

            __declspec(property(get=get_NamingServiceCuids)) std::vector<Reliability::ConsistencyUnitId> const & NamingServiceCuids;
            std::vector<Reliability::ConsistencyUnitId> const & get_NamingServiceCuids() const { return entreeService_->NamingServiceCuids; }

            __declspec(property(get=get_BroadcastEventManager)) Naming::BroadcastEventManager & BroadcastEventManager;
            Naming::BroadcastEventManager & get_BroadcastEventManager() { return entreeService_->Properties.BroadcastEventManager; }

        private:
            std::unique_ptr<EntreeService> entreeService_;
            std::unique_ptr<EntreeServiceProxy> entreeServiceProxy_;
            std::unique_ptr<ProxyToEntreeServiceIpcChannel> proxyIpcClient_;
        };

        FabricNodeConfigSPtr nodeConfig_;
        TestHelper::RouterTestHelper router_;
        FederationSubsystemSPtr fs_;
        FederationSubsystemSPtr fsForFm_;
        std::unique_ptr<TestHelper::TestNodeWrapper> testNode_;
        std::unique_ptr<ServiceAdminClient> adminClient_;
        std::unique_ptr<ServiceResolver> resolver_;
        std::unique_ptr<EntreeServiceWrapper> entreeService_;
        ServiceDescription namingServiceDescription_;
};

    class CachingTest
    {
    protected:
		CachingTest()
			: root_()
			, clientSPtr_()
			, clientSPtr2_()
		{
			expect(MethodSetup()) << fatal;
		}
        bool MethodSetup();
        ~CachingTest() { expect(MethodCleanup()) << fatal; }
        bool MethodCleanup();

           

        RootSPtr CreateRoot(std::wstring & gatewayAddress);

        ServiceDescription CreateServiceDescription(NamingUri const &, int partitionCount, int replicaCount, int minWrite, bool isStateful = true);

        void SynchronousCreateName(/* [in] */ FabricClientImpl & client, NamingUri const & name);

        void SynchronousCreateService(/* [in] */ FabricClientImpl & client, PartitionedServiceDescriptor const & psd, /* [in] */ FauxFM & fm, bool placeServiceInFM = true);

        void SynchronousDeleteService(/* [in] */ FabricClientImpl & client, NamingUri const & name, /* [in] */ FauxFM & fm);

        void GetNotificationsInBatches(
            /* [in] */ FabricClientImpl & client,
            std::vector<ServiceLocationNotificationRequestData> const & requests,
            ErrorCodeValue::Enum const expectedError,
            int minExpectedMessageCount,
            /* [out] */ std::vector<ResolvedServicePartitionSPtr> & results,
            /* [out] */ std::vector<AddressDetectionFailureSPtr> & failures);

        void StartGetNotifications(
            /* [in] */ FabricClientImpl & client,
            /* [in] */ AutoResetEvent & wait,
            std::vector<ServiceLocationNotificationRequestData> const & requests,
            ErrorCodeValue::Enum const expectedError,
            /* [out] */ std::vector<ResolvedServicePartitionSPtr> & results,
            /* [out] */ std::vector<AddressDetectionFailureSPtr> & failures);

        void FinishWait(/* [in] */ AutoResetEvent & wait, TimeSpan const timeout, bool success = true);

        AsyncOperationSPtr BeginResolveServicePartition(
            /* [in] */ FabricClientImpl & client,
            NamingUri const & name, 
            PartitionKey const & partitionKey, 
            TimeSpan timeout,
            AsyncCallback const & callback, 
            AsyncOperationSPtr const & root_ = AsyncOperationSPtr(),
            ResolvedServicePartitionSPtr const & previous = nullptr);

        void EndResolveServicePartition(
            AsyncOperationSPtr const & resolveOperation,
            /* [in] */ FabricClientImpl & client,
            /* [out] */ ResolvedServicePartitionSPtr & partition,
            ErrorCodeValue::Enum expected = ErrorCodeValue::Success);

        ResolvedServicePartitionSPtr SyncResolveService(
            /* [in] */ FabricClientImpl & client,
            NamingUri const & name, 
            PartitionKey const & partitionKey, 
            ResolvedServicePartitionSPtr const & previous,
            ErrorCodeValue::Enum expectedError = ErrorCodeValue::Success);

        static void CheckResolvedServicePartition(
            ResolvedServicePartitionSPtr const & location,
            /* [in] */ FauxFM & fm,
            /* [in] */ FauxStore & store,
            ConsistencyUnitId const & cuid);

        static void CheckResolvedServicePartition(
            ResolvedServicePartitionSPtr const & location,
            /* [in] */ FauxFM & fm,
            std::int64_t storeVersion,
            ConsistencyUnitId const & cuid);

        void CheckResolvedServicePartition(
            std::vector<ResolvedServicePartitionSPtr> const & partitions,
            std::size_t expectedCount,
            /* [in] */ FauxFM & fm,
            /* [in] */ FauxStore & store,
            /* [out] */ std::vector<NamingUri> & serviceName,
            /* [out] */ std::map<ConsistencyUnitId, ServiceLocationVersion> & serviceLocations);

        void CompareResolvedServicePartitions(
            ResolvedServicePartitionSPtr const & left,
            ResolvedServicePartitionSPtr const & right,
            LONG expectedResult,
            bool expectedEqual = true);

        void InnerNotificationBasicTest(
            NamingUri const & name,
            PartitionedServiceDescriptor const & psd,
            NamingUri const & name2,
            PartitionKey const & partitionKey2,
            PartitionedServiceDescriptor const & psd2);

        void InnerNotificationMultipleParams(
            int serviceCount,
            int partitionCount,
            int replicaCount,
            int keyRequestsPerPartition,
            int replicaNameSize,
            int maxNotificationReplyEntryCount = 0);

        void InnerCacheTest(
            NamingUri const & name,
            PartitionKey const & partitionKey,
            PartitionedServiceDescriptor const & psd);

        void InnerRefreshTest(
            NamingUri const & name,
            PartitionKey const & partitionKey,
            PartitionedServiceDescriptor const & psd);
    
        void InnerResolveAllTest(
            NamingUri const & name,
            PartitionKey const & partitionKey,
            PartitionedServiceDescriptor const & psd,
            bool isStateful);

        void InnerDeleteServiceClearing(
            NamingUri const & name,
            PartitionKey const & partitionKey,
            PartitionedServiceDescriptor const & psd,
            PartitionedServiceDescriptor const & psd2);

        void InnerReplacingEmptySTEs(
            NamingUri const & name,
            PartitionKey const & partitionKey,
            PartitionedServiceDescriptor const & psd);

        void InnerServiceOfflineTest(
            NamingUri const & name,
            PartitionKey const & partitionKey,
            PartitionedServiceDescriptor const & psd);
        
        static void CheckLocation(ResolvedServicePartitionSPtr const & location, bool isStateful);
        static ServiceLocationNotificationRequestData CreateRequestData(
            NamingUri const & name, 
            std::map<Reliability::ConsistencyUnitId, ServiceLocationVersion> const & previousResolves,
            PartitionKey const & pk = PartitionKey::Test_GetWholeServicePartitionKey());
        static ServiceLocationNotificationRequestData CreateRequestData(
            NamingUri const & name, 
            AddressDetectionFailureSPtr const & failure,
            PartitionKey const & pk = PartitionKey::Test_GetWholeServicePartitionKey());
        static ServiceLocationNotificationRequestData CreateRequestData(
            NamingUri const & name, 
            PartitionKey const & pk = PartitionKey::Test_GetWholeServicePartitionKey());

        RootSPtr root_;
        std::shared_ptr<FabricClientImpl> clientSPtr_;
        std::shared_ptr<FabricClientImpl> clientSPtr2_;
    };




    namespace CachingTestSuite
    {
    struct Cases : CachingTest
    {
        void Notification_Basic_Int64Key();
        void Notification_Basic_SingletonKey();
        void Notification_Basic_NamedKey();
        void Notification_MultiParams();
        void Notification_MultiParams_ReachMsgSize();
        void Notification_MultiParams_ReachMsgCount();
        void Notification_NoUpdates();
        void Notification_CreateDeleteService();
        void Notification_AdvDeleteService();
        void Notification_MultiService();
        void Notification_Wrong_PartitionKey();
        void Notification_UnplacedService();
        void GetCachedVersion_Int64Key();
        void GetCachedVersion_SingletonKey();
        void GetCachedVersion_NamedKey();
        void Refresh_PartitionVersion_Int64Key();
        void Refresh_PartitionVersion_SingletonKey();
        void Refresh_PartitionVersion_NamedKey();
        void Refresh_StoreVersion();
        void Refresh_UnplacedService();
        void DeleteServiceClearing_Int64Key();
        void DeleteServiceClearing_SingletonKey();
        void DeleteServiceClearing_NamedKey();
        void BypassStoreRequest();
        void ReplacingEmptySTEs_Int64Key();
        void ReplacingEmptySTEs_SingletonKey();
        void ReplacingEmptySTEs_NamedKey();
        void CacheSizeLimit();
        void ClientCacheUpdate();
        void ServiceOffline_Int64Key();
        void ServiceOffline_SingletonKey();
        void ServiceOffline_NamedKey();
        void ResolveAllStateful_Int64Key();
        void ResolveAllStateful_SingletonKey();
        void ResolveAllStateful_NamedKey();
        void ResolveAllStateless_Int64Key();
        void ResolveAllStateless_SingletonKey();
        void ResolveAllStateless_NamedKey();
        void ParallelResolveWithDifferentPrevious();
        void ResolvePartition();
    };

    void Cases::Notification_Basic_Int64Key()
    {
        NamingUri name(L"Notification_Basic_Int64Key_1");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 2, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;

        NamingUri name2(L"Notification_Basic_Int64Key_2");
        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name2, 4, 1, 1),
            0,
            100,
            psd2).IsSuccess()) << fatal;
        PartitionKey pk2(66);
        InnerNotificationBasicTest(name, psd, name2, pk2, psd2);
    }

    void Cases::Notification_Basic_SingletonKey()
    {
        NamingUri name(L"Notification_Basic_SingletonKey_1");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            psd).IsSuccess()) << fatal;

        NamingUri name2(L"Notification_Basic_SingletonKey_2");
        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name2, 1, 1, 1),
            psd2).IsSuccess()) << fatal;
        PartitionKey pk2;
        InnerNotificationBasicTest(name, psd, name2, pk2, psd2);
    }

    void Cases::Notification_Basic_NamedKey()
    {
        NamingUri name(L"Notification_Basic_NamedKey_1");        
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"A");
        partitionNames.push_back(L"B");
        partitionNames.push_back(L"C");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 3, 1, 1),
            partitionNames,
            psd).IsSuccess()) << fatal;

        NamingUri name2(L"Notification_Basic_NamedKey_2");               
        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name2, 3, 1, 1),
            partitionNames,
            psd2).IsSuccess()) << fatal;
        PartitionKey pk2(L"B");

        InnerNotificationBasicTest(name, psd, name2, pk2, psd2);
    }

       
    void Cases::Notification_MultiParams()
    {
        // Set message size to a smaller number and start many requests
        // to test that all notifications are received
        InnerNotificationMultipleParams(
            5 /*serviceCount*/, 
            4 /*partitionCount*/, 
            3 /*replicaCount*/, 
            2 /*keyRequestsPerPartition*/, 
            128 /*replicaNameSizeInChars*/);
    }

    void Cases::Notification_MultiParams_ReachMsgSize()
    {
        // Set message content buffer ration to a smaller number and start many requests
        // to test that all notifications are received
        InnerNotificationMultipleParams(
            5 /*serviceCount*/, 
            6 /*partitionCount*/, 
            5 /*replicaCount*/, 
            1 /*keyRequestsPerPartition*/, 
            64 /*replicaNameSizeInChars*/);
    }

    void Cases::Notification_MultiParams_ReachMsgCount()
    {
        // Pass small maxNotificationReplyEntryCount to force the gateway
        // to stop adding notification in one batch
        // All notifications should be eventually received
        InnerNotificationMultipleParams(
            10 /*serviceCount*/, 
            8 /*partitionCount*/, 
            5 /*replicaCount*/, 
            1 /*keyRequestsPerPartition*/, 
            128 /*replicaNameSizeInChars*/,
            5 /*maxNotificationReplyEntryCount*/);
    }

    void Cases::Notification_NoUpdates()
    {
        // Make the poll interval very small
        ClientConfig::GetConfig().ConnectionInitializationTimeout = TimeSpan::FromSeconds(1);
        ClientConfig::GetConfig().ServiceChangePollInterval = TimeSpan::FromSeconds(5);

        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);          
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // Register for notifications for a name that doesn't exist
        // Failure will be raised first, then no more notifications will fire
        std::vector<ResolvedServicePartitionSPtr> results;
        std::vector<AddressDetectionFailureSPtr> failures;
        std::vector<ServiceLocationNotificationRequestData> requests;
        NamingUri name(L"Notification_NoUpdates");
        requests.push_back(CreateRequestData(name));
        
        // Start waiting for notifications;
        // since the service doesn't exist, receive failure UserServiceNotFound
        AutoResetEvent wait;
        StartGetNotifications(client, wait, requests, ErrorCodeValue::Success, results, failures);
        FinishWait(wait, TimeSpan::FromSeconds(10));
        expect(0U == results.size()) << fatal;
        expect(1U == failures.size()) << fatal;
		expect(failures[0]->Error == ErrorCodeValue::UserServiceNotFound) << Common::formatString("Failure received {0}, expected {1}", failures[0]->Error, ErrorCodeValue::UserServiceNotFound) << fatal;

        // New request with previous included will not return any data
        std::vector<ServiceLocationNotificationRequestData> requests1;
        requests1.push_back(CreateRequestData(name, failures[0]));
        StartGetNotifications(client, wait, requests1, ErrorCodeValue::Success, results, failures);
        FinishWait(wait, TimeSpan::FromSeconds(10));

        expect(0U == results.size()) << fatal;
        expect(0U == failures.size()) << fatal;

        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
    }

    void Cases::Notification_CreateDeleteService()
    {
        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);          
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   
        AutoResetEvent wait;

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        std::vector<ResolvedServicePartitionSPtr> results;
        std::vector<AddressDetectionFailureSPtr> failures;
        std::vector<ServiceLocationNotificationRequestData> requests;
        NamingUri name(L"Notification_CreateDeleteService");
        SynchronousCreateName(client, name);
                
        // create, resolve, then delete service
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(66);
        ConsistencyUnitId cuid;
        psd.TryGetCuid(pk, /*out*/cuid);
        requests.push_back(CreateRequestData(name, pk));

        // Start waiting for notifications;
        // since the service doesn't exist, receive failure UserServiceNotFound
        StartGetNotifications(client, wait, requests, ErrorCodeValue::Success, results, failures);
        FinishWait(wait, TimeSpan::FromSeconds(30));
        expect(0U == results.size()) << fatal;
        expect(1U == failures.size()) << fatal;
		expect(failures[0]->Error == ErrorCodeValue::UserServiceNotFound) << Common::formatString("Failure received {0}, expected {1}", failures[0]->Error, ErrorCodeValue::UserServiceNotFound) << fatal;

        // Create service and receive notification with 1 address 
        // for the request with the previous error included.
        // First poll will hit UserServiceNotFound; since the error is not newer than previous one,
        // wait for a broadcast and return the addresses after service is created.
        std::vector<ServiceLocationNotificationRequestData> requests1;
        requests1.push_back(CreateRequestData(name, failures[0], pk));
        StartGetNotifications(client, wait, requests1, ErrorCodeValue::Success, results, failures);

        SynchronousCreateService(client, psd, fm);
        fm.IncrementCuidFMVersion(cuid);

        expect(root_->WaitForNotificationRegisteredForBroadcastUpdates(name, cuid)) << fatal;
        root_->ServiceResolverProcessWouldBeBroadcastMessage(cuid, name.ToString(), fm);

        FinishWait(wait, TimeSpan::FromSeconds(30));
        expect(1U == results.size()) << fatal;
        expect(0U == failures.size()) << fatal;
        CheckResolvedServicePartition(results[0], fm, store, cuid);
                
        // Wait again for notification;
        // Change will be received after fm broadcast increase is received
        std::map<ConsistencyUnitId, ServiceLocationVersion> previous;
        previous[cuid] = ServiceLocationVersion(results[0]->FMVersion, results[0]->Generation, results[0]->StoreVersion);
        std::vector<ServiceLocationNotificationRequestData> requests2;
        requests2.push_back(CreateRequestData(name, previous, pk));
        StartGetNotifications(client, wait, requests2, ErrorCodeValue::Success, results, failures);
        // increment fm version and broadcast change    
        fm.IncrementCuidFMVersion(cuid);
        expect(root_->WaitForNotificationRegisteredForBroadcastUpdates(name, cuid)) << fatal;
        root_->ServiceResolverProcessWouldBeBroadcastMessage(cuid, name.ToString(), fm);

        FinishWait(wait, TimeSpan::FromSeconds(30));
        expect(1U == results.size()) << fatal;
        CheckResolvedServicePartition(results[0], fm, store, cuid);
        
        // setup another client to do the delete
        listenAddresses.push_back(gatewayAddress);
        clientSPtr2_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client2 = *clientSPtr2_;
        SynchronousDeleteService(client2, name, fm);        

        std::vector<ServiceLocationNotificationRequestData> requests3;
        previous[cuid] = ServiceLocationVersion(results[0]->FMVersion, results[0]->Generation, results[0]->StoreVersion);
        requests3.push_back(CreateRequestData(name, previous, pk));
        StartGetNotifications(client, wait, requests3, ErrorCodeValue::Success, results, failures);
        FinishWait(wait, TimeSpan::FromSeconds(30));
        expect(0U == results.size()) << fatal;
        expect(1U == failures.size()) << fatal;
        expect(failures[0]->Error == ErrorCodeValue::UserServiceNotFound) << "Expected failure received" << fatal;

        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
        expect(client2.Close().IsSuccess()) << fatal;
    }

    void Cases::Notification_AdvDeleteService()
    {
        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);    
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   
        AutoResetEvent wait;

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        std::vector<ResolvedServicePartitionSPtr> results;
        std::vector<AddressDetectionFailureSPtr> failures;
        std::vector<ServiceLocationNotificationRequestData> requests;
        NamingUri name(L"Notification_AdvDeleteService");
        SynchronousCreateName(client, name);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd, fm);
        ConsistencyUnitId cuid;
        PartitionKey pk(66);
        psd.TryGetCuid(pk, /*out*/cuid);

        fm.IncrementCuidFMVersion(cuid);
        root_->ServiceResolverProcessWouldBeBroadcastMessage(cuid, name.ToString(), fm);

        // get notifications - should use cached version
        requests.push_back(CreateRequestData(name, pk));
        StartGetNotifications(client, wait, requests, ErrorCodeValue::Success, results, failures);
        FinishWait(wait, TimeSpan::FromSeconds(30));
        CheckResolvedServicePartition(results[0], fm, store, cuid);
                
        // get notifications - should see empty caches on gateway and get an empty result
        std::vector<ServiceLocationNotificationRequestData> requests2;
        std::map<ConsistencyUnitId, ServiceLocationVersion> previous;
        previous[cuid] = ServiceLocationVersion(results[0]->FMVersion, results[0]->Generation, results[0]->StoreVersion);
        requests2.push_back(CreateRequestData(name, previous));
        
        StartGetNotifications(client, wait, requests2, ErrorCodeValue::Success, results, failures);
        expect(root_->WaitForNotificationRegisteredForBroadcastUpdates(name, cuid)) << fatal;
        
        // setup another client to do the delete
        listenAddresses.push_back(gatewayAddress);
        clientSPtr2_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client2 = *clientSPtr2_;
        SynchronousDeleteService(client2, name, fm);        

        // broadcast delete
        fm.IncrementCuidFMVersion(cuid);
        root_->ServiceResolverProcessWouldBeBroadcastMessage(cuid, name.ToString(), fm);
        
        FinishWait(wait, TimeSpan::FromSeconds(30));
        
        expect(0U == results.size()) << fatal;
        expect(1U == failures.size()) << fatal;
        expect(failures[0]->Error == ErrorCodeValue::UserServiceNotFound) << "Expected failure received" << fatal;

        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
        expect(client2.Close().IsSuccess()) << fatal;
    }

    void Cases::Notification_MultiService()
    {
        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);      
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   
        AutoResetEvent wait;

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // create first service
        NamingUri name1(L"MultiService1");        
        SynchronousCreateName(client, name1);
        PartitionedServiceDescriptor psd1;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name1, 3, 1, 1),
            0,
            100,
            psd1).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd1, fm);        

        std::vector<ServiceLocationNotificationRequestData> requests;
        requests.push_back(CreateRequestData(name1));

        // get notifications - should use cached version
        std::vector<ResolvedServicePartitionSPtr> results;
        std::vector<AddressDetectionFailureSPtr> failures;
        StartGetNotifications(client, wait, requests, ErrorCodeValue::Success, results, failures);
        
        // broadcast created service
        fm.IncrementFMVersion();
        expect(root_->WaitForNotificationRegisteredForBroadcastUpdates(name1, psd1.Cuids[0])) << fatal;
        root_->ServiceResolverProcessWouldBeBroadcastMessage(psd1.Cuids, name1.ToString(), fm);

        FinishWait(wait, TimeSpan::FromSeconds(30));
        
        std::map<ConsistencyUnitId, ServiceLocationVersion> service1Previous;
        std::vector<NamingUri> serviceNames;
        CheckResolvedServicePartition(results, 3U, fm, store, serviceNames, service1Previous);

        for (auto name : serviceNames)
        {
            expect(name == name1) << fatal;
        }

        // create second service
        NamingUri name2(L"MultiService2");        
        SynchronousCreateName(client, name2);
        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name2, 3, 1, 1),
            0,
            100,
            psd2).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd2, fm);        

        // broadcast created service
        fm.IncrementFMVersion();
        root_->ServiceResolverProcessWouldBeBroadcastMessage(psd2.Cuids, name2.ToString(), fm);

        // get notifications
        requests.clear();
        requests.push_back(CreateRequestData(name1, service1Previous));
        requests.push_back(CreateRequestData(name2));
        StartGetNotifications(client, wait, requests, ErrorCodeValue::Success, results, failures);
        
        FinishWait(wait, TimeSpan::FromSeconds(30));
        
        // results should have only the second service
        std::map<ConsistencyUnitId, ServiceLocationVersion> service2Previous;
        std::vector<NamingUri> serviceNames2;
        CheckResolvedServicePartition(results, 3U, fm, store, serviceNames2, service2Previous);

        for (auto name : serviceNames2)
        {
            expect(name == name2) << fatal;
        }

        // create third service
        NamingUri name3(L"MultiService3");        
        SynchronousCreateName(client, name3);
        PartitionedServiceDescriptor psd3;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name3, 3, 1, 1),
            0,
            100,
            psd3).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd3, fm);        

        // broadcast created service and update service1
        for (auto it = psd3.Cuids.begin(); it != psd3.Cuids.end(); ++it)
        {
            fm.IncrementCuidFMVersion(*it);
        }
        for (auto it = psd1.Cuids.begin(); it != psd1.Cuids.end(); ++it)
        {
            fm.IncrementCuidFMVersion(*it);
        }

        root_->ServiceResolverProcessWouldBeBroadcastMessage(psd3.Cuids, name3.ToString(), fm);
        root_->ServiceResolverProcessWouldBeBroadcastMessage(psd1.Cuids, name1.ToString(), fm);

        // get notifications
        requests.clear();
        requests.push_back(CreateRequestData(name1, service1Previous));
        requests.push_back(CreateRequestData(name2, service2Previous));
        requests.push_back(CreateRequestData(name3));

        StartGetNotifications(client, wait, requests, ErrorCodeValue::Success, results, failures);
        FinishWait(wait, TimeSpan::FromSeconds(30));

        // results should have the first and third service
        std::map<ConsistencyUnitId, ServiceLocationVersion> service3Previous;
        std::vector<NamingUri> serviceNames3;
        CheckResolvedServicePartition(results, 6U, fm, store, serviceNames3, service3Previous);

        for (auto name : serviceNames3)
        {
            if ((name != name1) && (name != name3))
            {
                expect(false) << "Names don't match" << fatal;
            }
        }

        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
    }
    
    void Cases::Notification_Wrong_PartitionKey()
    {
         // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);        
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   
        AutoResetEvent wait;

        // Change the config poll interval, as the notification operation waits for this time before giving up
        ClientConfig::GetConfig().ServiceChangePollInterval = TimeSpan::FromSeconds(5);

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // create service with Int64 partition key
        NamingUri name(L"Notification_Wrong_PartitionKey");        
        SynchronousCreateName(client, name);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd, fm);

        PartitionKey pk(66);
        // Resolve service to bring the int64 partition key in the entree service cache
        auto location = SyncResolveService(client, name, pk, nullptr);

        std::vector<ResolvedServicePartitionSPtr> results;
        std::vector<AddressDetectionFailureSPtr> failures;
        std::vector<ServiceLocationNotificationRequestData> requests;
        requests.push_back(CreateRequestData(name, PartitionKey(L"WrongPartitionKey")));

        StartGetNotifications(client, wait, requests, ErrorCodeValue::Success, results, failures);
        FinishWait(wait, TimeSpan::FromSeconds(30));
        expect(1U == failures.size()) << fatal;
		expect(failures[0]->Error == ErrorCodeValue::InvalidServicePartition) << Common::formatString("Failure received {0}, expected {1}", failures[0]->Error, ErrorCodeValue::InvalidServicePartition) << fatal;

        bool entryExists = client.Test_TryGetCachedServiceResolution(name, pk, location);
        expect(entryExists) << "The entry shouldn't have been removed from cache" << fatal;
        
        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
    }

    void Cases::Notification_UnplacedService()
    {
        ClientConfig::GetConfig().ServiceChangePollInterval = TimeSpan::FromSeconds(7);

        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);  
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   
        AutoResetEvent wait;

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // create service
        NamingUri name(L"Notification_UnplacedService");        
        SynchronousCreateName(client, name);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd, fm, false);
        PartitionKey partitionKey(0);

        std::vector<ResolvedServicePartitionSPtr> results;
        std::vector<AddressDetectionFailureSPtr> failures;
        std::vector<ServiceLocationNotificationRequestData> requests;
        requests.push_back(CreateRequestData(name, partitionKey));

        StartGetNotifications(client, wait, requests, ErrorCodeValue::Success, results, failures);

        // Wait for the notification to register for broadcast messages
        expect(root_->WaitForNotificationRegisteredForBroadcastUpdates(name, psd.Cuids[0])) << fatal;

        fm.ChangeCuidLocation(psd.Cuids[0], L"");
        root_->ServiceResolverProcessWouldBeBroadcastMessage(psd.Cuids, name.ToString(), fm, L"");

        FinishWait(wait, TimeSpan::FromSeconds(30));
        
        expect(1U == failures.size()) << fatal;
		expect(failures[0]->Error == ErrorCodeValue::ServiceOffline) << Common::formatString("Failure received {0}, expected {1}", failures[0]->Error, ErrorCodeValue::ServiceOffline) << fatal;

        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
    }
    
    void Cases::GetCachedVersion_Int64Key()
    {
        NamingUri name(L"GetCached_Int64Key");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(0);
        InnerCacheTest(name, pk, psd);
    }

    void Cases::GetCachedVersion_SingletonKey()
    {
        NamingUri name(L"GetCached_SingletonKey");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            psd).IsSuccess()) << fatal;
        PartitionKey pk;
        InnerCacheTest(name, pk, psd);
    }

    void Cases::GetCachedVersion_NamedKey()
    {
        NamingUri name(L"GetCached_NamedKey");        
        
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"A");
        partitionNames.push_back(L"B");
        partitionNames.push_back(L"C");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 3, 1, 1),
            partitionNames,
            psd).IsSuccess()) << fatal;
        // Pass the last partition added, so the FMVersion check passes
        PartitionKey pk(L"A");
        InnerCacheTest(name, pk, psd);
    }

   
    void Cases::Refresh_PartitionVersion_Int64Key()
    {
        NamingUri name(L"Refresh_PartitionVersion_Int64Key");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(0);
        InnerRefreshTest(name, pk, psd);
    }

    void Cases::Refresh_PartitionVersion_SingletonKey()
    {
        NamingUri name(L"Refresh_SingletonKey");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            psd).IsSuccess()) << fatal;
        PartitionKey pk;
        InnerRefreshTest(name, pk, psd);
    }

    void Cases::Refresh_PartitionVersion_NamedKey()
    {
        NamingUri name(L"Refresh_PartitionVersion_NamedKey");        
        
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"A");
        partitionNames.push_back(L"B");
        partitionNames.push_back(L"C");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 3, 1, 1),
            partitionNames,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(L"A");
        InnerRefreshTest(name, pk, psd);
    }

  
 
    void Cases::Refresh_StoreVersion()
    {
        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);  
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // create service
        NamingUri name(L"TriggerRefresh");        
        SynchronousCreateName(client, name);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd, fm);
        PartitionKey partitionKey(0);

        // resolve once to populate cache
        ResolvedServicePartitionSPtr location = SyncResolveService(client, name, partitionKey, nullptr);
        ConsistencyUnitId partitionCuid = location->Locations.ConsistencyUnitId;
        
        std::int64_t firstFmVersion = location->FMVersion;
        std::int64_t firstStoreVersion = location->StoreVersion;
        Trace.WriteInfo(Constants::TestSource, "Location[1]: storeVer={0}, fmVersion={1}", firstStoreVersion, firstFmVersion);
        CheckResolvedServicePartition(location, fm, store, partitionCuid);
        
        // update Store
        store.IncrementStoreVersion();

        // refresh and verify update (PSD will be cached at gateway)
        location = SyncResolveService(client, name, partitionKey, location);
        std::int64_t secondStoreVersion = location->StoreVersion;
        Trace.WriteInfo(Constants::TestSource, "Location[2]: storeVer={0}, fmVersion={1}", secondStoreVersion, location->FMVersion);
        CheckResolvedServicePartition(location, fm, firstStoreVersion, partitionCuid);

        // update Store and resolve using a second client.
        //
        // The second client has an empty PSD cache, so it will fetch
        // the PSD. The gateway will not refresh its PSD cache
        // unless the service is deleted (or re-created).
        //
        store.IncrementStoreVersion();

        listenAddresses.push_back(gatewayAddress);
        clientSPtr2_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client2 = *clientSPtr2_;

        // get FM version
        ResolvedServicePartitionSPtr location2 = SyncResolveService(client2, name, partitionKey, nullptr);

        std::int64_t thirdStoreVersion = location2->StoreVersion;
        Trace.WriteInfo(Constants::TestSource, "Location[3]: storeVer={0}, fmVersion={1}", thirdStoreVersion, location2->FMVersion);
        CheckResolvedServicePartition(location, fm, secondStoreVersion, partitionCuid);

        // update Store again (first clientVersion < storeVersion)
        store.IncrementStoreVersion();

        // calling refresh on first client will bring the store version:
        // since Client1 cache version < gateway cache:
        // cached PSD store version is higher than received one, but service resolver is up to date, so refresh triggers going to the store
        location = SyncResolveService(client, name, partitionKey, location);
        
        std::int64_t fourthStoreVersion = location->StoreVersion;
        Trace.WriteInfo(Constants::TestSource, "Location[4]: storeVer={0}, fmVersion={1}", fourthStoreVersion, location->FMVersion);
        CheckResolvedServicePartition(location, fm, thirdStoreVersion, partitionCuid);

        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
    }

    void Cases::Refresh_UnplacedService()
    {
        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);  
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // create service
        NamingUri name(L"UnplacedService");        
        SynchronousCreateName(client, name);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd, fm, false);
        PartitionKey partitionKey(0);

        // view empty cache
        ResolvedServicePartitionSPtr location;
        bool entryExists = client.Test_TryGetCachedServiceResolution(name, partitionKey, location);
        expect(!(entryExists)) << "Initial GetCachedServiceResolution" << fatal;

        // resolve
        location = SyncResolveService(client, name, partitionKey, nullptr, ErrorCodeValue::ServiceOffline);
    }

    void Cases::DeleteServiceClearing_Int64Key()
    {
        NamingUri name(L"DeleteServiceClearing_Int64Key");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
                
        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd2).IsSuccess()) << fatal;

        PartitionKey pk(0);
        InnerDeleteServiceClearing(name, pk, psd, psd2);
    }

    void Cases::DeleteServiceClearing_SingletonKey()
    {
        NamingUri name(L"DeleteServiceClearing_SingletonKey");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            psd).IsSuccess()) << fatal;

        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            psd2).IsSuccess()) << fatal;

        PartitionKey pk;
        InnerDeleteServiceClearing(name, pk, psd, psd2);
    }
     
    void Cases::DeleteServiceClearing_NamedKey()
    {
        NamingUri name(L"DeleteServiceClearing_NamedKey");        
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"A");
        partitionNames.push_back(L"B");
        partitionNames.push_back(L"C");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 3, 1, 1),
            partitionNames,
            psd).IsSuccess()) << fatal;
        
        PartitionedServiceDescriptor psd2;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 3, 1, 1),
            partitionNames,
            psd2).IsSuccess()) << fatal;

        PartitionKey pk(L"B");
        InnerDeleteServiceClearing(name, pk, psd, psd2);
    }

  
    void Cases::BypassStoreRequest()
    {
        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);  
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // create service
        NamingUri name(L"BypassStore");        
        SynchronousCreateName(client, name);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd, fm); 
        PartitionKey partitionKey(0);

        // resolve once to populate caches
        ResolvedServicePartitionSPtr location = SyncResolveService(client, name, partitionKey, nullptr);
        ConsistencyUnitId partitionCuid = location->Locations.ConsistencyUnitId;
        CheckResolvedServicePartition(location, fm, store, partitionCuid);
        std::int64_t firstFmVersion = location->FMVersion;
        std::int64_t firstStoreVersion = location->StoreVersion;
        
        // update FM and broadcast
        fm.IncrementCuidFMVersion(partitionCuid);
        root_->ServiceResolverProcessWouldBeBroadcastMessage(partitionCuid, name.ToString(), fm);

        // update store
        store.IncrementStoreVersion();

        // resolve with trigger and ensure new refreshed store version
        location = SyncResolveService(client, name, partitionKey, location);
        CheckResolvedServicePartition(location, fm, firstStoreVersion, partitionCuid);
        std::int64_t secondFmVersion = location->FMVersion;
        expect(firstFmVersion != secondFmVersion) << fatal;
        std::int64_t resolvedStoreVersion = location->StoreVersion;
        expect(firstStoreVersion == resolvedStoreVersion) << fatal;
        
        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
    }

    void Cases::ReplacingEmptySTEs_Int64Key()
    {
        NamingUri name(L"ReplacingEmptySTEs_Int64Key");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(0);
        InnerReplacingEmptySTEs(name, pk, psd);
    }

    void Cases::ReplacingEmptySTEs_SingletonKey()
    {
        NamingUri name(L"ReplacingEmptySTEs_SingletonKey");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            psd).IsSuccess()) << fatal;
        PartitionKey pk;
        InnerReplacingEmptySTEs(name, pk, psd);
    }
    
    void Cases::ReplacingEmptySTEs_NamedKey()
    {
        NamingUri name(L"ReplacingEmptySTEs_NamedKey");        

        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"A");
        partitionNames.push_back(L"B");
        partitionNames.push_back(L"C");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 3, 1, 1),
            partitionNames,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(L"A");
        InnerReplacingEmptySTEs(name, pk, psd);
    }

   

    void Cases::CacheSizeLimit()
    {
        // set cache size to 4
        int cacheLimit = 4;
        int serviceCount = cacheLimit + 1;
        ClientConfig::GetConfig().PartitionLocationCacheLimit = cacheLimit;

        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);  
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // create services
        std::vector<NamingUri> names;
        for (auto ix=0; ix<serviceCount; ++ix)
        {
            NamingUri name(wformatString("SizeLimit_{0}", ix));
            SynchronousCreateName(client, name);
            PartitionedServiceDescriptor psd;
            expect(PartitionedServiceDescriptor::Create(
                CreateServiceDescription(name, 10, 1, 1),
                0,
                100,
                psd).IsSuccess()) << fatal;
            SynchronousCreateService(client, psd, fm);

            names.push_back(name);
        }

        expect(serviceCount > 0) << fatal;
        expect(names.size() == serviceCount) << fatal;

        // resolve a partition location
        ResolvedServicePartitionSPtr location = SyncResolveService(client, names.front(), PartitionKey(0), nullptr);
        std::vector<ConsistencyUnitId> cuids;
        ConsistencyUnitId partitionCuid = location->Locations.ConsistencyUnitId;
        cuids.push_back(partitionCuid);

        Trace.WriteInfo(Constants::TestSource, "Check 1: rsp={0}", location);
        CheckResolvedServicePartition(location, fm, store, partitionCuid);
        
        // resolve 4 additional services to fill the client cache
        for (int ix = 1; ix < serviceCount; ++ix)
        {
            location = SyncResolveService(client, names[ix], PartitionKey(20 * ix), nullptr);
            auto cuid = location->Locations.ConsistencyUnitId;

            Trace.WriteInfo(Constants::TestSource, "Check 2: rsp={0}", location);
            CheckResolvedServicePartition(location, fm, store, cuid);
            cuids.push_back(cuid);
        }

        // update FM version and broadcast
        fm.IncrementCuidFMVersion(partitionCuid);
        root_->ServiceResolverProcessWouldBeBroadcastMessage(partitionCuid, names.front().ToString(), fm);

        // re-resolve first entry from earlier with NO_REFRESH - should return gateway's updated copy instead of client's
        location = SyncResolveService(client, names.front(), PartitionKey(0), nullptr);

        Trace.WriteInfo(Constants::TestSource, "Check 3: rsp={0}", location);
        CheckResolvedServicePartition(location, fm, store, cuids[0]);

        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
    }    

    void Cases::ClientCacheUpdate()
    {
        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);  
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // create service
        NamingUri name(L"ClientCacheUpdate");        
        SynchronousCreateName(client, name);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 10, 1, 1),
            0,
            1000,
            psd).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd, fm);

        // resolve a partition location
        ResolvedServicePartitionSPtr location = SyncResolveService(client, name, PartitionKey(0), nullptr);
        ConsistencyUnitId partitionCuid = location->Locations.ConsistencyUnitId;
        std::int64_t firstFmVersion = location->FMVersion;
        CheckResolvedServicePartition(location, fm, store, partitionCuid);
        
        // update FM
        fm.IncrementCuidFMVersion(partitionCuid);

        // refreshing location
        location = SyncResolveService(client, name, PartitionKey(0), location);
        CheckResolvedServicePartition(location, fm, store, partitionCuid);
        std::int64_t secondFmVersion = location->FMVersion;
        expect(firstFmVersion != secondFmVersion) << fatal;
        
        // resolve again with no refresh
        auto location2 = SyncResolveService(client, name, PartitionKey(0), nullptr);
        CompareResolvedServicePartitions(location, location2, 0);
        CheckResolvedServicePartition(location2, fm, store, partitionCuid);
        expect(secondFmVersion == location2->FMVersion) << fatal;
        
        // update FM
        fm.IncrementCuidFMVersion(partitionCuid);

        // resolve again with no refresh
        location = SyncResolveService(client, name, PartitionKey(0), nullptr);
        expect(partitionCuid == location->Locations.ConsistencyUnitId) << fatal;
        expect(fm.GetFMVersion() != location->FMVersion) << fatal;
        expect(secondFmVersion == location->FMVersion) << fatal;
        expect(store.GetStoreVersion() == location->StoreVersion) << fatal;

        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
    }

    void Cases::ServiceOffline_Int64Key()
    {
        NamingUri name(L"ServiceOffline_Int64Key");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 10, 1, 1),
            0,
            1000,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(0);
        InnerServiceOfflineTest(name, pk, psd);
    }

    void Cases::ServiceOffline_SingletonKey()
    {
        NamingUri name(L"ServiceOffline_SingletonKey");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            psd).IsSuccess()) << fatal;
        PartitionKey pk;
        InnerServiceOfflineTest(name, pk, psd);
    }

    void Cases::ServiceOffline_NamedKey()
    {
        NamingUri name(L"ServiceOffline_NamedKey");        
        
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"A");
        partitionNames.push_back(L"B");
        partitionNames.push_back(L"C");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 3, 1, 1),
            partitionNames,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(L"A");
        InnerServiceOfflineTest(name, pk, psd);
    }

    

    void Cases::ResolveAllStateful_Int64Key()
    {
        NamingUri name(L"ResolveAllStateful_Int64Key");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 3, 3),
            0,
            100,
            psd).IsSuccess()) << fatal;
        
        PartitionKey pk(0);
        InnerResolveAllTest(name, pk, psd, true /*isStafeul*/);
    }

    void Cases::ResolveAllStateful_SingletonKey()
    {
        NamingUri name(L"ResolveAllStateful_SingletonKey");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 3, 3),
            psd).IsSuccess()) << fatal;
        PartitionKey pk;
        InnerResolveAllTest(name, pk, psd, true /*isStafeul*/);
    }

    void Cases::ResolveAllStateful_NamedKey()
    {
        NamingUri name(L"ResolveAllStateful_NamedKey");        
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"A");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 3, 3),
            partitionNames,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(L"A");
        InnerResolveAllTest(name, pk, psd, true /*isStafeul*/);
    }

    void Cases::ResolveAllStateless_Int64Key()
    {
        NamingUri name(L"ResolveAllStateless_Int64Key");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 3, 3, false),
            0,
            100,
            psd).IsSuccess()) << fatal;
        
        PartitionKey pk(0);
        InnerResolveAllTest(name, pk, psd, false /*isStafeul*/);
    }

    void Cases::ResolveAllStateless_SingletonKey()
    {
        NamingUri name(L"ResolveAllStateless_SingletonKey");        
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 3, 3, false),
            psd).IsSuccess()) << fatal;
        PartitionKey pk;
        InnerResolveAllTest(name, pk, psd, false /*isStafeul*/);
    }

    void Cases::ResolveAllStateless_NamedKey()
    {
        NamingUri name(L"ResolveAllStateless_NamedKey");        
        std::vector<std::wstring> partitionNames;
        partitionNames.push_back(L"A");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 3, 3, false),
            partitionNames,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(L"A");
        InnerResolveAllTest(name, pk, psd, false /*isStafeul*/);
    }

   

    void Cases::ParallelResolveWithDifferentPrevious()
    {
        Trace.WriteInfo(Constants::TestSource, "Start ParallelResolveWithDifferentPrevious");
        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);  
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        NamingUri name(L"ParallelResolveWithDifferentPrevious");
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 1, 1),
            0,
            100,
            psd).IsSuccess()) << fatal;
        PartitionKey pk(0);
        PartitionKey pk2(1);
        PartitionKey pk3(2);

        // create service
        SynchronousCreateName(client, name);
        SynchronousCreateService(client, psd, fm);
        
        // Resolve once to populate the gateway cache
        ResolvedServicePartitionSPtr location = SyncResolveService(client, name, pk, nullptr);
        ConsistencyUnitId cuid = location->Locations.ConsistencyUnitId;
        CheckResolvedServicePartition(location, fm, store, cuid);
        
        // update FM
        fm.IncrementCuidFMVersion(cuid);

        // Create another client that has 2 gateways: one is invalid, the other is valid
        // The client will first try the first gateway, timeout and move to the second, succeeding the operation.
        // This is done to delay the processing of the first naming operations.
        std::vector<std::wstring> listenAddresses2;
        listenAddresses2.push_back(L"127.0.0.1:2333");
        listenAddresses2.push_back(gatewayAddress);
        clientSPtr2_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses2));
        FabricClientImpl & client2 = *clientSPtr2_;

        // Start multiple resolves in parallel, for different keys (of the same partition) and different previous
        // Validate that the previous values are respected.
        // Ensure that the primary that goes over the wire has no previous and that its processing takes some time,
        // so the next operations can link to it.

        // Linking chain:
        // Primary(PK)-NULL ; Secondary(PK)-location
        // Primary(PK2)-location
        // Primary(PK3)-NULL ; Secondary(PK3)-location

        // First start Primary(PK)-NULL and add delay before starting the others.
        // When it completes, it will complete Primary(PK3)-NULL only
        // (unless one of operations with non-null previous completes first,
        // due to PING timeout timing relative to starting the operations,
        // in which case all operations should complete with the newer result).
        // Then the others will complete with the updated result. 
        std::vector<std::pair<PartitionKey, ResolvedServicePartitionSPtr>> requests;
        requests.push_back(std::pair<PartitionKey, ResolvedServicePartitionSPtr>(pk, nullptr));
        requests.push_back(std::pair<PartitionKey, ResolvedServicePartitionSPtr>(pk, location));
        requests.push_back(std::pair<PartitionKey, ResolvedServicePartitionSPtr>(pk2, location));
        requests.push_back(std::pair<PartitionKey, ResolvedServicePartitionSPtr>(pk3, nullptr));
        requests.push_back(std::pair<PartitionKey, ResolvedServicePartitionSPtr>(pk3, location));

        atomic_uint64 ops(static_cast<std::uint64_t>(requests.size()));
        ManualResetEvent waitAll;

        // The first resolve has no previous, becomes primary and goes to the gateway to resolve;
        // it will return the cached gateway entry.
        bool first = true;
        for (auto it = requests.begin(); it != requests.end(); ++it)
        {
            ResolvedServicePartitionSPtr previous = it->second;
            bool hasPrevious = (previous != nullptr);
            BeginResolveServicePartition(
                client2,
                name,
                it->first,
                TimeSpan::FromSeconds(20),
                [this, &client2, &location, &ops, &waitAll, hasPrevious, first](AsyncOperationSPtr const & resolveOperation)
                {
                    ResolvedServicePartitionSPtr partition;
                    EndResolveServicePartition(resolveOperation, client2, /*out*/partition);
                    if (hasPrevious)
                    {
                        // The result should be newer than the first location
                        CompareResolvedServicePartitions(location, partition, -1);
                    }
                    else if (first)
                    {
                        // Either 0 or -1 are valid results, based on the timing between starting requests
                        // and ping timeout to the invalid gatewy
                        CompareResolvedServicePartitions(location, partition, 1, false);
                    }

                    if (--ops == 0)
                    {
                        waitAll.Set();
                    }
                },
                AsyncOperationSPtr(),
                std::move(previous));

            first = false;
            if (!previous)
            {
                // Delay just enough to ensure the operation without Previous starts processing first
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }

        expect(waitAll.WaitOne(TimeSpan::FromSeconds(60))) << fatal;
        
        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
        expect(client2.Close().IsSuccess()) << fatal;
    }

    void Cases::ResolvePartition()
    {
        // setup gateway
        std::wstring gatewayAddress;
        root_ = CreateRoot(gatewayAddress);  
        FauxStore store(NodeId(LargeInteger(0,1)));
        FauxFM fm(root_->fsForFm_);
        fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);        
        root_->router_.Initialize(store, fm.Id, fm.Id);
        root_->router_.Initialize(fm, store.Id, store.Id);   

        // setup client
        std::vector<std::wstring> listenAddresses;
        listenAddresses.push_back(gatewayAddress);
        clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
        FabricClientImpl & client = *clientSPtr_;

        // create service
        NamingUri name(L"ResolvePartition");        
        SynchronousCreateName(client, name);
        PartitionedServiceDescriptor psd;
        expect(PartitionedServiceDescriptor::Create(
            CreateServiceDescription(name, 1, 3, 3, false),
            0,
            100,
            psd).IsSuccess()) << fatal;
        SynchronousCreateService(client, psd, fm);


        // resolve a partition location
        ResolvedServicePartitionSPtr location;
        ErrorCode error;
        AutoResetEvent wait;
        client.BeginResolvePartition(
            psd.Cuids[0], 
            TimeSpan::FromSeconds(20),
            [this, &client, &error, &location, &wait] (AsyncOperationSPtr const & operation)
        {
            error = client.EndResolvePartition(operation, location);
            wait.Set();
        },
        root_->CreateMultiRoot(client));

        expect(wait.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        expect(ErrorCodeValue::Success == error.ReadValue()) << fatal;
        std::int64_t firstFMVersion = location->FMVersion;
        expect(fm.GetFMVersion() == location->FMVersion) << fatal;

        fm.IncrementFMVersion();

        client.BeginResolvePartition(
            psd.Cuids[0], 
            TimeSpan::FromSeconds(20),
            [this, &client, &error, &location, &wait] (AsyncOperationSPtr const & operation)
        {
            error = client.EndResolvePartition(operation, location);
            wait.Set();
        },
        root_->CreateMultiRoot(client));

        expect(wait.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        expect(ErrorCodeValue::Success == error.ReadValue()) << fatal;
        expect(fm.GetFMVersion() == location->FMVersion) << fatal;
        expect(firstFMVersion != location->FMVersion) << fatal;

        root_->Close();
        expect(client.Close().IsSuccess()) << fatal;
    }

    static const boost::ut::suite<"CachingTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "CachingTestSuite/Notification_Basic_Int64Key"_test = [] { Cases().Notification_Basic_Int64Key(); };
        "CachingTestSuite/Notification_Basic_SingletonKey"_test = [] { Cases().Notification_Basic_SingletonKey(); };
        "CachingTestSuite/Notification_Basic_NamedKey"_test = [] { Cases().Notification_Basic_NamedKey(); };
        "CachingTestSuite/Notification_MultiParams"_test = [] { Cases().Notification_MultiParams(); };
        "CachingTestSuite/Notification_MultiParams_ReachMsgSize"_test = [] { Cases().Notification_MultiParams_ReachMsgSize(); };
        "CachingTestSuite/Notification_MultiParams_ReachMsgCount"_test = [] { Cases().Notification_MultiParams_ReachMsgCount(); };
        "CachingTestSuite/Notification_NoUpdates"_test = [] { Cases().Notification_NoUpdates(); };
        "CachingTestSuite/Notification_CreateDeleteService"_test = [] { Cases().Notification_CreateDeleteService(); };
        "CachingTestSuite/Notification_AdvDeleteService"_test = [] { Cases().Notification_AdvDeleteService(); };
        "CachingTestSuite/Notification_MultiService"_test = [] { Cases().Notification_MultiService(); };
        "CachingTestSuite/Notification_Wrong_PartitionKey"_test = [] { Cases().Notification_Wrong_PartitionKey(); };
        "CachingTestSuite/Notification_UnplacedService"_test = [] { Cases().Notification_UnplacedService(); };
        "CachingTestSuite/GetCachedVersion_Int64Key"_test = [] { Cases().GetCachedVersion_Int64Key(); };
        "CachingTestSuite/GetCachedVersion_SingletonKey"_test = [] { Cases().GetCachedVersion_SingletonKey(); };
        "CachingTestSuite/GetCachedVersion_NamedKey"_test = [] { Cases().GetCachedVersion_NamedKey(); };
        "CachingTestSuite/Refresh_PartitionVersion_Int64Key"_test = [] { Cases().Refresh_PartitionVersion_Int64Key(); };
        "CachingTestSuite/Refresh_PartitionVersion_SingletonKey"_test = [] { Cases().Refresh_PartitionVersion_SingletonKey(); };
        "CachingTestSuite/Refresh_PartitionVersion_NamedKey"_test = [] { Cases().Refresh_PartitionVersion_NamedKey(); };
        "CachingTestSuite/Refresh_StoreVersion"_test = [] { Cases().Refresh_StoreVersion(); };
        "CachingTestSuite/Refresh_UnplacedService"_test = [] { Cases().Refresh_UnplacedService(); };
        "CachingTestSuite/DeleteServiceClearing_Int64Key"_test = [] { Cases().DeleteServiceClearing_Int64Key(); };
        "CachingTestSuite/DeleteServiceClearing_SingletonKey"_test = [] { Cases().DeleteServiceClearing_SingletonKey(); };
        "CachingTestSuite/DeleteServiceClearing_NamedKey"_test = [] { Cases().DeleteServiceClearing_NamedKey(); };
        "CachingTestSuite/BypassStoreRequest"_test = [] { Cases().BypassStoreRequest(); };
        "CachingTestSuite/ReplacingEmptySTEs_Int64Key"_test = [] { Cases().ReplacingEmptySTEs_Int64Key(); };
        "CachingTestSuite/ReplacingEmptySTEs_SingletonKey"_test = [] { Cases().ReplacingEmptySTEs_SingletonKey(); };
        "CachingTestSuite/ReplacingEmptySTEs_NamedKey"_test = [] { Cases().ReplacingEmptySTEs_NamedKey(); };
        "CachingTestSuite/CacheSizeLimit"_test = [] { Cases().CacheSizeLimit(); };
        "CachingTestSuite/ClientCacheUpdate"_test = [] { Cases().ClientCacheUpdate(); };
        "CachingTestSuite/ServiceOffline_Int64Key"_test = [] { Cases().ServiceOffline_Int64Key(); };
        "CachingTestSuite/ServiceOffline_SingletonKey"_test = [] { Cases().ServiceOffline_SingletonKey(); };
        "CachingTestSuite/ServiceOffline_NamedKey"_test = [] { Cases().ServiceOffline_NamedKey(); };
        "CachingTestSuite/ResolveAllStateful_Int64Key"_test = [] { Cases().ResolveAllStateful_Int64Key(); };
        "CachingTestSuite/ResolveAllStateful_SingletonKey"_test = [] { Cases().ResolveAllStateful_SingletonKey(); };
        "CachingTestSuite/ResolveAllStateful_NamedKey"_test = [] { Cases().ResolveAllStateful_NamedKey(); };
        "CachingTestSuite/ResolveAllStateless_Int64Key"_test = [] { Cases().ResolveAllStateless_Int64Key(); };
        "CachingTestSuite/ResolveAllStateless_SingletonKey"_test = [] { Cases().ResolveAllStateless_SingletonKey(); };
        "CachingTestSuite/ResolveAllStateless_NamedKey"_test = [] { Cases().ResolveAllStateless_NamedKey(); };
        "CachingTestSuite/ParallelResolveWithDifferentPrevious"_test = [] { Cases().ParallelResolveWithDifferentPrevious(); };
        "CachingTestSuite/ResolvePartition"_test = [] { Cases().ResolvePartition(); };
    };
    }

	void CachingTest::InnerCacheTest(
		NamingUri const & name,
		PartitionKey const & partitionKey,
		PartitionedServiceDescriptor const & psd)
	{
			// setup gateway
			std::wstring gatewayAddress;
			root_ = CreateRoot(gatewayAddress);
			FauxStore store(NodeId(LargeInteger(0, 1)));
			FauxFM fm(root_->fsForFm_);
			fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);
			root_->router_.Initialize(store, fm.Id, fm.Id);
			root_->router_.Initialize(fm, store.Id, store.Id);

			// setup client
			std::vector<std::wstring> listenAddresses;
			listenAddresses.push_back(gatewayAddress);
			clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
			FabricClientImpl & client = *clientSPtr_;

			// create service
			SynchronousCreateName(client, name);
			SynchronousCreateService(client, psd, fm, true);

			// view empty cache
			ResolvedServicePartitionSPtr location, location1;
			bool entryExists = client.Test_TryGetCachedServiceResolution(name, partitionKey, location);
			expect(!(entryExists)) << "Initial GetCachedServiceResolution" << fatal;
			expect(location == nullptr) << "GetCachedServiceResolution: no location" << fatal;

			// do refresh
			location = SyncResolveService(client, name, partitionKey, nullptr /*previous*/);
			ConsistencyUnitId cuid = location->Locations.ConsistencyUnitId;
			CheckResolvedServicePartition(location, fm, store, cuid);

			// see if cache has updated
			ResolvedServicePartitionSPtr cacheLocation;
			entryExists = client.Test_TryGetCachedServiceResolution(name, partitionKey, cacheLocation);
			expect(entryExists) << "GetCachedServiceResolution" << fatal;
			CompareResolvedServicePartitions(cacheLocation, location, 0);

			// update FM version and send broadcast
			fm.IncrementCuidFMVersion(cuid);
			root_->ServiceResolverProcessWouldBeBroadcastMessage(cuid, name.ToString(), fm);

			// check there is no change in cached entry
			ResolvedServicePartitionSPtr cacheLocation2;
			entryExists = client.Test_TryGetCachedServiceResolution(name, partitionKey, cacheLocation2);
			expect(entryExists) << "GetCachedServiceResolution" << fatal;
			CompareResolvedServicePartitions(cacheLocation2, location, 0);

			root_->Close();
			expect(client.Close().IsSuccess()) << fatal;
		}

	void CachingTest::InnerRefreshTest(
		NamingUri const & name,
		PartitionKey const & partitionKey,
		PartitionedServiceDescriptor const & psd)
	{
		// setup gateway
		std::wstring gatewayAddress;
		root_ = CreateRoot(gatewayAddress);
		FauxStore store(NodeId(LargeInteger(0, 1)));
		FauxFM fm(root_->fsForFm_);
		fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);
		root_->router_.Initialize(store, fm.Id, fm.Id);
		root_->router_.Initialize(fm, store.Id, store.Id);

		// setup client
		std::vector<std::wstring> listenAddresses;
		listenAddresses.push_back(gatewayAddress);
		clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
		FabricClientImpl & client = *clientSPtr_;

		// create service
		SynchronousCreateName(client, name);
		SynchronousCreateService(client, psd, fm);

		// resolve once to populate cache
		ResolvedServicePartitionSPtr location = SyncResolveService(client, name, partitionKey, nullptr);
		ConsistencyUnitId partitionCuid = location->Locations.ConsistencyUnitId;
		CheckResolvedServicePartition(location, fm, store, partitionCuid);

		std::int64_t firstFmVersion = location->FMVersion;
		std::int64_t firstStoreVersion = location->StoreVersion;

		// refresh and verify same results
		location = SyncResolveService(client, name, partitionKey, location);
		CheckResolvedServicePartition(location, fm, store, partitionCuid);

		// update FM
		fm.IncrementCuidFMVersion(partitionCuid);

		// resolve and verify update
		ResolvedServicePartitionSPtr location2 = SyncResolveService(client, name, partitionKey, location/*previous*/);

		CheckResolvedServicePartition(location2, fm, store, partitionCuid);
		expect(firstStoreVersion == store.GetStoreVersion()) << fatal;
		std::int64_t secondFmVersion = location2->FMVersion;
		expect(firstFmVersion != secondFmVersion) << fatal;
		CompareResolvedServicePartitions(location2, location, 1);

		// update FM and broadcast
		fm.IncrementCuidFMVersion(partitionCuid);
		root_->ServiceResolverProcessWouldBeBroadcastMessage(partitionCuid, name.ToString(), fm);

		// update FM again with no broadcast (clientVersion < gatewayVersion < fmVersion)
		fm.IncrementCuidFMVersion(partitionCuid);

		// refresh and verify returned data matches gateway's cache, not the FM's entry
		ResolvedServicePartitionSPtr location3 = SyncResolveService(client, name, partitionKey, location2 /*previous*/);
		CompareResolvedServicePartitions(location2, location3, -1);

		expect(partitionCuid == location3->Locations.ConsistencyUnitId) << fatal;
		std::int64_t thirdFmVersion = location3->FMVersion;
		expect(secondFmVersion != thirdFmVersion) << fatal;
		expect(fm.GetCuidFMVersion(partitionCuid) != thirdFmVersion) << fatal;
		expect(firstStoreVersion == location->StoreVersion) << fatal;

		// refresh and verify returned data matches FM's entry
		ResolvedServicePartitionSPtr location4 = SyncResolveService(client, name, partitionKey, location3 /*previous*/);
		CheckResolvedServicePartition(location4, fm, store, partitionCuid);
		CompareResolvedServicePartitions(location4, location3, 1);

		root_->Close();
		expect(client.Close().IsSuccess()) << fatal;
	}

	void CachingTest::InnerDeleteServiceClearing(
		NamingUri const & name,
		PartitionKey const & partitionKey,
		PartitionedServiceDescriptor const & psd,
		PartitionedServiceDescriptor const & psd2)
	{
		// setup gateway
		std::wstring gatewayAddress;
		root_ = CreateRoot(gatewayAddress);
		FauxStore store(NodeId(LargeInteger(0, 1)));
		FauxFM fm(root_->fsForFm_);
		fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);
		root_->router_.Initialize(store, fm.Id, fm.Id);
		root_->router_.Initialize(fm, store.Id, store.Id);

		// setup client
		std::vector<std::wstring> listenAddresses;
		listenAddresses.push_back(gatewayAddress);
		clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
		FabricClientImpl & client = *clientSPtr_;

		// create service
		SynchronousCreateName(client, name);
		SynchronousCreateService(client, psd, fm);

		// resolve once to populate cache
		ResolvedServicePartitionSPtr location = SyncResolveService(client, name, partitionKey, nullptr);
		ConsistencyUnitId partitionCuid = location->Locations.ConsistencyUnitId;
		CheckResolvedServicePartition(location, fm, store, partitionCuid);
		std::int64_t firstFmVersion = location->FMVersion;
		std::int64_t firstStoreVersion = location->StoreVersion;

		// increase store and fm versions
		store.IncrementStoreVersion();
		fm.IncrementCuidFMVersion(partitionCuid);

		// delete service        
		SynchronousDeleteService(client, name, fm);

		// try to get cached data and fail
		bool entryExists = client.Test_TryGetCachedServiceResolution(name, partitionKey, location);
		expect(!(entryExists)) << "Initial GetCachedServiceResolution" << fatal;

		// re-resolve and fail
		location = SyncResolveService(client, name, partitionKey, nullptr, ErrorCodeValue::UserServiceNotFound);

		// create the service again and resolve
		SynchronousCreateService(client, psd2, fm);
		location = SyncResolveService(client, name, partitionKey, nullptr);
		ConsistencyUnitId partitionCuid2 = location->Locations.ConsistencyUnitId;
		CheckResolvedServicePartition(location, fm, store, partitionCuid2);

		expect(partitionCuid != partitionCuid2) << fatal;
		std::int64_t secondFmVersion = location->FMVersion;
		expect(firstFmVersion != secondFmVersion) << fatal;
		std::int64_t secondStoreVersion = location->StoreVersion;
		expect(firstStoreVersion != secondStoreVersion) << fatal;

		root_->Close();
		expect(client.Close().IsSuccess()) << fatal;
	}

	void CachingTest::InnerServiceOfflineTest(
		NamingUri const & name,
		PartitionKey const & partitionKey,
		PartitionedServiceDescriptor const & psd)
	{
			// setup gateway
			std::wstring gatewayAddress;
			root_ = CreateRoot(gatewayAddress);
			FauxStore store(NodeId(LargeInteger(0, 1)));
			FauxFM fm(root_->fsForFm_);
			fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);
			root_->router_.Initialize(store, fm.Id, fm.Id);
			root_->router_.Initialize(fm, store.Id, store.Id);

			// setup client
			std::vector<std::wstring> listenAddresses;
			listenAddresses.push_back(gatewayAddress);
			clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
			FabricClientImpl & client = *clientSPtr_;

			// create service without adding it to the FM
			SynchronousCreateName(client, name);
			SynchronousCreateService(client, psd, fm, false);
			fm.DirectlyAddService(psd.Service, psd.Cuids, false);

			// resolve locations - should be empty
			SyncResolveService(client, name, partitionKey, nullptr, ErrorCodeValue::ServiceOffline);

			// "place" the service
			fm.IncrementFMVersion();
			fm.PlaceCuids(psd.Cuids);

			// resolve again        
			ResolvedServicePartitionSPtr location = SyncResolveService(client, name, partitionKey, nullptr);
			ConsistencyUnitId partitionCuid = location->Locations.ConsistencyUnitId;
			CheckResolvedServicePartition(location, fm, store, partitionCuid);

			root_->Close();
			expect(client.Close().IsSuccess()) << fatal;
	}

	void CachingTest::InnerResolveAllTest(
		NamingUri const & name,
		PartitionKey const & partitionKey,
		PartitionedServiceDescriptor const & psd,
		bool isStateful)
	{
		// setup gateway
		std::wstring gatewayAddress;
		root_ = CreateRoot(gatewayAddress);
		FauxStore store(NodeId(LargeInteger(0, 1)));
		FauxFM fm(root_->fsForFm_);
		fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);
		root_->router_.Initialize(store, fm.Id, fm.Id);
		root_->router_.Initialize(fm, store.Id, store.Id);

		// setup client
		std::vector<std::wstring> listenAddresses;
		listenAddresses.push_back(gatewayAddress);
		clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
		FabricClientImpl & client = *clientSPtr_;

		// create service
		SynchronousCreateName(client, name);
		SynchronousCreateService(client, psd, fm);

		// update FM and broadcast, so secondary locations are set to known values
		fm.IncrementFMVersion();

		ResolvedServicePartitionSPtr location = SyncResolveService(client, name, partitionKey, nullptr);
		CheckLocation(location, isStateful);

		location = SyncResolveService(client, name, partitionKey, location);
		CheckLocation(location, isStateful);

		expect(client.Close().IsSuccess()) << fatal;

		// setup another client
		listenAddresses.push_back(gatewayAddress);
		clientSPtr2_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
		FabricClientImpl & client2 = *clientSPtr2_;

		location = SyncResolveService(client2, name, partitionKey, location);
		CheckLocation(location, isStateful);

		location = SyncResolveService(client2, name, partitionKey, nullptr);
		CheckLocation(location, isStateful);

		root_->Close();
		expect(client2.Close().IsSuccess()) << fatal;
	}
	void CachingTest::InnerNotificationBasicTest(
		NamingUri const & name,
		PartitionedServiceDescriptor const & psd,
		NamingUri const & name2,
		PartitionKey const & partitionKey2,
		PartitionedServiceDescriptor const & psd2)
	{
			// setup gateway
			std::wstring gatewayAddress;
			root_ = CreateRoot(gatewayAddress);
			FauxStore store(NodeId(LargeInteger(0, 1)));
			FauxFM fm(root_->fsForFm_);
			fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);
			root_->router_.Initialize(store, fm.Id, fm.Id);
			root_->router_.Initialize(fm, store.Id, store.Id);

			// setup client
			std::vector<std::wstring> listenAddresses;
			listenAddresses.push_back(gatewayAddress);
			clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
			FabricClientImpl & client = *clientSPtr_;

			// create services
			SynchronousCreateName(client, name);
			SynchronousCreateService(client, psd, fm);

			SynchronousCreateName(client, name2);
			SynchronousCreateService(client, psd2, fm);

			std::vector<ResolvedServicePartitionSPtr> results;
			std::vector<ServiceLocationNotificationRequestData> requests;
			std::vector<AddressDetectionFailureSPtr> failures;
			requests.push_back(CreateRequestData(name));
			requests.push_back(CreateRequestData(name2, partitionKey2));

			// CHeck that there is no entry in the client cache
			ResolvedServicePartitionSPtr location;
			bool entryExists = client.Test_TryGetCachedServiceResolution(name2, partitionKey2, location);
			expect(!(entryExists)) << "Initial GetCachedServiceResolution" << fatal;
			expect(location == nullptr) << "GetCachedServiceResolution: no location" << fatal;

			ConsistencyUnitId cuid;
			psd2.TryGetCuid(partitionKey2, cuid);

			// Broadcast just the change of the cuid;
			// The gateway should detect missing broadcast and ask for the rest
			std::int64_t startVersion = fm.GetCuidFMVersion(cuid);
			fm.IncrementCuidFMVersion(cuid);
			root_->ServiceResolverProcessWouldBeBroadcastMessage(cuid, name2.ToString(), fm, startVersion, fm.GetFMVersion());

			AutoResetEvent wait;
			StartGetNotifications(client, wait, requests, ErrorCodeValue::Success, results, failures);
			FinishWait(wait, TimeSpan::FromSeconds(20));

			// Receive notifications for *all* partitions of the first service
			// and only the requested partition of the second
			std::map<ConsistencyUnitId, ServiceLocationVersion> previousResults;
			std::vector<NamingUri> serviceNames;
			std::size_t servicePartitionCount = psd.Cuids.size();
			std::size_t partitionCount = servicePartitionCount + 1;

			Trace.WriteInfo(Constants::TestSource, "Check 1: rsps={0}", results);
			CheckResolvedServicePartition(results, partitionCount, fm, store, serviceNames, previousResults);

			std::size_t notifNameCount = 0;
			std::size_t notifName2Count = 0;
			for (auto const & s : serviceNames)
			{
				if (s == name)
				{
					++notifNameCount;
				}
				else if (s == name2)
				{
					++notifName2Count;
				}
				else
				{
					expect(false) << "The notifications should be for the requested services" << fatal;
				}
			}

			expect(servicePartitionCount == notifNameCount) << "Expected number of notif received for first service" << fatal;
			expect(1u == notifName2Count) << "Expected number of notif received for second service" << fatal;

			// Start next poll, passing previous results
			auto it = previousResults.find(cuid);
			expect(it != previousResults.end()) << "cuid found in previous results" << fatal;
			std::map<ConsistencyUnitId, ServiceLocationVersion> previousResults2;
			previousResults2[cuid] = it->second;
			previousResults.erase(it);

			std::vector<ServiceLocationNotificationRequestData> requests2;
			requests2.push_back(CreateRequestData(name, previousResults));
			requests2.push_back(CreateRequestData(name2, previousResults2, partitionKey2));

			StartGetNotifications(client, wait, requests2, ErrorCodeValue::Success, results, failures);

			fm.IncrementCuidFMVersion(cuid);
			expect(root_->WaitForNotificationRegisteredForBroadcastUpdates(name2, cuid)) << fatal;
			root_->ServiceResolverProcessWouldBeBroadcastMessage(cuid, name2.ToString(), fm);

			FinishWait(wait, TimeSpan::FromSeconds(20));

			expect(1U == results.size()) << fatal;

			Trace.WriteInfo(Constants::TestSource, "Check 2: rsps={0}", results);
			CheckResolvedServicePartition(results[0], fm, store, cuid);

			// The client cache should be updated with the new entry
			entryExists = client.Test_TryGetCachedServiceResolution(name2, partitionKey2, location);
			expect(entryExists) << "GetCachedServiceResolution" << fatal;
			CompareResolvedServicePartitions(location, results[0], 0);

			// increment FM version, send broadcast and resolve to bring in the newer result
			fm.IncrementCuidFMVersion(cuid);
			root_->ServiceResolverProcessWouldBeBroadcastMessage(cuid, name.ToString(), fm);
			ResolvedServicePartitionSPtr location2 = SyncResolveService(client, name2, partitionKey2, location /*previous*/);
			entryExists = client.Test_TryGetCachedServiceResolution(name2, partitionKey2, location2);
			expect(entryExists) << "GetCachedServiceResolution" << fatal;
			CompareResolvedServicePartitions(results[0], location2, -1);

			std::map<ConsistencyUnitId, ServiceLocationVersion> previous;
			previous[cuid] = ServiceLocationVersion(results[0]->FMVersion, results[0]->Generation, results[0]->StoreVersion);
			std::vector<ServiceLocationNotificationRequestData> requests3;
			requests3.push_back(CreateRequestData(name2, previous, partitionKey2));

			// Notification should return the new result, cached on the client
			StartGetNotifications(client, wait, requests3, ErrorCodeValue::Success, results, failures);
			FinishWait(wait, TimeSpan::FromSeconds(20));

			expect(1U == results.size()) << fatal;
			CompareResolvedServicePartitions(results[0], location2, 0);

			root_->Close();
			expect(client.Close().IsSuccess()) << fatal;
		}
		void CachingTest::InnerReplacingEmptySTEs(
			NamingUri const & name,
			PartitionKey const & partitionKey,
			PartitionedServiceDescriptor const & psd)
		{
			// setup gateway1
			std::wstring gatewayAddress;
			root_ = CreateRoot(gatewayAddress);
			FauxStore store(NodeId(LargeInteger(0, 1)));
			FauxFM fm(root_->fsForFm_);
			fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);
			root_->router_.Initialize(store, fm.Id, fm.Id);
			root_->router_.Initialize(fm, store.Id, store.Id);

			// setup client1
			std::vector<std::wstring> listenAddresses;
			listenAddresses.push_back(gatewayAddress);
			std::shared_ptr<FabricClientImpl> clientSPtr = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
			FabricClientImpl & client = *clientSPtr;

			// setup gateway2
			std::wstring gatewayAddress2(L"127.0.0.1:12351");
			RootSPtr root2 = CreateRoot(gatewayAddress2);
			root2->router_.Initialize(store, fm.Id, fm.Id);
			root2->router_.Initialize(fm, store.Id, store.Id);

			// setup client2
			std::vector<std::wstring> listenAddresses2;
			listenAddresses2.push_back(gatewayAddress2);
			std::shared_ptr<FabricClientImpl> clientSPtr2 = std::make_shared<FabricClientImpl>(std::move(listenAddresses2));
			FabricClientImpl & client2 = *clientSPtr2;

			// create service with client1
			SynchronousCreateName(client, name);
			SynchronousCreateService(client, psd, fm);

			// Client1 will make a service-resolution through Gateway1 & Client2 will make a service-resolution with Gateway2. So both of them will have the same entries.
			ResolvedServicePartitionSPtr location = SyncResolveService(client, name, partitionKey, nullptr);
			ConsistencyUnitId partitionCuid = location->Locations.ConsistencyUnitId;
			CheckResolvedServicePartition(location, fm, store, partitionCuid);

			ResolvedServicePartitionSPtr location2 = SyncResolveService(client2, name, partitionKey, nullptr);
			CompareResolvedServicePartitions(location, location2, 0);

			// Client1 will make delete-service request from Gateway1. So the caches will be deleted from gateway1/Client1 and the StoreService
			SynchronousDeleteService(client, name, fm);

			// FM will send a broadcast message for this service to all the nodes. 
			// PSD is removed from StoreService due to the DeleteService.
			// PSD is removed from Gateway1 due to the DeleteService.
			// PSD will exist in Gateway2 until FM broadcasts the delete.
			//
			Trace.WriteInfo(Constants::TestSource, "Broadcasting live entries");

			for (auto const & cuid : psd.Cuids)
			{
				fm.IncrementCuidFMVersion(cuid);
			}

			root_->ServiceResolverProcessWouldBeBroadcastMessage(psd.Cuids, name.ToString(), fm);
			root2->ServiceResolverProcessWouldBeBroadcastMessage(psd.Cuids, name.ToString(), fm);

			Trace.WriteInfo(Constants::TestSource, "Resolving after broadcasted live entry");

			SyncResolveService(client, name, partitionKey, location, ErrorCodeValue::UserServiceNotFound);
			ResolvedServicePartitionSPtr location3 = SyncResolveService(client2, name, partitionKey, location2);
			CheckResolvedServicePartition(location3, fm, store, partitionCuid);

			// Once FM broadcasts the delete, then the PSD is removed from Gateway2 as well.

			Trace.WriteInfo(Constants::TestSource, "Broadcasting deletes");

			for (auto const & cuid : psd.Cuids)
			{
				fm.IncrementCuidFMVersion(cuid);
			}


			root_->ServiceResolverProcessWouldBeBroadcastMessage(psd.Cuids, name.ToString(), fm, L"", std::vector<std::wstring>());
			root2->ServiceResolverProcessWouldBeBroadcastMessage(psd.Cuids, name.ToString(), fm, L"", std::vector<std::wstring>());

			Trace.WriteInfo(Constants::TestSource, "Resolving after broadcasted delete");

			SyncResolveService(client, name, partitionKey, nullptr, ErrorCodeValue::UserServiceNotFound);
			SyncResolveService(client2, name, partitionKey, location3, ErrorCodeValue::UserServiceNotFound);
			SyncResolveService(client2, name, partitionKey, nullptr, ErrorCodeValue::UserServiceNotFound);

			root2->Close();
			root_->Close();
			expect(client.Close().IsSuccess()) << fatal;
			expect(client2.Close().IsSuccess()) << fatal;
		}
    bool CachingTest::MethodSetup()
    {
        Config cfg;
        return true;
    }

    bool CachingTest::MethodCleanup()
    {
        if (root_)
        {
            if (root_->entreeService_->State.Value != FabricComponentState::Closed)
            {
                expect(root_->entreeService_->Close().IsSuccess()) << fatal;
            }

            root_.reset();
        }

        if (clientSPtr_)
        {
            if (clientSPtr_->State.Value != FabricComponentState::Closed)
            {
                expect(clientSPtr_->Close().IsSuccess()) << fatal;
            }

            clientSPtr_.reset();
        }

        if (clientSPtr2_)
        {
            if (clientSPtr2_->State.Value != FabricComponentState::Closed)
            {
                expect(clientSPtr2_->Close().IsSuccess()) << fatal;
            }

            clientSPtr2_.reset();
        }

        NamingConfig::GetConfig().Test_Reset();
        ClientConfig::GetConfig().Test_Reset();
        ServiceModelConfig::GetConfig().Test_Reset();

        return true;
    }

    RootSPtr CachingTest::CreateRoot(std::wstring & gatewayAddress)
    {
        USHORT basePort = 0;
        TestPortHelper::GetPorts(5, basePort);
        std::wstring addr1 = wformatString("127.0.0.1:{0}", basePort++);
        std::wstring addr2 = wformatString("127.0.0.1:{0}", basePort++);
        std::wstring addr3 = wformatString("127.0.0.1:{0}", basePort++);
        std::wstring addr4 = wformatString("127.0.0.1:{0}", basePort++);
        gatewayAddress = addr3;
        NodeId entreeId(LargeInteger(0,1));
        NodeConfig nodeConfig(entreeId, addr1, addr2, L"");
        NodeConfig fmConfig(NodeId::MinNodeId, addr1, addr2, L"");
        return GatewayRoot::Create(nodeConfig, addr3, addr4, fmConfig);
    }


    ServiceDescription CachingTest::CreateServiceDescription(
        NamingUri const & name,
        int partitionCount,
        int replicaCount,
        int minWrite,
        bool isStateful)
    {
        return ServiceDescription(
            name.ToString(),
            0,
            0,
            partitionCount, 
            replicaCount, 
            minWrite, 
            isStateful,
            false,  // has persisted
            TimeSpan::Zero,
            TimeSpan::Zero,
            TimeSpan::Zero,
            ServiceModel::ServiceTypeIdentifier(ServiceModel::ServicePackageIdentifier(), L"TestType"), 
            std::vector<Reliability::ServiceCorrelationDescription>(),
            L"",    // placement constraints
            0, 
            std::vector<Reliability::ServiceLoadMetricDescription>(),
            0,
            std::vector<std::byte>());
    }

    void CachingTest::SynchronousCreateName(/* [in] */ FabricClientImpl & client, NamingUri const & nameToTest)
    {
        AutoResetEvent wait;
        auto ptr = client.BeginCreateName(
            nameToTest,
            TimeSpan::FromSeconds(20),
            [this, &wait] (AsyncOperationSPtr const &)
        {
            wait.Set();
        },
        root_->CreateMultiRoot(client));
        expect(wait.WaitOne(TimeSpan::FromSeconds(30))) << "CreateName" << fatal;

        ErrorCode error = client.EndCreateName(ptr);
        Trace.WriteInfo(Constants::TestSource, "EndCreateName returned error {0}", error);
		expect(error.IsSuccess()) << Common::formatString("SynchronousCreateName {0}", nameToTest.Name.c_str()) << fatal;
    }

    void CachingTest::SynchronousCreateService(/* [in] */ FabricClientImpl & client, PartitionedServiceDescriptor const & psd, /* [in] */ FauxFM & fm, bool placeServiceInFM)
    {
        AutoResetEvent wait;
        ServiceModel::PartitionedServiceDescWrapper wrapper;
        psd.ToWrapper(wrapper);
        auto ptr = client.BeginInternalCreateService(
            psd,
            ServiceModel::ServicePackageVersion(),
            0,            
            TimeSpan::FromSeconds(20),
            [this, &wait] (AsyncOperationSPtr const &)
        {                
            wait.Set();
        },
        root_->CreateMultiRoot(client));
        expect(wait.WaitOne(TimeSpan::FromSeconds(30))) << "CreateService" << fatal;

        ErrorCode error = client.EndCreateService(ptr);
        Trace.WriteInfo(Constants::TestSource, "EndCreateService returned error {0}.", error);
        expect(error.IsSuccess()) << "SynchronousCreateService" << fatal;
        fm.DirectlyAddService(psd.Service, psd.Cuids, placeServiceInFM);
    }

    void CachingTest::SynchronousDeleteService(/* [in] */ FabricClientImpl & client, NamingUri const & name, /* [in] */ FauxFM & fm)
    {
        AutoResetEvent wait;
        auto ptr = client.BeginInternalDeleteService(
            ServiceModel::DeleteServiceDescription(name),
            ActivityId(Guid::NewGuid()),
            TimeSpan::FromSeconds(20),
            [this, &wait] (AsyncOperationSPtr const &)
        {                
            wait.Set();
        },
        root_->CreateMultiRoot(client));
        expect(wait.WaitOne(TimeSpan::FromSeconds(30))) << "DeleteService" << fatal;

        bool unused;
        ErrorCode error = client.EndInternalDeleteService(ptr, unused);
        Trace.WriteInfo(Constants::TestSource, "EndDeleteService returned error {0}.", error);
        expect(error.IsSuccess()) << "SynchronousDeleteService" << fatal;
        fm.DirectlyRemoveService(name.ToString());
    }

    void CachingTest::GetNotificationsInBatches(
        /* [in] */ FabricClientImpl & client,
        std::vector<ServiceLocationNotificationRequestData> const & requests,
        ErrorCodeValue::Enum const expectedError,
        int minExpectedMessageCount,
        /* [out] */ std::vector<ResolvedServicePartitionSPtr> & results,
        /* [out] */ std::vector<AddressDetectionFailureSPtr> & failures)
    {
        Trace.WriteInfo("CachingTestSource", "Register for notifications for {0} requests", requests.size());

        // Maintain a copy of the requests to compute future requests based on it
        std::vector<ServiceLocationNotificationRequestData> sentRequests(requests);
        results.clear();
        failures.clear();
        std::unique_ptr<NameRangeTuple> firstNonProcessedRequest = nullptr;
        int maxRetry = minExpectedMessageCount + 20;
        int messageCount = -1;

        AutoResetEvent wait;
        for (int opIndex = 0; opIndex < maxRetry; ++opIndex)
        {
            Trace.WriteInfo("CachingTestSource", "Start message {0}", opIndex);
            wait.Reset();
            
            std::vector<ResolvedServicePartitionSPtr> partialResults;
            std::vector<AddressDetectionFailureSPtr> partialFailures;
            bool updateFirstNonProcessedRequest;
            std::vector<ServiceLocationNotificationRequestData> copy(sentRequests);
            auto operation = client.BeginInternalLocationChangeNotificationRequest(
                std::move(copy), 
                std::move(FabricActivityHeader()), 
                [&] (AsyncOperationSPtr const & op)
                {
                    FabricActivityHeader activityId;
                    ErrorCode error = client.EndInternalLocationChangeNotificationRequest(op, partialResults, partialFailures, updateFirstNonProcessedRequest, firstNonProcessedRequest, activityId);
                    expect(static_cast<int>(expectedError) == error.ReadValue()) << Common::formatString("{0}: EndGetNotification returned {1}, expected {2}", "{3}: EndGetNotification returned {4}, expected {5}", activityId.Guid.ToString().c_str(), error.ErrorCodeValueToString().c_str(), ErrorCode(expectedError).ErrorCodeValueToString().c_str()) << fatal;

                    wait.Set();
                }, 
                root_->CreateMultiRoot(client));

            auto result = wait.WaitOne(30000);
			expect(result) << Common::formatString("Notification wait expected success, actual {0}", result) << fatal;

            for (auto it = partialResults.begin(); it != partialResults.end(); ++it)
            {
                results.push_back(std::move(*it));
            }

            for (auto it = partialFailures.begin(); it != partialFailures.end(); ++it)
            {
                failures.push_back(std::move(*it));
            }

            if (firstNonProcessedRequest)
            {
                // Search for the first non-processed request and start enumerating from there
                Trace.WriteInfo(Constants::TestSource, "Search requests for firstNonProcessed={0}", *firstNonProcessedRequest);
                expect(updateFirstNonProcessedRequest) << "UpdateFirstNonProcessedRequest should be true" << fatal;
                bool found = false;
                std::size_t i = 0;
                while(i < requests.size() && (!found))
                {
                    if (requests[i].Name == firstNonProcessedRequest->Name && 
                        firstNonProcessedRequest->Info.RangeContains(requests[i].Partition))
                    {
                        found = true;
                    }
                    else
                    {
                        ++i;
                    }
                }

                expect(found) << "Previous firstNonProcessedRequest is found" << fatal;

                // Copy items fron here to the end
                // Then from the beginning to this point (using previous returned results, to ask for newer results)
                Trace.WriteInfo("CachingTestSource", "Build request: count={0}, firstNonProcessed at index {1}", requests.size(), i);

                std::vector<ServiceLocationNotificationRequestData> newRequests;
                std::size_t j = i;
                
                do
                {
                    if (j == sentRequests.size())
                    {
                        // start from the beginning
                        j = 0;
                    }
                
                    // Get the previous result, if any
                    auto const & initialRequest = sentRequests[j];
                    auto itResults = std::find_if(results.begin(), results.end(),
                        [&initialRequest](ResolvedServicePartitionSPtr const & rsp) -> bool
                        { 
                            NamingUri name;
                            return (rsp->TryGetName(name)) && (name == initialRequest.Name) && 
                                rsp->PartitionData.RangeContains(initialRequest.Partition);
                        });

                    if (itResults != results.end())
                    {
                        Trace.WriteInfo(Constants::TestSource, "{0}: Add {1} - previous RSP", j, initialRequest);
                        auto rsp = *itResults;
                        std::map<ConsistencyUnitId, ServiceLocationVersion> previousResults;
                        previousResults[rsp->Locations.ConsistencyUnitId] = ServiceLocationVersion(rsp->FMVersion, rsp->Generation, rsp->StoreVersion);
                        newRequests.push_back(CreateRequestData(initialRequest.Name, previousResults, initialRequest.Partition));                            
                    }
                    else
                    {
                        auto itFailures = std::find_if(failures.begin(), failures.end(),
                            [&initialRequest](AddressDetectionFailureSPtr const & failure) 
                            { 
                                return (failure->PartitionData == initialRequest.Partition) && (failure->Name == initialRequest.Name);
                            });

                        if (itFailures != failures.end())
                        {
                            Trace.WriteInfo(Constants::TestSource, "{0}: Add {1} - previous failure", j, initialRequest);
                            newRequests.push_back(CreateRequestData(initialRequest.Name, *itFailures, initialRequest.Partition));
                        }
                        else
                        {
                            Trace.WriteInfo(Constants::TestSource, "{0}: Add {1} - no previous", j, initialRequest);
                            newRequests.push_back(initialRequest);
                        }
                    }

                    ++j;
                }
                while (j != i);

                std::swap(sentRequests, newRequests);
                if (sentRequests.size() != requests.size())
                {
                    expect(false) << Common::formatString("Not all requests sent {0} != {1}", sentRequests.size(), requests.size()) << fatal;
                }
            }
            else /*firstNonProcessedRequest == nullptr*/
            {
                messageCount = opIndex + 1;
				expect(result) << Common::formatString("Null firstProcessedRequest. Message count = {0}", messageCount) << fatal;
                break;
            }
        }

		expect(messageCount > 0 && messageCount < maxRetry) << Common::formatString("NotificationOperationCount is in limits -- MessageCount {0}, MaxRetry {1}", messageCount, maxRetry) << fatal;
        expect(messageCount >= minExpectedMessageCount) << "There should be multiple messages sent to resolve all entries" << fatal;
    }

    void CachingTest::StartGetNotifications(
        /* [in] */ FabricClientImpl & client,
        /* [in] */ AutoResetEvent & wait,
        std::vector<ServiceLocationNotificationRequestData> const & requests,
        ErrorCodeValue::Enum const expectedError,
        /* [out] */ std::vector<ResolvedServicePartitionSPtr> & results,
        /* [out] */ std::vector<AddressDetectionFailureSPtr> & failures)
    {
        std::vector<ServiceLocationNotificationRequestData> copy(requests);
        results.clear();
        failures.clear();
        auto operation = client.BeginInternalLocationChangeNotificationRequest(
            std::move(copy), 
            std::move(FabricActivityHeader()), 
            [this, &client, &results, &failures, expectedError, &wait] (AsyncOperationSPtr const & op)
            {
                FabricActivityHeader activityId;
                std::unique_ptr<NameRangeTuple> firstNonProcessedRequest;
                bool useCached;
                ErrorCode error = client.EndInternalLocationChangeNotificationRequest(op, results, failures, useCached, firstNonProcessedRequest, activityId);
                expect(static_cast<int>(expectedError) == error.ReadValue()) << Common::formatString("{0}: EndGetNotification returned {1}, expected {2}", "{3}: EndGetNotification returned {4}, expected {5}", activityId.Guid.ToString().c_str(), error.ErrorCodeValueToString().c_str(), ErrorCode(expectedError).ErrorCodeValueToString()) << fatal;

                expect(firstNonProcessedRequest == nullptr) << "EndGetNotification returned empty firstNonProcessedRequest" << fatal;
                wait.Set();
            }, 
            root_->CreateMultiRoot(client));
    }
    
    void CachingTest::FinishWait(
        /* [in] */ AutoResetEvent & wait,
        TimeSpan const timeout, 
        bool success)
    {
        auto result = wait.WaitOne(timeout);
        
        expect(success == result) << Common::formatString("Notification wait: actual {0}, expected {1}", result, success) << fatal;
    }

    AsyncOperationSPtr CachingTest::BeginResolveServicePartition(
        /* [in] */ FabricClientImpl & client,
        NamingUri const & name, 
        PartitionKey const & partitionKey, 
        TimeSpan timeout,
        AsyncCallback const & callback,
        AsyncOperationSPtr const & root,
        ResolvedServicePartitionSPtr const & previous)
    {
        ResolvedServicePartitionSPtr copy = previous;

        ResolvedServicePartitionResultSPtr previousSPtr = 
            std::make_shared<ResolvedServicePartitionResult>(copy);
        Api::IResolvedServicePartitionResultPtr previousPtr = RootedObjectPointer<Api::IResolvedServicePartitionResult>(
            previousSPtr.get(),
            previousSPtr->CreateComponentRoot());

        return client.BeginResolveServicePartition(
            name,
            ServiceResolutionRequestData(partitionKey), 
            previousPtr,
            timeout, 
            callback, 
            root);
    }

    void CachingTest::EndResolveServicePartition(
        AsyncOperationSPtr const & resolveOperation,
        /* [in] */ FabricClientImpl & client,
        /* [out] */ ResolvedServicePartitionSPtr & partition,
        ErrorCodeValue::Enum expected)
    {
        Api::IResolvedServicePartitionResultPtr resultPtr; 
        ErrorCode error = client.EndResolveServicePartition(resolveOperation, resultPtr);
        expect(expected == error.ReadValue()) << "EndResolveServicePartition" << fatal;

        if (error.IsSuccess())
        {
            if (resultPtr.get())
            {
                ResolvedServicePartitionSPtr resultSPtr;
                partition = ((ResolvedServicePartitionResult*)(resultPtr.get()))->ResolvedServicePartition;
            }
        }
    }

    ResolvedServicePartitionSPtr CachingTest::SyncResolveService(
        /* [in] */ FabricClientImpl & client,
        NamingUri const & name, 
        PartitionKey const & partitionKey, 
        ResolvedServicePartitionSPtr const & previous,
        ErrorCodeValue::Enum expected)
    {
        AutoResetEvent wait;
        ResolvedServicePartitionSPtr partition;
        BeginResolveServicePartition(
            client, 
            name, 
            partitionKey,
            TimeSpan::FromSeconds(20),
            [this, &client, &partition, expected, &wait] (AsyncOperationSPtr const & resolveOperation)
        {
            EndResolveServicePartition(resolveOperation, client, partition, expected);
            wait.Set();
        },
            AsyncOperationSPtr(),
            previous);

        expect(wait.WaitOne(TimeSpan::FromSeconds(30))) << fatal;
        return partition;
    }

    void CachingTest::CheckResolvedServicePartition(
        std::vector<ResolvedServicePartitionSPtr> const & partitions,
        std::size_t expectedCount,
        /* [in] */ FauxFM & fm,
        /* [in] */ FauxStore & store,
        /* [out] */ std::vector<NamingUri> & serviceNames,
        /* [out] */ std::map<ConsistencyUnitId, ServiceLocationVersion> & serviceLocations)
    {
        expect(partitions.size() == expectedCount) << fatal;
        for (ResolvedServicePartitionSPtr const & result : partitions)
        {
            auto cuid = result->Locations.ConsistencyUnitId;
            CheckResolvedServicePartition(result, fm, store, cuid);
            NamingUri serviceName;
            expect(result->TryGetName(serviceName)) << fatal;
            serviceNames.push_back(std::move(serviceName));
            serviceLocations[cuid] = ServiceLocationVersion(result->FMVersion, result->Generation, result->StoreVersion);
        }
    }

    void CachingTest::CheckResolvedServicePartition(
        ResolvedServicePartitionSPtr const & location,
        /* [in] */ FauxFM & fm,
        /* [in] */ FauxStore & store,
        ConsistencyUnitId const & cuid)
    {
        expect(fm.GetCuidFMVersion(cuid) == location->FMVersion) << fatal;
        expect(store.GetStoreVersion() == location->StoreVersion) << fatal;
        expect(cuid == location->Locations.ConsistencyUnitId) << fatal;
    }

    void CachingTest::CheckResolvedServicePartition(
        ResolvedServicePartitionSPtr const & location,
        /* [in] */ FauxFM & fm,
        std::int64_t storeVersion,
        ConsistencyUnitId const & cuid)
    {
        expect(fm.GetCuidFMVersion(cuid) == location->FMVersion) << fatal;
        expect(storeVersion == location->StoreVersion) << fatal;
        expect(cuid == location->Locations.ConsistencyUnitId) << fatal;
    }

    void CachingTest::CheckLocation(ResolvedServicePartitionSPtr const & location, bool isStateful)
    {
        if (isStateful)
        {
            expect(location->Locations.ServiceReplicaSet.IsPrimaryLocationValid) << fatal;
        }
        else
        {
            expect(!(location->IsStateful)) << fatal;
        }
    }

    void CachingTest::CompareResolvedServicePartitions(
        ResolvedServicePartitionSPtr const & left,
        ResolvedServicePartitionSPtr const & right,
        LONG expectedResult, 
        bool expectedEqual)
    {
        std::int32_t compareResult;
        expect(left->CompareVersion(right, compareResult).IsSuccess()) << "Compare rsps" << fatal;

        bool actualEqual = (expectedResult == compareResult);
        expect(expectedEqual == actualEqual) << Common::formatString("Compare RSPs: expected {0}, actual {1}, expected equal = {2}", expectedResult, compareResult, expectedEqual) << fatal;
    }
        
    ServiceLocationNotificationRequestData CachingTest::CreateRequestData(
        NamingUri const & name,
        PartitionKey const & pk)
    {
        return CreateRequestData(name, std::map<ConsistencyUnitId, ServiceLocationVersion>(), pk);
    }

    ServiceLocationNotificationRequestData CachingTest::CreateRequestData(
        NamingUri const & name,
        std::map<Reliability::ConsistencyUnitId, ServiceLocationVersion> const & previousResolves,
        PartitionKey const & pk)
    {
        return ServiceLocationNotificationRequestData(
            name, 
            previousResolves,
            nullptr,
            pk);
    }

    ServiceLocationNotificationRequestData CachingTest::CreateRequestData(
        NamingUri const & name,
        AddressDetectionFailureSPtr const & failure,
        PartitionKey const & pk)
    {
        return ServiceLocationNotificationRequestData(
            name, 
            std::map<ConsistencyUnitId, ServiceLocationVersion>(),
            failure,
            pk);
    }

	void CachingTest::InnerNotificationMultipleParams(
		int serviceCount,
		int partitionCount,
		int replicaCount,
		int keyRequestsPerPartition,
		int replicaNameSize,
		int maxNotificationReplyEntryCount)
	{
		Trace.WriteInfo(
			Constants::TestSource,
			"InnerNotificationMultipleParams: serviceCount={0}, partitionCount={1}, replicaCount={2}, keyRequestsPerPartition={3}, maxNotificationReplyEntryCount={4}",
			serviceCount,
			partitionCount,
			replicaCount,
			keyRequestsPerPartition,
			replicaNameSize,
			maxNotificationReplyEntryCount);

		// setup gateway
		std::wstring gatewayAddress;
		root_ = CreateRoot(gatewayAddress);
		FauxStore store(NodeId(LargeInteger(0, 1)));
		FauxFM fm(root_->fsForFm_);
		fm.DirectlyAddService(root_->namingServiceDescription_, root_->entreeService_->NamingServiceCuids);
		root_->router_.Initialize(store, fm.Id, fm.Id);
		root_->router_.Initialize(fm, store.Id, store.Id);

		// setup client
		std::vector<std::wstring> listenAddresses;
		listenAddresses.push_back(gatewayAddress);
		clientSPtr_ = std::make_shared<FabricClientImpl>(std::move(listenAddresses));
		FabricClientImpl & client = *clientSPtr_;

		// create replica names of the desired length, randomly generated using numbers
		std::wstring primary;
		std::vector<std::wstring> secondaries;
		Random rand;
		bool first = true;
		for (int replIndex = 0; replIndex < replicaCount; ++replIndex)
		{
			std::wstring replicaName;
			StringWriter writer(replicaName);
			for (int i = 0; i < replicaNameSize; ++i)
			{
				writer << rand.Next(0, 9);
			}

			if (first)
			{
				primary = std::move(replicaName);
				first = false;
			}
			else
			{
				secondaries.push_back(std::move(replicaName));
			}
		}

		// create services
		std::wstring nameUriBase(L"InnerNotificationMultipleParams");
		std::vector<ServiceLocationNotificationRequestData> requests;
		int requestSize = 0;
		for (int i = 0; i < serviceCount; ++i)
		{
			std::wstring uri;
			StringWriter(uri).Write("{0}-{1}", nameUriBase, i);
			NamingUri name(std::move(uri));

			int partitionSize = keyRequestsPerPartition + 100;
			std::uint64_t maxPartition = partitionCount * partitionSize;
			Trace.WriteInfo(
				Constants::TestSource,
				"Create service for {0}, pk {1}-{2}",
				name.ToString(),
				0,
				maxPartition);

			PartitionedServiceDescriptor psd;
			expect(PartitionedServiceDescriptor::Create(
				CreateServiceDescription(name, partitionCount, replicaCount, 1),
				0,
				maxPartition,
				psd).IsSuccess()) << fatal;

			SynchronousCreateName(client, name);
			SynchronousCreateService(client, psd, fm);

			for (int j = 0; j < partitionCount; ++j)
			{
				auto partitionStartKey = j * partitionSize + 1;
				Trace.WriteInfo(
					Constants::TestSource,
					"Create requests for {0}, partition {1} (partitionStartKey={2})",
					name.ToString(),
					j,
					partitionStartKey);

				for (int k = 0; k < keyRequestsPerPartition; ++k)
				{
					auto request = std::move(CreateRequestData(name, PartitionKey(partitionStartKey + k)));
					requestSize += static_cast<int>(request.EstimateSize());
					requests.push_back(std::move(request));
				}

				ConsistencyUnitId cuid;
				psd.TryGetCuid(PartitionKey(partitionStartKey), /*out*/cuid);

				Trace.WriteInfo(
					Constants::TestSource,
					"Pk {0} -> CUID {1}",
					partitionStartKey,
					cuid);

				fm.IncrementCuidFMVersion(cuid);

				std::vector<ConsistencyUnitId> cuids;
				cuids.push_back(cuid);
				root_->ServiceResolverProcessWouldBeBroadcastMessage(cuids, name.ToString(), fm, 1, fm.GetCuidFMVersion(cuid), primary, secondaries);
			}
		}

		// Register for notifications for each service for the requested numbers of keys per partition       
		std::vector<ResolvedServicePartitionSPtr> results;
		std::vector<AddressDetectionFailureSPtr> failures;

		// Estimate the size of the requests and set message size to a higher value
		Trace.WriteInfo("CachingTestSource", "Estimated requests size = {0}", requestSize);
		ServiceModelConfig::GetConfig().MaxMessageSize = requestSize + 128 /*buffer*/;

		int minExpectedMessageCount = 1;
		if (maxNotificationReplyEntryCount > 0)
		{
			NamingConfig::GetConfig().MaxNotificationReplyEntryCount = maxNotificationReplyEntryCount;
			minExpectedMessageCount = static_cast<int>(ceil(static_cast<double>(serviceCount * partitionCount) / static_cast<double>(maxNotificationReplyEntryCount)));
		}
		else
		{
			// Reduce the message buffer content ratio to force the gateway to send the reply in multiple messages
			ServiceModelConfig::GetConfig().MessageContentBufferRatio = 0.3;
			if (keyRequestsPerPartition == 1)
			{
				minExpectedMessageCount = 2;
			}
		}

		Trace.WriteInfo("CachingTestSource", "Expected min message count = {0}", minExpectedMessageCount);

		GetNotificationsInBatches(client, requests, ErrorCodeValue::Success, minExpectedMessageCount, results, failures);

		// Since each service has 1 partition, the result should contain one entry per service
		std::size_t expectedResultCount = static_cast<std::size_t>(serviceCount * partitionCount);
		expect(expectedResultCount == results.size()) << Common::formatString("result count: expected = {0}, actual = {1}", expectedResultCount, results.size()) << fatal;

		expect(failures.empty()) << Common::formatString("failure count: expected = 0, actual = {0}", failures.size()) << fatal;

		std::size_t estimateSize = 0;

		// check the results:
		//    - have correct name, correct number of partitions per name, correct number of replicas per rsp
		//    - and print the approximate message size
		std::map<NamingUri, std::size_t> rspPerName;
		for (std::size_t i = 0; i < results.size(); ++i)
		{
			estimateSize += results[i]->EstimateSize();
			NamingUri serviceName;
			if (!results[i]->TryGetName(serviceName))
			{
				expect(false) << "ServiceName doesn't exist" << fatal;
			}

			if (!StringUtility::Contains<std::wstring>(serviceName.ToString(), nameUriBase))
			{
				expect(false) << Common::formatString("ServiceName {0} doesn't look right", serviceName.Name.c_str()) << fatal;
			}

			auto it = rspPerName.find(serviceName);
			if (it == rspPerName.end())
			{
				rspPerName[serviceName] = 1u;
			}
			else
			{
				rspPerName[serviceName] += 1u;
			}

			std::size_t secondariesCount = results[i]->Locations.ServiceReplicaSet.SecondaryLocations.size();
			if (secondaries.size() != secondariesCount ||
				primary != results[i]->Locations.ServiceReplicaSet.PrimaryLocation)
			{
				expect(false) << "replicas are not set correctly" << fatal;
			}
		}

		Trace.WriteInfo("CachingTestSource", "PRSCount: {0}, total size: {1}. Max message size {2}", results.size(), estimateSize, ServiceModelConfig().GetConfig().MaxMessageSize);

		expect(static_cast<std::size_t>(serviceCount) == rspPerName.size()) << Common::formatString("Services notif: expected = {0}, actual = {1}", serviceCount, rspPerName.size()) << fatal;
		for (auto it = rspPerName.begin(); it != rspPerName.end(); ++it)
		{
			if (static_cast<std::size_t>(partitionCount) != it->second)
			{
				expect(false) << Common::formatString("Expected partitions received: expected = {0}, actual = {1}", partitionCount, it->second) << fatal;
			}
		}

		root_->Close();
		expect(client.Close().IsSuccess()) << fatal;
	}

}
