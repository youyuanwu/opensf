// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Config.h"
#include <cstdint>
#include "TestTypes.h"
#include "TestStoreTypes.h"
#include "ManagerTypes.h"
#include "FailoverUnitTypes.h"
#include "ApplicationTypes.h"
#include "Common/Directory.h"
#include "Common/Environment.h"
#include "Common/Path.h"
#include "InBuildFailoverUnit.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FailoverManagerUnitTest
{
    using namespace Common;
    using namespace Federation;
    using namespace Reliability;
    using namespace Reliability::FailoverManagerComponent;

    class FailoverManagerStoreTest
    {
    protected:
        FailoverManagerStoreTest() { expect(TestSetup(testStoreType)) << fatal; }
    
        ~FailoverManagerStoreTest() { expect(TestCleanup()) << fatal; }
        bool TestCleanup();

        static std::wstring const testStoreType;

    public:
        static std::wstring const FMStoreDirectoryPrefix;
        static std::wstring const FMStoreFilenamePrefix;
        static std::wstring const FMStoreFileExtension;
        bool TestSetup(std::wstring storetype);
        void BasicFailoverManagerStoreTest(const std::wstring StoreType);
        std::shared_ptr<FailoverManagerStore> InitializeStore(
            std::wstring ownerId,
            bool shouldPass,
            bool existingStore,
            Common::Guid const & partitionId,
            ::FABRIC_REPLICA_ID replicaId,
            Common::ComponentRoot const & root,
            const std::wstring storeType);

        FailoverUnitUPtr CreateFailoverUnit(
            ConsistencyUnitDescription const& consistencyUnitDescription,
            ServiceInfoSPtr & serviceInfo,
            NodeInfoSPtr & node);

        ServiceInfoSPtr CreateServiceInfo(std::wstring name, ServiceTypeSPtr const& serviceType);

        NodeInfoSPtr CreateNodeInfo(std::int64_t low);
    };

#if !defined(PLATFORM_UNIX)
    namespace FailoverManagerStoreTestSuite
    {
    struct Cases : FailoverManagerStoreTest
    {
        void BasicFailoverManagerStoreTestCase();
    };

    void Cases::BasicFailoverManagerStoreTestCase()
    {
        BasicFailoverManagerStoreTest(testStoreType);
    }

    static const boost::ut::suite<"FailoverManagerStoreTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "FailoverManagerStoreTestSuite/BasicFailoverManagerStoreTestCase"_test = [] { Cases().BasicFailoverManagerStoreTestCase(); };
    };
    }
