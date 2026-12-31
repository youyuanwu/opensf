// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TestTypes.h"
#include "ManagerTypes.h"
#include "FailoverUnitTypes.h"
#include "ApplicationTypes.h"
#include "CacheTypes.h"
#include "Reliability/LoadBalancing/PLBConfig.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace FailoverManagerUnitTest
{
    using namespace Common;
    using namespace Client;
    using namespace Reliability;
    using namespace Reliability::FailoverManagerComponent;
    using namespace Federation;

    class TestFailoverUnitCache
    {
    protected:

        TestFailoverUnitCache() { expect(MethodSetup()) << fatal; }
        bool MethodSetup();

        ~TestFailoverUnitCache() { expect(MethodCleanup()) << fatal; }
        bool MethodCleanup();

        void CreateFailoverUnitsFromService(ServiceInfoSPtr const& serviceInfo, std::vector<FailoverUnitUPtr> & failoverUnits);

        ComponentRootSPtr root_;
        FailoverManagerSPtr fm_;

        std::vector<FailoverUnitUPtr> failoverUnits_;
        std::vector<ServiceInfoSPtr> services_;
    };

    namespace TestFailoverUnitCacheSuite
    {
    struct Cases : TestFailoverUnitCache
    {
        void BasicTest();
        void VisitorTest();
    };

    void Cases::BasicTest()
    {
        FailoverUnitCache cache(*fm_, failoverUnits_, 0, *root_);

        expect(30u == cache.Count) << fatal;

        cache.ServiceLookupTable.Dispose();
    }

    void Cases::VisitorTest()
    {
        FailoverUnitCache cache(*fm_, failoverUnits_, 0, *root_);

        FailoverUnitCache::VisitorSPtr visitor = cache.CreateVisitor(true);

        std::set<FailoverUnitId> fuSet;
        while (auto failoverUnit = visitor->MoveNext())
        {
            fuSet.insert(failoverUnit->Id);
        }

        expect(30u == fuSet.size()) << fatal;

        cache.ServiceLookupTable.Dispose();
    }

    static const boost::ut::suite<"TestFailoverUnitCacheSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestFailoverUnitCacheSuite/BasicTest"_test = [] { Cases().BasicTest(); };
        "TestFailoverUnitCacheSuite/VisitorTest"_test = [] { Cases().VisitorTest(); };
    };
    }

    void TestFailoverUnitCache::CreateFailoverUnitsFromService(ServiceInfoSPtr const& serviceInfo, std::vector<FailoverUnitUPtr> & failoverUnits)
    {
        for (int i=0; i < 10; i++)
        {
            // TODO: create a helper class for creating failover units in dev code
            ConsistencyUnitDescription consistencyUnitDescription;
            FailoverUnitId failoverUnitId(consistencyUnitDescription.ConsistencyUnitId.Guid);
            auto failoverUnit = new FailoverUnit(failoverUnitId, consistencyUnitDescription, true, true, serviceInfo->Name, serviceInfo);
            failoverUnit->PostUpdate(DateTime::Now());
            failoverUnit->PostCommit(failoverUnit->OperationLSN + 1);
            failoverUnits.push_back(FailoverUnitUPtr(failoverUnit));
        }
    }

    bool TestFailoverUnitCache::MethodSetup()
    {
        FailoverConfig::Test_Reset();
        FailoverConfig & config = FailoverConfig::GetConfig();
        config.IsTestMode = true;
        config.DummyPLBEnabled = true;
        
        LoadBalancingComponent::PLBConfig::Test_Reset();
        auto & config_plb = Reliability::LoadBalancingComponent::PLBConfig::GetConfig();
        config_plb.IsTestMode = true;
        config_plb.DummyPLBEnabled=true;
        config_plb.PLBRefreshInterval = (TimeSpan::MaxValue); //set so that PLB won't spawn threads to balance empty data structures in functional tests
        config_plb.ProcessPendingUpdatesInterval = (TimeSpan::MaxValue);//set so that PLB won't spawn threads to balance empty data structures in functional tests

        root_ = std::make_shared<ComponentRoot>();
        fm_ = TestHelper::CreateFauxFM(*root_);

        std::wstring placementConstraints = L"";
        int scaleoutCount = 0;

        ServiceModel::ApplicationIdentifier appId;
        ServiceModel::ApplicationIdentifier::FromString(L"TestApp_App0", appId);
        ApplicationInfoSPtr applicationInfo = std::make_shared<ApplicationInfo>(appId, NamingUri(L"fabric:/TestApp"), 1);
        ApplicationEntrySPtr applicationEntry = std::make_shared<CacheEntry<ApplicationInfo>>(std::move(applicationInfo));
        for (int i = 1; i <= 3; ++i)
        {
            std::wstring serviceName = L"App" + StringUtility::ToWString<int>(i);
            std::wstring serviceTypeName = L"Type" + StringUtility::ToWString<int>(i);
            ServiceModel::ServiceTypeIdentifier typeId(ServiceModel::ServicePackageIdentifier(appId, L"TestPackage"), serviceTypeName);

            auto serviceType = std::make_shared<ServiceType>(typeId, applicationEntry);
            auto serviceInfo = std::make_unique<ServiceInfo>(
                ServiceDescription(serviceName, 0, 0, 10, 3, 2, true, true, TimeSpan::FromSeconds(60.0), TimeSpan::MaxValue, TimeSpan::FromSeconds(300.0), typeId, std::vector<ServiceCorrelationDescription>(), placementConstraints, scaleoutCount, std::vector<ServiceLoadMetricDescription>(), 0, std::vector<std::byte>()),
                serviceType,
                FABRIC_INVALID_SEQUENCE_NUMBER,
                false);

            services_.push_back(std::move(serviceInfo));
        }

        for (ServiceInfoSPtr const& service : services_)
        {
            CreateFailoverUnitsFromService(service, failoverUnits_);
        }

        return true;
    }

    bool TestFailoverUnitCache::MethodCleanup()
    {
        failoverUnits_.clear();
        services_.clear();
        FailoverConfig::Test_Reset();

        return true;
    }

}