#endif

    std::wstring const FailoverManagerStoreTest::testStoreType(L"ESENT");
    std::wstring const FailoverManagerStoreTest::FMStoreDirectoryPrefix(L"FMStoreTestFiles");
    std::wstring const FailoverManagerStoreTest::FMStoreFilenamePrefix(L"FMStore");
    std::wstring const FailoverManagerStoreTest::FMStoreFileExtension(L"edb");

    std::wstring GetEseDirectory()
    {
        std::wstring directory;
        StringWriter writer(directory);
        writer.Write(FailoverManagerStoreTest::FMStoreDirectoryPrefix);
        writer.Write(L"\\");

        std::wstring rootPath;
        Environment::GetEnvironmentVariable(
            std::wstring(L"TEMP"),
            rootPath,
            Environment::GetExecutablePath());

        return Path::Combine(rootPath, directory);
    }

    std::wstring GetEseFilename()
    {
        std::wstring filename;
        StringWriter writer(filename);

        writer.Write(FailoverManagerStoreTest::FMStoreFilenamePrefix);
        writer.Write(L".");
        writer.Write(FailoverManagerStoreTest::FMStoreFileExtension);

        return filename;
    }

    void DeleteStoreFiles()
    {
        std::wstring directory = GetEseDirectory();

        if (Directory::Exists(directory))
        {
            int retryCount = 10;
            ErrorCode error = Directory::Delete(directory, true);
            while (!error.IsSuccess() && retryCount > 0)
            {
                Trace.WriteWarning(TestConstants::TestSource, "Unable to delete store directory {0} due to error {1}. Retrying...", directory, error);
                std::this_thread::sleep_for(std::chrono::seconds(1));
                error = Directory::Delete(directory, true);
                retryCount--;
            }

            ASSERT_IFNOT(error.IsSuccess(), "Unable to delete store directory {0} due to error {1}", directory, error);
        }
    }

    FailoverUnitUPtr FailoverManagerStoreTest::CreateFailoverUnit(
        ConsistencyUnitDescription const& consistencyUnitDescription,
        ServiceInfoSPtr & serviceInfo,
        NodeInfoSPtr & node)
    {
        auto failoverUnit = new FailoverUnit(
            FailoverUnitId(consistencyUnitDescription.ConsistencyUnitId.Guid),
            consistencyUnitDescription,
            true,
            true,
            serviceInfo->Name,
            serviceInfo);

        FailoverUnitUPtr failoverUnitPtr = FailoverUnitUPtr(failoverUnit);
        failoverUnitPtr->CreateReplica(NodeInfoSPtr(node));
        return failoverUnitPtr;
    }

    ServiceInfoSPtr FailoverManagerStoreTest::CreateServiceInfo(std::wstring name, ServiceTypeSPtr const& serviceType)
    {
        std::wstring placementConstraints = L"";
        int scaleoutCount = 0;
        return std::make_shared<ServiceInfo>(
            ServiceDescription(name, 0, 0, 10, 3, 2, true, true, TimeSpan::FromSeconds(60.0), TimeSpan::MaxValue, TimeSpan::FromSeconds(300.0), serviceType->Type, std::vector<ServiceCorrelationDescription>(), placementConstraints, scaleoutCount, std::vector<ServiceLoadMetricDescription>(), 0, std::vector<std::byte>()),
            serviceType,
            FABRIC_INVALID_SEQUENCE_NUMBER,
            false);
    }

    NodeInfoSPtr FailoverManagerStoreTest::CreateNodeInfo(std::int64_t low)
    {
        NodeId nodeId(LargeInteger(0, low));
        NodeInstance nodeInstance(nodeId, 0);
        Common::FabricVersionInstance versionInstance;
        std::wstring defaultNodeUpgradeDomainId;
        std::vector<Common::Uri> defaultNodeFaultDomainIds;
        std::map<std::wstring, std::wstring> defaultNodeProperties;
        std::map<std::wstring, unsigned int> defaultCapacityRatios;
        std::map<std::wstring, unsigned int> defaultCapacities;
        std::wstring defaultNodeName;
        std::wstring defaultNodeType;
        std::wstring defaultIpAddressOrFQDN;
        ULONG defaultClientConnectionPort = 0;

        NodeDescription nodeDescription(
            versionInstance,
            defaultNodeUpgradeDomainId,
            defaultNodeFaultDomainIds,
            defaultNodeProperties,
            defaultCapacityRatios,
            defaultCapacities,
            defaultNodeName,
            defaultNodeType,
            defaultIpAddressOrFQDN,
            defaultClientConnectionPort,
            0);

        return std::make_shared<NodeInfo>(nodeInstance, std::move(nodeDescription), true);
    }

    bool FailoverManagerStoreTest::TestSetup(std::wstring storeType)
    {
        FailoverConfig::GetConfig().Test_Reset();

        if (storeType == L"ESENT")
        {
            DeleteStoreFiles();
            Directory::Create(GetEseDirectory());
        }

        return true;
    }

    bool FailoverManagerStoreTest::TestCleanup()
    {
        return true;
    }
    std::shared_ptr<FailoverManagerStore> FailoverManagerStoreTest::InitializeStore(
        std::wstring ownerId,
        bool shouldPass,
        bool existingStore,
        Common::Guid const & partitionId,
        ::FABRIC_REPLICA_ID replicaId,
        Common::ComponentRoot const & root,
        const std::wstring storeType)
    {
        (void)ownerId;
        (void)shouldPass;


        if (storeType == L"ESENT")
        {
            auto replicatedStore = Store::KeyValueStoreReplica::CreateForUnitTests(
                partitionId,
                replicaId,
                Store::EseLocalStoreSettings(GetEseFilename(), GetEseDirectory()),
                root);
            ErrorCode error = replicatedStore->InitializeLocalStoreForUnittests(existingStore);

            std::shared_ptr<FailoverManagerStore> store = std::make_shared<FailoverManagerStore>(std::move(replicatedStore));

            if (shouldPass)
            {
                expect(ErrorCodeValue::Success == error.ReadValue()) << "store.Open did not return success" << fatal;
                return store;
            }
            else
            {
                expect(ErrorCodeValue::Success != error.ReadValue()) << "store.Open returned success" << fatal;
                return nullptr;
            }
        }

        Common::Assert::CodingError("StoreType not found in properties");
    }
    void FailoverManagerStoreTest::BasicFailoverManagerStoreTest(const std::wstring storeType)
    {
        Config cfg;

        std::wstring ownerId = L"TestOwner1";
        std::shared_ptr<ComponentRoot> componentRoot = std::make_shared<ComponentRoot>();
        Common::Guid partitionId = Guid::NewGuid();
        ::FABRIC_REPLICA_ID replicaId = 0;
        std::shared_ptr<FailoverManagerStore> storeSPtr = InitializeStore(ownerId, true, false, partitionId, replicaId, *componentRoot, storeType);
        std::vector<FailoverUnitUPtr> failoverUnits;
        std::vector<ServiceTypeSPtr> serviceTypes;
        std::vector<ServiceInfoSPtr> serviceInfos;
        std::vector<NodeInfoSPtr> nodes;

        std::int64_t commitDuration;

        //Verify FM store is empty
        expect(ErrorCodeValue::Success == (storeSPtr->LoadAll(serviceTypes)).ReadValue()) << "GetAllServiceTypes did not return success" << fatal;
        expect(ErrorCodeValue::Success == (storeSPtr->LoadAll(serviceInfos)).ReadValue()) << "GetAllServiceInfos did not return success" << fatal;
        expect(ErrorCodeValue::Success == (storeSPtr->LoadAll(failoverUnits)).ReadValue()) << "GetAllFailoverUnits did not return success" << fatal;
        expect(ErrorCodeValue::Success == (storeSPtr->LoadAll(nodes)).ReadValue()) << "GetNodes did not return success" << fatal;

        expect(0u == failoverUnits.size()) << "GetAllFailoverUnits did not return empty FailoverUnit vector" << fatal;
        expect(0u == serviceTypes.size()) << "GetAllServiceTypes did not return empty ServiceType vector" << fatal;
        expect(0u == serviceInfos.size()) << "GetAllServiceInfos did not return empty service info vector" << fatal;
        expect(0u == nodes.size()) << "GetNodes did not return empty vector" << fatal;

        //Add items
        ServiceModel::ApplicationIdentifier appId;
        ServiceModel::ApplicationIdentifier::FromString(L"TestApp_App0", appId);
        ApplicationInfoSPtr applicationInfo = std::make_shared<ApplicationInfo>(appId, NamingUri(L"fabric:/TestApp"), 1);
        ApplicationEntrySPtr applicationEntry = std::make_shared<CacheEntry<ApplicationInfo>>(std::move(applicationInfo));
        ServiceTypeSPtr serviceType = std::make_shared<ServiceType>(ServiceModel::ServiceTypeIdentifier(ServiceModel::ServicePackageIdentifier(appId, L"TestPackage"), L"TestServiceType"), applicationEntry);
        ServiceInfoSPtr serviceInfo = CreateServiceInfo(L"TestService", serviceType);
        NodeInfoSPtr nodeInfo = CreateNodeInfo(100);
        FailoverUnitUPtr failoverunit = CreateFailoverUnit(ConsistencyUnitDescription(), serviceInfo, nodeInfo);

        expect(ErrorCodeValue::Success == (storeSPtr->UpdateData(*serviceType, commitDuration)).ReadValue()) << "UpdateServiceType did not return success" << fatal;
        expect(ErrorCodeValue::Success == (storeSPtr->UpdateData(*serviceInfo, commitDuration)).ReadValue()) << "UpdateServiceInfo did not return success" << fatal;
        expect(ErrorCodeValue::Success == (storeSPtr->UpdateData(*failoverunit, commitDuration)).ReadValue()) << "UpdateFailoverUnit did not return success" << fatal;
        expect(ErrorCodeValue::Success == (storeSPtr->UpdateData(*nodeInfo, commitDuration)).ReadValue()) << "UpdateNode did not return success" << fatal;

        //Read back items
        expect(ErrorCodeValue::Success == (storeSPtr->LoadAll(serviceTypes)).ReadValue()) << "GetAllServiceTypes did not return success" << fatal;
        expect(ErrorCodeValue::Success == (storeSPtr->LoadAll(serviceInfos)).ReadValue()) << "GetAllServiceInfos did not return success" << fatal;
        expect(ErrorCodeValue::Success == (storeSPtr->LoadAll(failoverUnits)).ReadValue()) << "GetAllFailoverUnits did not return success" << fatal;
        expect(ErrorCodeValue::Success == (storeSPtr->LoadAll(nodes)).ReadValue()) << "GetNodes did not return success" << fatal;

        expect(1u == failoverUnits.size()) << "GetAllFailoverUnits did not return 1 FailoverUnit" << fatal;
        expect(1u == failoverUnits[0]->UpReplicaCount) << "FailoverUnit doesn't have 1 replica" << fatal;
        expect(1u == serviceTypes.size()) << "GetAllServiceTypes did not return 1 ServiceType" << fatal;
        expect(1u == serviceInfos.size()) << "GetAllServiceInfos did not return 1 service info" << fatal;
        expect(1u == nodes.size()) << "GetNodes did not return 1 node" << fatal;

        // update the service info and node info which is required for verify consistency
        serviceInfos[0] = std::make_shared<ServiceInfo>(serviceInfos[0]->ServiceDescription, serviceTypes[0], FABRIC_INVALID_SEQUENCE_NUMBER, false);
        failoverUnits[0]->ServiceInfoObj = serviceInfos[0];
        failoverUnits[0]->ForEachReplica([&](Replica & replica)
        {
            replica.NodeInfoObj = nodes[0];
        });
        failoverUnits[0]->VerifyConsistency();

        //Delete FailoverUnit
        failoverunit->PersistenceState = PersistenceState::ToBeDeleted;
        FailoverUnitUPtr deletedFailoverunit;
        expect(ErrorCodeValue::Success == (storeSPtr->UpdateData(*failoverunit, commitDuration)).ReadValue()) << "UpdateFailoverUnit did not return success" << fatal;
        expect(ErrorCodeValue::FMFailoverUnitNotFound == (storeSPtr->GetFailoverUnit(failoverunit->Id, deletedFailoverunit)).ReadValue()) << "GetFailoverUnit did not return FailoverUnitNotFound" << fatal;

        //Create new store
        std::wstring newOwnerId = L"TestOwner2";

        Store::StoreConfig::GetConfig().OpenDatabaseRetryCount = 1;
        
        //After reset the new store create should succeed
        storeSPtr->Dispose(true /* isStoreCloseNeeded */);
        storeSPtr.reset();
        auto newStoreSPtr = InitializeStore(newOwnerId, true, true, partitionId, replicaId, *componentRoot, storeType);

        //New store should work just fine
        failoverunit->PersistenceState = PersistenceState::ToBeInserted;
        expect(ErrorCodeValue::Success == (newStoreSPtr->UpdateData(*failoverunit, commitDuration)).ReadValue()) << "UpdateFailoverUnit did not return success" << fatal;

        failoverUnits.clear();
        serviceInfos.clear();
        nodes.clear();

        expect(ErrorCodeValue::Success == (newStoreSPtr->LoadAll(serviceInfos)).ReadValue()) << "GetAllServiceInfos did not return success" << fatal;
        expect(ErrorCodeValue::Success == (newStoreSPtr->LoadAll(failoverUnits)).ReadValue()) << "GetAllFailoverUnits did not return success" << fatal;
        expect(ErrorCodeValue::Success == (newStoreSPtr->LoadAll(nodes)).ReadValue()) << "GetNodes did not return success" << fatal;

        expect(1u == failoverUnits.size()) << "GetAllFailoverUnits did not return empty FailoverUnit vector" << fatal;
        expect(1u == serviceInfos.size()) << "GetAllFailoverUnits did not return empty service info vector" << fatal;
        expect(1u == nodes.size()) << "GetNodes did not return empty vector" << fatal;

        //Now dispose the new store
        newStoreSPtr->Dispose(true /* isStoreCloseNeeded */);

        expect(ErrorCodeValue::FMStoreNotUsable == (newStoreSPtr->LoadAll(serviceInfos)).ReadValue()) << "GetAllServiceInfos did not return FailoverManagerStoreDisposed" << fatal;
        expect(ErrorCodeValue::FMStoreNotUsable == (newStoreSPtr->LoadAll(failoverUnits)).ReadValue()) << "GetAllFailoverUnits did not return FailoverManagerStoreDisposed" << fatal;
        expect(ErrorCodeValue::FMStoreNotUsable == (newStoreSPtr->LoadAll(nodes)).ReadValue()) << "GetNodes did not return FailoverManagerStoreDisposed" << fatal;

        expect(ErrorCodeValue::FMStoreNotUsable == (newStoreSPtr->UpdateData(*serviceInfo, commitDuration)).ReadValue()) << "UpdateServiceInfo did not return FailoverManagerStoreDisposed" << fatal;
        expect(ErrorCodeValue::FMStoreNotUsable == (newStoreSPtr->UpdateData(*failoverunit, commitDuration)).ReadValue()) << "UpdateFailoverUnit did not return FailoverManagerStoreDisposed" << fatal;
        expect(ErrorCodeValue::FMStoreNotUsable == (newStoreSPtr->UpdateData(*nodeInfo, commitDuration)).ReadValue()) << "UpdateNode did not return FailoverManagerStoreDisposed" << fatal;
    }
}
