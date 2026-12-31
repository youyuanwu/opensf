// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>
#include "TestFM.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace PlacementAndLoadBalancingUnitTest
{
    using namespace Common;
    using namespace Reliability::LoadBalancingComponent;
    using namespace Federation;

    class TestServiceDomain
    {
    protected:
        TestServiceDomain() {
            expect(ClassSetup()) << fatal;
            expect(TestSetup()) << fatal;
        }

        ~TestServiceDomain()
        {
            expect(ClassCleanup()) << fatal;
        }

        bool ClassSetup();
        bool ClassCleanup();
        bool TestSetup();

        std::shared_ptr<TestFM> fm_;
        void VerifyApplicationSumLoad(std::wstring const& appName, std::wstring const& metricName, std::int64_t expectedLoad, std::int64_t size);
    };

    namespace TestServiceDomainSuite
    {
    struct Cases : TestServiceDomain
    {
        void BasicTest();
        void DomainMergeTest();
        void AddSameServiceLaterTest();
        void AffinitizedServiceTest1();
        void AffinitizedServiceTest2();
        void AffinitizedServiceTest3();
        void AffinitizedServiceTest4();
        void AffinitizedServiceTest5();
        void AffinityChainDetectionTest();
        void InsufficientResourceDetectionTest();
        void UpdateServiceDynamicAffinityTest1();
        void UpdateServiceDynamicAffinityTest2();
        void UpdateServiceDynamicMetricTest1();
        void UpdateServiceDynamicMetricTest2();
        void ApplicationGroupTest1();
        void ApplicationGroupTest2();
        void ApplicationGroupTest3();
        void ApplicationGroupTest4();
        void ApplicationMinNodeCapacityReservationTest1();
        void AppGroupAndAffinityMetricConnectionTest();
        void BasicRandomMetricConnectionTest();
        void AdvancedRandomMetricConnectionTest();
        void ApplicationLoadTestAssertMergeDomainWithMetricsAndApplication();
        void ApplicationLoadTestAssertMergeDomainWithAffinity();
        void ApplicationLoadTestAssertMergeSplitDomain();
        void ApplicationLoadTestAssertMergeSplitDomainApplicationResevation();
        void ApplicationLoadTestAssertMergeSplitDomainApplicationResevation2();
        void MergeDomainsWithoutAppGroups();
        void MergeDomainsWithoutAppGroupsWithAffinityAndMetric();
        void MergeSplitDomainsCheckAppLoad();
        void AppChangesDomainWithRemovingMetricsWithoutServices();
        void AppChangesDomainWithRemovingMetrics();
    };

    void Cases::BasicTest()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;

        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService4", L"TestType", true));

        expect(1u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::DomainMergeTest()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);

        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService1", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0,Metric2/1.0/0/0")));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService2", L"TestType", true, CreateMetrics(L"Metric3/1.0/0/0,Metric4/1.0/0/0")));

        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService3", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0,Metric4/1.0/0/0")));

        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.DeleteService(L"TestService3");
        //after delete, TestService1 and TestService2 will split
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.DeleteService(L"TestService2");
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.DeleteService(L"TestService1");
        expect(0u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService4", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0")));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService5", L"TestType", true, CreateMetrics(L"Metric2/1.0/0/0")));
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService6", L"TestType", true, CreateMetrics(L"Metric3/1.0/0/0")));
        expect(3u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService7", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0,Metric2/1.0/0/0,Metric3/1.0/0/0,Metric4/1.0/0/0")));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        //test split after deletion
        plb.DeleteService(L"TestService7");
        expect(3u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService8", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0,Metric2/1.0/0/0")));
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.DeleteService(L"TestService8");
        expect(3u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::AddSameServiceLaterTest()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;

        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService1", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0,Metric2/1.0/0/0")));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService2", L"TestType", true, CreateMetrics(L"Metric2/1.0/0/0,Metric3/1.0/0/0")));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService3", L"TestType", true, CreateMetrics(L"Metric3/1.0/0/0,Metric4/1.0/0/0")));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.DeleteService(L"TestService2");
        plb.DeleteService(L"TestService1");
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService1", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0,Metric2/1.0/0/0")));
        expect(2u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::AffinitizedServiceTest1()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::vector<ServiceMetric> metrics1 = CreateMetrics(L"Metric1/1.0/0/0");
        std::vector<ServiceMetric> metrics2 = CreateMetrics(L"Metric2/1.0/0/0");

        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestServiceN", std::vector<ServiceMetric>(metrics1)));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService2", L"TestType", true, std::vector<ServiceMetric>(metrics1)));
        plb.DeleteService(L"TestService1");
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestServiceN", L"TestType", true, std::vector<ServiceMetric>(metrics2)));
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestServiceN", std::vector<ServiceMetric>(metrics1)));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.DeleteService(L"TestServiceN");

        ServiceDomain::DomainId remainingDomainName = plb.GetServiceDomains().begin()->domainId_;

        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService3", L"TestType", true, L"TestServiceN", std::vector<ServiceMetric>(metrics1)));
        plb.DeleteService(L"TestService1");
        plb.DeleteService(L"TestService3");
        plb.DeleteService(L"TestService2");

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestServiceN", L"TestType", true, std::vector<ServiceMetric>(metrics2)));
        expect(1u == plb.GetServiceDomains().size()) << fatal;
        expect(remainingDomainName != plb.GetServiceDomains().begin()->domainId_) << fatal;
    }

    void Cases::AffinitizedServiceTest2()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestServiceN", CreateMetrics(L"Metric2/1.0/0/0")));
        // results in a merge of the two domains
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0,Metric2/1.0/0/0")));

        plb.UpdateService(CreateServiceDescription(L"TestServiceN", L"TestType", true, CreateMetrics(L"Metric3/1.0/0/0")));
        expect(1u == plb.GetServiceDomains().size()) << fatal;
        expect(4u == plb.GetServiceDomains().begin()->services_.size()) << fatal;
    }

    void Cases::AffinitizedServiceTest3()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestServiceN", CreateMetrics(L"Metric1/1.0/0/0")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestServiceN", CreateMetrics(L"Metric2/1.0/0/0")));
        plb.UpdateService(CreateServiceDescription(L"TestServiceN", L"TestType", true, CreateMetrics(L"Metric3/1.0/0/0")));

        expect(1u == plb.GetServiceDomains().size()) << fatal;
        expect(3u == plb.GetServiceDomains().begin()->services_.size()) << fatal;
    }

    void Cases::AffinitizedServiceTest4()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0")));
        // results in a merge of the two domains
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService1", CreateMetrics(L"Metric2/1.0/0/0")));
        expect(1u == plb.GetServiceDomains().size()) << fatal;
        //affinity removal should split services
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"Metric2/1.0/0/0")));
        expect(2u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::AffinitizedServiceTest5()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0")));
        // results in a merge of the two domains
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService1", CreateMetrics(L"Metric2/1.0/0/0")));
        //affinity removal should split services
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true, CreateMetrics(L"Metric1/1.0/0/0")));
        plb.UpdateService(CreateServiceDescription(L"TestService4", L"TestType", true, CreateMetrics(L"Metric2/1.0/0/0")));
        expect(1u == plb.GetServiceDomains().size()) << fatal;
        //this should split off testservice3 from the domain...
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"Metric3/1.0/0/0")));
        expect(2u == plb.GetServiceDomains().size()) << fatal;
        //this should split off testservice4 from the domain...
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService1", CreateMetrics(L"Metric4/1.0/0/0")));
        expect(3u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::AffinityChainDetectionTest()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::vector<ServiceMetric> metrics1 = CreateMetrics(L"Metric1/1.0/0/0");
        std::vector<ServiceMetric> metrics2 = CreateMetrics(L"Metric2/1.0/0/0");
        std::vector<ServiceMetric> metrics3 = CreateMetrics(L"Metric3/1.0/0/0");

        expect(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService2", std::vector<ServiceMetric>(metrics1))).IsSuccess()) << fatal;
        expect(!(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService1", std::vector<ServiceMetric>(metrics2))).IsSuccess())) << fatal;
        expect(!(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService3", std::vector<ServiceMetric>(metrics2))).IsSuccess())) << fatal;

        expect(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService3", L"TestType", true, L"TestServiceN", std::vector<ServiceMetric>(metrics3))).IsSuccess()) << fatal;
        expect(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService4", L"TestType", true, L"TestServiceN", std::vector<ServiceMetric>(metrics1))).IsSuccess()) << fatal;

        expect(!(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService5", L"TestType", true, L"TestService3", std::vector<ServiceMetric>(metrics2))).IsSuccess())) << fatal;
        expect(!(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService5", L"TestType", true, L"TestService4", std::vector<ServiceMetric>(metrics2))).IsSuccess())) << fatal;

        expect(plb.UpdateService(CreateServiceDescription(L"TestServiceN", L"TestType", true, std::vector<ServiceMetric>(metrics2))).IsSuccess()) << fatal;
        expect(!(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService5", L"TestType", true, L"TestService3", std::vector<ServiceMetric>(metrics2))).IsSuccess())) << fatal;
        expect(!(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService5", L"TestType", true, L"TestService4", std::vector<ServiceMetric>(metrics2))).IsSuccess())) << fatal;

        auto domains = plb.GetServiceDomains();
        expect(1u == domains.size()) << fatal;
        expect(4u == domains.begin()->services_.size()) << fatal;
    }

    void Cases::InsufficientResourceDetectionTest()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 2; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"Metric1/10, Metric2/10, Metric3/10"));
        }
        // node2 doesn't have Metric3 capacity defined
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"Metric1/10, Metric2/10"));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        expect(plb.UpdateService(CreateServiceDescriptionWithPartitionAndReplicaCount(L"TestService1", L"TestType", true, 1, 3, CreateMetrics(L"Metric1/1.0/5/5"))).IsSuccess()) << fatal;
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::map<Guid, FailoverUnitMovement> const& actions = fm_->MoveActions;
        expect(0u == actions.size()) << fatal;
        fm_->Clear();

        // stateful
        expect(!(plb.UpdateService(CreateServiceDescriptionWithPartitionAndReplicaCount(L"TestService2", L"TestType", true, 1, 3, CreateMetrics(L"Metric1/1.0/6/6"))).IsSuccess())) << fatal;
        // stateless should also be rejected
        expect(!(plb.UpdateService(CreateServiceDescriptionWithPartitionAndReplicaCount(L"TestService3", L"TestType", false, 1, 3, CreateMetrics(L"Metric1/1.0/6/6"))).IsSuccess())) << fatal;
        // No metric2 load yet
        expect(plb.UpdateService(CreateServiceDescriptionWithPartitionAndReplicaCount(L"TestService4", L"TestType", true, 1, 3, CreateMetrics(L"Metric2/1.0/6/6"))).IsSuccess()) << fatal;
        // Node3 doesn't have capacity for Metrics3
        expect(plb.UpdateService(CreateServiceDescriptionWithPartitionAndReplicaCount(L"TestService5", L"TestType", true, 1, 3, CreateMetrics(L"Metric3/1.0/11/11"))).IsSuccess()) << fatal;

    }

    void Cases::UpdateServiceDynamicAffinityTest1()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::vector<ServiceMetric> metrics1 = CreateMetrics(L"Metric1/1.0/0/0");
        std::vector<ServiceMetric> metrics2 = CreateMetrics(L"Metric2/1.0/0/0");
        std::vector<ServiceMetric> metrics3 = CreateMetrics(L"Metric3/1.0/0/0");

        // s1 -> s2
        expect(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService2", std::vector<ServiceMetric>(metrics1))).IsSuccess()) << fatal;
        expect(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"", std::vector<ServiceMetric>(metrics2))).IsSuccess()) << fatal;
        // DO not update with chain
        expect(!(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService1", std::vector<ServiceMetric>(metrics2))).IsSuccess())) << fatal;

        // Do not allow chain when doing affinity dynamic update
        expect(plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true, std::vector<ServiceMetric>(metrics3))).IsSuccess()) << fatal;
        // s2->s3, (s1->s2 existing)
        expect(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService3", std::vector<ServiceMetric>(metrics2))).IsSuccess()) << fatal;
        // s3->s1 causing s3->s1->s2->s3 chain, so not allowed
        expect(!(plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService3", L"TestType", true, L"TestService1", std::vector<ServiceMetric>(metrics3))).IsSuccess())) << fatal;
    }

    void Cases::UpdateServiceDynamicAffinityTest2()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::vector<ServiceMetric> metrics1 = CreateMetrics(L"Metric1/1.0/0/0");
        std::vector<ServiceMetric> metrics2 = CreateMetrics(L"Metric2/1.0/0/0");
        std::vector<ServiceMetric> metrics3 = CreateMetrics(L"Metric3/1.0/0/0");

        plb.UpdateService(CreateServiceDescriptionWithAffinityWithEmptyApplication(L"UpdateServiceDynamicAffinityTest2TestService1", L"TestType", true, L"UpdateServiceDynamicAffinityTest2TestService2", std::vector<ServiceMetric>(metrics1)));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"UpdateServiceDynamicAffinityTest2TestService2", L"TestType", true, std::vector<ServiceMetric>(metrics2)));
        expect(1u == plb.GetServiceDomains().size()) << fatal;
        // Update existing service by changing its affinitized service to nothing
        plb.UpdateService(CreateServiceDescriptionWithAffinityWithEmptyApplication(L"UpdateServiceDynamicAffinityTest2TestService1", L"TestType", true, L"", std::vector<ServiceMetric>(metrics1)));
        // Service Domain split after updating affinity
        expect(2u == plb.GetServiceDomains().size()) << fatal;
        // Change it back, domain should merge
        plb.UpdateService(CreateServiceDescriptionWithAffinityWithEmptyApplication(L"UpdateServiceDynamicAffinityTest2TestService1", L"TestType", true, L"UpdateServiceDynamicAffinityTest2TestService2", std::vector<ServiceMetric>(metrics1)));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        // Add a new service that affinitized some unknown service
        plb.UpdateService(CreateServiceDescriptionWithAffinityWithEmptyApplication(L"UpdateServiceDynamicAffinityTest2TestService3", L"TestType", true, L"Foo", std::vector<ServiceMetric>(metrics3)));
        expect(2u == plb.GetServiceDomains().size()) << fatal;
        // Update affinity, all 3 services will be in 1 domain
        plb.UpdateService(CreateServiceDescriptionWithAffinityWithEmptyApplication(L"UpdateServiceDynamicAffinityTest2TestService3", L"TestType", true, L"UpdateServiceDynamicAffinityTest2TestService2", std::vector<ServiceMetric>(metrics3)));
        expect(1u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::UpdateServiceDynamicMetricTest1()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::vector<ServiceMetric> metrics1 = CreateMetrics(L"Metric1/1.0/0/0");
        std::vector<ServiceMetric> metrics2 = CreateMetrics(L"Metric2/1.0/0/0");
        std::vector<ServiceMetric> metrics3 = CreateMetrics(L"Metric3/1.0/0/0");
        std::vector<ServiceMetric> metrics12 = CreateMetrics(L"Metric1/1.0/0/0,Metric2/1.0/0/0");

        // Each service begin with their own metric, so total # of service domains should be 2
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService1", L"TestType", true, std::vector<ServiceMetric>(metrics1)));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService2", L"TestType", true, std::vector<ServiceMetric>(metrics2)));
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        // Update service 1 to use metric2 and the service domain will be merged
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService1", L"TestType", true, std::vector<ServiceMetric>(metrics2)));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        // Change it back, domain should split
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService1", L"TestType", true, std::vector<ServiceMetric>(metrics1)));
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        // Add a new service3 with metric3. 3 service domains
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService3", L"TestType", true, std::vector<ServiceMetric>(metrics3)));
        expect(3u == plb.GetServiceDomains().size()) << fatal;
        // Update service3 have metrics1 and metrics2. 3 services will be in one service domain
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(L"TestService3", L"TestType", true, std::vector<ServiceMetric>(metrics12)));
        expect(1u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::UpdateServiceDynamicMetricTest2()
    {
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::vector<ServiceMetric> metrics1 = CreateMetrics(L"__MetricA__/1.0/1/0,__MetricB__/0.3/1/1");
        std::vector<ServiceMetric> metrics2 = CreateMetrics(L"__MetricC__/1.0/1/0,__MetricD__/0.3/1/1");

        plb.UpdateService(CreateServiceDescription(L"UpdateServiceDynamicMetricTest2_TestService1", L"TestType", true, std::vector<ServiceMetric>(metrics1)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"UpdateServiceDynamicMetricTest2_TestService2", L"TestType", false, L"UpdateServiceDynamicMetricTest2_TestService1", std::vector<ServiceMetric>(metrics2)));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"UpdateServiceDynamicMetricTest2_TestService1"), 0, CreateReplicas(L""), 4));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"UpdateServiceDynamicMetricTest2_TestService2"), 0, CreateReplicas(L""), 3));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(7u == actionList.size()) << fatal;

        plb.UpdateService(CreateServiceDescription(L"UpdateServiceDynamicMetricTest2_TestService1", L"TestType", true, std::vector<ServiceMetric>(metrics2)));

        expect(1u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::ApplicationGroupTest1()
    {
        std::wstring testName = L"ApplicationGroupTest1";

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);

        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        std::wstring serviceWithScaleoutCount1 = wformatString("{0}{1}ScaleoutCount", testName, L"1");
        std::wstring serviceWithScaleoutCount2 = wformatString("{0}{1}ScaleoutCount", testName, L"2");

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount1, testType, appName1, true, CreateMetrics(L"MyMetric1/1.0/6/2")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount2, testType, appName1, true, CreateMetrics(L"MyMetric2/1.0/3/3")));
        // Without application, services are in different domain
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        int appScaleoutCount = 2;
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(appName1), appScaleoutCount, CreateApplicationCapacities(L"")));

        expect(1u == plb.GetServiceDomains().size()) << fatal;

        /*
        plb.DeleteService(L"TestService3");
        VERIFY_ARE_EQUAL(2u, plb.GetServiceDomains().size());
        */
    }

    void Cases::ApplicationGroupTest2()
    {
        std::wstring testName = L"ApplicationGroupTest2";
        Trace.WriteInfo("PLBServiceDomainTestSource", "{0}", testName);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0, L"Metric5/30"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application1", testName);
        // App capacity: [total, perNode, reserved] - total reserved capacity: 60
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"AppMetric/100/50/10")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        //connected to metric2 via application...
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"ServiceMetric1/1.0/10/10")));
        //has metric 2, so connected to TestService...
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"ServiceMetric2/1.0/0/0,AppMetric/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // we should have a single domain since all metrics connect somehow or another
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"")));
        // Now these should seperate...
        expect(2u == plb.GetServiceDomains().size()) << fatal;


        //connected to metric2 via application...
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"ServiceMetric2/1.0/10/10")));
        // Now these should merge again...
        expect(1u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::ApplicationGroupTest3()
    {
        std::wstring testName = L"ApplicationGroupTest3";
        Trace.WriteInfo("PLBServiceDomainTestSource", "{0}", testName);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0, L"Metric5/30"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationName2 = wformatString("{0}_Application2", testName);
        // App capacity: [total, perNode, reserved] - total reserved capacity: 60
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"AppMetric/100/50/10")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"AppMetric2/100/50/10")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"ServiceMetric1/1.0/10/10,ServiceMetric2/1.0/0/0")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestType",
            std::wstring(applicationName2),
            true,
            CreateMetrics(L"ServiceMetric3/1.0/10/10,ServiceMetric4/1.0/0/0")));
        //Force a domain merge....
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true, CreateMetrics(L"ServiceMetric1/1.0/10/10,ServiceMetric3/1.0/10/10")));
        //check if domains were merged fine...
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService4",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"ServiceMetric/1.0/10/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService5",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"ServiceMetric3/1.0/10/10,ServiceMetric4/1.0/0/0")));

        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true, CreateMetrics(L"ServiceMetric2/1.0/0/0")));
        plb.UpdateService(CreateServiceDescription(L"TestService4", L"TestType", true, CreateMetrics(L"ServiceMetric3/1.0/0/0")));

        // we should have a single domain since all metrics connect somehow or another
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"ServiceMetric1/1.0/10/10")));

        // TestService3 should become disconnected...
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.DeleteService(std::wstring(L"TestService3"));
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true, CreateMetrics(L"ServiceMetric1/1.0/10/10,ServiceMetric3/1.0/10/10")));
        plb.DeleteService(std::wstring(L"TestService3"));
        //ServiceMetric1 & ServiceMetric3 are still connected via an application with scaleout...
        expect(1u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::ApplicationGroupTest4()
    {
        std::wstring testName = L"ApplicationGroupTest4";
        Trace.WriteInfo("PLBServiceDomainTestSource", "{0}", testName);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0, L"Metric5/30"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        // App capacity: [total, perNode, reserved] - total reserved capacity: 60
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"AppMetric/100/50/10")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"ServiceMetric1/1.0/10/10,ServiceMetric2/1.0/0/0,ServiceMetric7/1.0/10/10,ServiceMetric8/1.0/0/0")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"ServiceMetric3/1.0/10/10,ServiceMetric4/1.0/0/0,ServiceMetric5/1.0/10/10,ServiceMetric6/1.0/0/0")));
        // we should have a single domain since all metrics connect somehow or another
        expect(1u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::ApplicationMinNodeCapacityReservationTest1()
    {
        // This scenario test capacity with min load reservation
        std::wstring testName = L"ApplicationMinNodeCapacityReservationTest1";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            // Total capacity is 50
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(i, L"dc0", L"MyMetric/10"));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int fuIndex(0);
        std::wstring dummyService1 = wformatString("{0}_dummy_1", testName);
        plb.UpdateService(CreateServiceDescription(dummyService1, testType, true, CreateMetrics(L"MyMetric/1.0/5/5")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(fuIndex++), std::wstring(dummyService1), 0, CreateReplicas(L"P/1, S/2, S/3, S/4, S/5"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring appName1 = wformatString("{0}Application1", testName);
        int minNodeCount = 3;
        int appScaleoutCount = 5;
        // App capacity: [total, perNode, reserved]
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(appName1),
            minNodeCount, appScaleoutCount, CreateApplicationCapacities(L"MyMetric/50/10/5")));

        // After the application creation, cluster remain resource is 50 - 25 - 3x5 = 10 and dummy service #2 should fail
        std::wstring dummyService2 = wformatString("{0}_dummy_2", testName);
        expect(!(plb.UpdateService(ServiceDescription(std::wstring(dummyService2), std::wstring(testType), std::wstring(L""), true, std::wstring(L""),
            std::wstring(L""), true, CreateMetrics(L"MyMetric/1.0/5/5"), FABRIC_MOVE_COST_LOW, false, 1, 3)).IsSuccess())) << fatal;

        std::wstring serviceWithApp1 = wformatString("{0}_{1}_App", testName, L"1");
        // Application service creation should succeed
        expect(plb.UpdateService(ServiceDescription(std::wstring(serviceWithApp1), std::wstring(testType), std::wstring(appName1), true, std::wstring(L""),
            std::wstring(L""), true, CreateMetrics(L"MyMetric/1.0/5/5"), FABRIC_MOVE_COST_LOW, false, 1, 5)).IsSuccess()) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(fuIndex++), std::wstring(serviceWithApp1), 0, CreateReplicas(L"P/1, S/2, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(dummyService1), 1, CreateReplicas(L""), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Now the remaining resource is 50 - 15 and there is no reserved load for application1

        std::wstring serviceWithApp2 = wformatString("{0}_{1}_App", testName, L"2");
        // Application service creation should succeed
        expect(plb.UpdateService(ServiceDescription(std::wstring(serviceWithApp2), std::wstring(testType), std::wstring(appName1), true, std::wstring(L""),
            std::wstring(L""), true, CreateMetrics(L"MyMetric/1.0/5/5"), FABRIC_MOVE_COST_LOW, false, 1, 5)).IsSuccess()) << fatal;

        expect(plb.UpdateService(ServiceDescription(std::wstring(dummyService2), std::wstring(testType), std::wstring(L""), true, std::wstring(L""),
            std::wstring(L""), true, CreateMetrics(L"MyMetric/1.0/5/5"), FABRIC_MOVE_COST_LOW, false, 1, 5)).IsSuccess()) << fatal;

    }

    void Cases::AppGroupAndAffinityMetricConnectionTest()
    {
        std::wstring testName = L"AppGroupAndAffinityMetricConnectionTest";
        Trace.WriteInfo("PLBServiceDomainTestSource", "{0}", testName);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0, L"Metric5/30"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        // App capacity: [total, perNode, reserved] - total reserved capacity: 60
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"AppMetric/100/50/10")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"ServiceMetric1/1.0/0/0")));
        //connected to 3 via app, and 1 via affinity
        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(L"TestService2", L"TestType", true, std::wstring(applicationName), L"TestService", CreateMetrics(L"ServiceMetric2/1.0/10/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService3",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"ServiceMetric3/1.0/10/10")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // we should have a single domain since all metrics connect somehow or another
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            0,  // MaximumNodes - no scaleout...
            CreateApplicationCapacities(L"")));
        plb.ProcessPendingUpdatesPeriodicTask();
        //Now these should seperate...
        expect(2u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::BasicRandomMetricConnectionTest()
    {
        std::wstring testName = L"BasicRandomMetricConnectionTest";
        Trace.WriteInfo("PLBServiceDomainTestSource", "{0}", testName);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0, L"Metric5/30"));
        plb.ProcessPendingUpdatesPeriodicTask();

        int seed = PLBConfig::GetConfig().InitialRandomSeed;

        Trace.WriteInfo("PLBAppGroupsTestSource", "{0} with Seed:{1}", testName, seed);
        Common::Random random(seed);
        auto myFunc = [&random](std::size_t n) -> int
        {
            return random.Next(static_cast<int>(n));
        };

        int numberOfServices = 50;
        int metricPoolSize = 15;
        int maxMetrics = 5;
        std::vector<std::wstring> applicationPool;
        std::vector<std::wstring> metricPool;

        for (int i = 0; i < metricPoolSize; i++)
        {
            metricPool.push_back(wformatString("{0}_Metric_{1}", testName, i));
        }

        std::vector<std::set<std::wstring>> metricSets;

        for (int i = 0; i < numberOfServices; i++)
        {
            int numMetrics = (rand() % maxMetrics)+1;
            random_shuffle(metricPool.begin(), metricPool.end(), myFunc);

            std::wstring serviceType = wformatString("TestType_{0}",i);
            std::wstring serviceName = wformatString("TestService_{0}", i);
            plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

            std::wstring metrics;
            std::set<std::wstring> metricSet;
            for (int j = 0; j < numMetrics; j++)
            {
                if (j == 0)
                {
                    metrics += wformatString("{0}/1.0/1/1", metricPool[j]);
                }
                else
                {
                    metrics += wformatString(",{0}/1.0/1/1", metricPool[j]);
                }
                metricSet.insert(std::wstring(metricPool[j]));
            }
            metricSets.push_back(metricSet);

            plb.UpdateService(CreateServiceDescription(std::wstring(serviceName),std::wstring(serviceType),true,CreateMetrics(metrics)));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        expect(NumberOfDomains(metricSets) == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::AdvancedRandomMetricConnectionTest()
    {
        std::wstring testName = L"AdvancedRandomMetricConnectionTest";
        int seed = PLBConfig::GetConfig().InitialRandomSeed;
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0} with Seed:{1}", testName, seed);
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0, L"Metric5/30"));
        plb.ProcessPendingUpdatesPeriodicTask();
        Common::Random random(seed);
        auto myFunc = [&random](std::size_t n) -> int
        {
            return random.Next(static_cast<int>(n));
        };
        int numberOfServices = 50;
        // total number of applications is two times this, hald with scaleout/capacity, half without.
        int applicationPoolSize = 40;
        int metricPoolSize = 100;
        int maxMetrics = 4;
        static const int chanceList[] = { 0, 0, 1, 1 }; //0=simple,1=affinity
        //structures for defined applications...
        std::vector<std::wstring> applications;
        std::vector<std::wstring> applicationMetricStrings;
        std::vector<std::set<std::wstring>> applicationMetrics;
        //these are the pools we shuffle about to ensure random assignment of metrics/applications...
        std::vector<int> chancePool(chanceList, chanceList + sizeof(chanceList) / sizeof(chanceList[0]));
        std::vector<std::wstring> metricPool;
        for (int i = 0; i < metricPoolSize; i++)
        {
            metricPool.push_back(wformatString("M{1}", testName, i));
        }
        std::vector<int> applicationIdPool;
        //Adding applications with capacity...
        for (int i = 0; i < (applicationPoolSize); i++)
        {
            random_shuffle(metricPool.begin(), metricPool.end(), myFunc);
            //each application has just 1 metric for now.(Difficult to test applications with multiple metrics, and we already have other tests that do this.)
            std::set<std::wstring> metricSet;
            std::wstring metrics = wformatString("{0}/1.0/1/1", metricPool[0]);
            metricSet.insert(metricPool[0]);

            std::wstring appName = wformatString("A{0}", i);
            applications.push_back(appName);
            applicationIdPool.push_back(i);
            applicationMetrics.push_back(metricSet);
            applicationMetricStrings.push_back(metrics);

            plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
                std::wstring(appName),
                0,  // MinimumNodes - no reservation
                2,  // MaximumNodes
                CreateApplicationCapacities(std::wstring(metrics))));
        }
        //adding blank|noncapacity applications...
        for (int i = 0; i < (applicationPoolSize); i++)
        {
            applications.push_back(L"BlankApp");
            applicationIdPool.push_back(i);
        }

        //structure for storing service info...
        class ServiceInfo{
        public:
            std::wstring name;
            int applicationId;
            std::set<std::wstring> affinityMetrics;
            ServiceInfo(std::wstring name)
            {
                this->name = name;
                this->applicationId = -1;
                this->affinityMetrics = std::set<std::wstring>();
            }
        };
        //Storage structures...
        std::vector<ServiceInfo*> services;
        std::vector<std::set<std::wstring>> metricSets;
        std::vector<int> applicationServiceCount(2 * applicationPoolSize, 0);
        //initializers to ensure unique affinity and serviceIds...
        int nextServiceId = 0;
        int nextAffinityId = 0;
        std::wstring serviceType = L"TestType";
        //Common ServiceType for all services...
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        for (int i = 0; i < numberOfServices; i++)
        {
            //five-sixth, we spend adding services...
            if (random.Next() % 6 != 0)
            {
                random_shuffle(metricPool.begin(), metricPool.end(), myFunc);
                random_shuffle(applicationIdPool.begin(), applicationIdPool.end(), myFunc);
                random_shuffle(chancePool.begin(), chancePool.end(), myFunc);

                switch (chancePool[0])
                {
                case 0: //simple
                {
                    int numMetrics = random.Next(maxMetrics) + 1;
                    std::wstring metrics;
                    std::set<std::wstring> metricSet;
                    std::size_t place;
                    for (int j = 0; j < numMetrics; j++)
                    {
                        if (j == 0)
                        {
                            metrics += wformatString("{0}/1.0/1/1", metricPool[j]);
                        }
                        else
                        {
                            metrics += wformatString(",{0}/1.0/1/1", metricPool[j]);
                        }
                        metricSet.insert(metricPool[j]);
                    }
                    bool isNew = false;
                    //3/44 times, we make a new service....
                    if (rand() % 4 != 0 || services.empty())
                    {
                        isNew = true;
                        place = services.size();
                        services.push_back(new ServiceInfo(wformatString("{0}_TestService_{1}", random.Next() % 10, nextServiceId++)));
                        //add a dummy entry which will be replaced later :)
                        metricSets.push_back(std::set<std::wstring>());
                    }
                    else
                    {
                        place = random.Next() % services.size();
                    }

                    int appId = applicationIdPool[0];
                    auto service = services[place];
                    //keep the old app id
                    if (!isNew)
                    {
                        appId = service->applicationId;
                    }
                    plb.UpdateService(CreateServiceDescriptionWithApplication(std::wstring(service->name), std::wstring(serviceType), std::wstring(applications[appId]), true, CreateMetrics(metrics)));

                    if (applications[appId] != L"BlankApp")
                    {
                        metricSet.insert(applicationMetrics[appId].begin(), applicationMetrics[appId].end());
                        applicationServiceCount[appId]++;
                    }
                    metricSet.insert(service->affinityMetrics.begin(), service->affinityMetrics.end());
                    metricSets[place] = metricSet;
                    service->applicationId = appId;
                    break;
                }
                case 1: //affinity..
                {
                    int numMetrics1 = random.Next(maxMetrics) + 1;
                    int numMetrics2 = random.Next(maxMetrics) + 1;
                    std::wstring metrics1;
                    std::wstring metrics2;
                    std::set<std::wstring> metricSet1;
                    std::set<std::wstring> metricSet2;
                    std::size_t place;
                    for (int j = 0; j < numMetrics1; j++)
                    {
                        if (j == 0)
                        {
                            metrics1 += wformatString("{0}/1.0/1/1", metricPool[j]);
                        }
                        else
                        {
                            metrics1 += wformatString(",{0}/1.0/1/1", metricPool[j]);
                        }
                        metricSet1.insert(metricPool[j]);
                    }
                    random_shuffle(metricPool.begin(), metricPool.end(), myFunc);
                    for (int j = 0; j < numMetrics2; j++)
                    {
                        if (j == 0)
                        {
                            metrics2 += wformatString("{0}/1.0/1/1", metricPool[j]);
                        }
                        else
                        {
                            metrics2 += wformatString(",{0}/1.0/1/1", metricPool[j]);
                        }
                        metricSet2.insert(metricPool[j]);
                    }

                    //adding parent service...
                    //3/4 times, we make a new parent service....
                    if (rand() % 4 != 0 || services.empty())
                    {
                        place = services.size();
                        services.push_back(new ServiceInfo(wformatString("{0}_TestService_{1}", random.Next() % 10, nextServiceId++)));
                        //add a dummy entry which will be replaced later :)
                        metricSets.push_back(std::set<std::wstring>());
                    }
                    else
                    {
                        place = random.Next() % services.size();
                    }

                    auto service1 = services[place];
                    int appId1 = applicationIdPool[0];
                    plb.UpdateService(CreateServiceDescriptionWithApplication(std::wstring(service1->name), std::wstring(serviceType), std::wstring(applications[appId1]), true, CreateMetrics(metrics1)));
                    service1->applicationId = appId1;

                    //adding child service...
                    //the child service HAS to be new, in order to avoid affinity chains...
                    services.push_back(new ServiceInfo(wformatString("{0}_TestService_{1}", random.Next() % 10, nextServiceId++)));
                    auto service2 = services.back();
                    int appId2 = applicationIdPool[1];
                    plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(std::wstring(service2->name), std::wstring(serviceType), true, std::wstring(applications[appId2]), std::wstring(service1->name), CreateMetrics(metrics2)));
                    service2->applicationId = appId2;

                    if (applications[appId1] != L"BlankApp")
                    {
                        metricSet1.insert(applicationMetrics[appId1].begin(), applicationMetrics[appId1].end());
                        applicationServiceCount[appId1]++;
                    }
                    if (applications[appId2] != L"BlankApp")
                    {
                        metricSet2.insert(applicationMetrics[appId2].begin(), applicationMetrics[appId2].end());
                        applicationServiceCount[appId2]++;
                    }

                    std::wstring affinityIdentifier = wformatString("Aff{0}", nextAffinityId++);
                    service1->affinityMetrics.insert(affinityIdentifier);
                    //parent gets it's new and old affinities...
                    metricSet1.insert(service1->affinityMetrics.begin(), service1->affinityMetrics.end());
                    //child gets only the current affinity...
                    metricSet2.insert(affinityIdentifier);

                    metricSets[place] = metricSet1;
                    metricSets.push_back(metricSet2);
                    break;
                }
                }
                if (NumberOfDomains(metricSets) != plb.GetServiceDomains().size())
                {
                    Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", metricSets);
                }
                expect(NumberOfDomains(metricSets) == plb.GetServiceDomains().size()) << fatal;
            }
            else
                //one-sixth we spend removing...
            {
                if (!services.empty())
                {
                    //randomly pick service to remove...
                    auto place = random.Next() % services.size();
                    auto service = services[place];
                    //delete the service
                    {
                        plb.DeleteService(service->name);
                        applicationServiceCount[service->applicationId]--;
                    }

                    //cleanup :)
                    delete service;
                    //removing the service info...
                    metricSets.erase(metricSets.begin() + place);
                    services.erase(services.begin() + place);

                    if (!services.empty())
                    {
                        if (NumberOfDomains(metricSets) != plb.GetServiceDomains().size())
                        {
                            Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", metricSets);
                        }
                        expect(NumberOfDomains(metricSets) == plb.GetServiceDomains().size()) << fatal;
                    }
                }
            }
        }
        //next, we remove the rest...
        while (!services.empty())
        {
            //randomly pick service to remove...
            auto place = random.Next() % services.size();
            auto service = services[place];
            {
                plb.DeleteService(service->name);

                applicationServiceCount[service->applicationId]--;
                if (applicationServiceCount[service->applicationId] == 0 && applications[service->applicationId] != L"BlankApp")
                {
                    //we may or may not decide to delete the application...
                    if (random.Next() % 2)
                    {
                        plb.DeleteApplication(applications[service->applicationId]);
                    }
                }
            }

            delete service;
            metricSets.erase(metricSets.begin() + place);
            services.erase(services.begin() + place);
            if (!services.empty())
            {
                if (NumberOfDomains(metricSets) != plb.GetServiceDomains().size())
                {
                    Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", metricSets);
                }
                expect(NumberOfDomains(metricSets) == plb.GetServiceDomains().size()) << fatal;
            }
        }
    }
    
    void Cases::ApplicationLoadTestAssertMergeDomainWithMetricsAndApplication()
    {
        // testing application load consistency when merging domains due to application update with certain metrics
        // verifying accumulated node load for certain materic and application
        std::wstring testName = L"ApplicationLoadTestAssertMergeDomainWithMetricsAndApplication";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        // Enable split domain logic
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        std::wstring applicationName1 = wformatString("{0}_Application1", testName);
        std::wstring applicationName2 = wformatString("{0}_Application2", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/500/100/0")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric3/500/100/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // Create two services in two different applications
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", applicationName1, true, CreateMetrics(L"Metric1/1.0/25/10,Metric2/1.0/20/15")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", applicationName2, true, CreateMetrics(L"Metric3/1.0/30/20,Metric4/1.0/35/25")));

        // Update failover units of those created services and force AddNodeLoad in failover unit update
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Check if there the number of service domains is 2
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType", applicationName1, true, CreateMetrics(L"Metric1/1.0/40/35,Metric4/1.0/35/20")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Check if there the number of service domains is 1
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // verifying accumulated node load for certain materic and application
        // also check the size of applicationLoadTable_ in ServiceDomain to see if merging was successful
        VerifyApplicationSumLoad(applicationName1, L"Metric1", 155, 2);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 2);
        VerifyApplicationSumLoad(applicationName1, L"Metric4", 75, 2);


        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 2);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 2);
    }

    void Cases::ApplicationLoadTestAssertMergeDomainWithAffinity()
    {
        //testing application load consistency when merging domains due to affinity between services
        std::wstring testName = L"ApplicationLoadTestAssertMergeDomainWithAffinity";
        Trace.WriteInfo("TestServiceDomain", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        // Enable split domain logic
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        std::wstring applicationName1 = wformatString("{0}_Application1", testName);
        std::wstring applicationName2 = wformatString("{0}_Application2", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/500/100/0")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric3/500/100/0")));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // Create two services in two different applications
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", applicationName1, true, CreateMetrics(L"Metric1/1.0/25/10,Metric2/1.0/20/15")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", applicationName2, true, CreateMetrics(L"Metric3/1.0/30/20,Metric4/1.0/35/25")));

        // Update failover units of those created services and force AddNodeLoad in failover unit update
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Check if there the number of service domains is 2
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(L"TestService3", L"TestType", true, L"", L"TestService1", CreateMetrics(L"Metric4/1.0/35/20,Metric5/1.0/20/15")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Check if there the number of service domains is 1
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // verifying accumulated node load for certain materic and application
        // also check the size of applicationLoadTable_ in ServiceDomain to see if merging was successful
        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 2);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 2);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 2);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 2);
    }

    void Cases::ApplicationLoadTestAssertMergeSplitDomain()
    {
        // testing application load consistency when merging and spliting domains
        std::wstring testName = L"ApplicationLoadTestAssertMergeSplitDomain";
        Trace.WriteInfo("TestServiceDomain", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        // Enable split domain logic
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        std::wstring applicationName1 = wformatString("{0}_Application1", testName);
        std::wstring applicationName2 = wformatString("{0}_Application2", testName);
        std::wstring applicationName3 = wformatString("{0}_Application3", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/500/100/0")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric3/500/100/0")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName3,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric5/500/100/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // Create two services in two different applications
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", applicationName1, true, CreateMetrics(L"Metric1/1.0/25/10,Metric2/1.0/20/15")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", applicationName2, true, CreateMetrics(L"Metric3/1.0/30/20,Metric4/1.0/35/25")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType", applicationName3, true, CreateMetrics(L"Metric1/1.0/40/35,Metric4/1.0/35/20")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Check if there the number of service domains is 1
        expect(1u == plb.GetServiceDomains().size()) << fatal;

        //verifying accumulated node load for certain materic and application
        // also check the size of applicationLoadTable_ in ServiceDomain to see if merging was successful
        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 3);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 3);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 3);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 3);

        VerifyApplicationSumLoad(applicationName3, L"Metric1", 110, 3);
        VerifyApplicationSumLoad(applicationName3, L"Metric4", 75, 3);

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType", applicationName3, true, CreateMetrics(L"Metric5/1.0/40/35")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Check if there the number of service domains is 3
        expect(3u == plb.GetServiceDomains().size()) << fatal;
        
        // verifying accumulated node load for certain materic and application
        // also check the size of applicationLoadTable_ in ServiceDomain to see if spliting was successful
        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 1);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 1);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 1);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 1);

        VerifyApplicationSumLoad(applicationName3, L"Metric1", -1, 1);
        VerifyApplicationSumLoad(applicationName3, L"Metric4", -1, 1);
        VerifyApplicationSumLoad(applicationName3, L"Metric5", 110, 1);
    }

    void Cases::ApplicationLoadTestAssertMergeSplitDomainApplicationResevation()
    {
        // testing application load consistency when merging and spliting domains due to update of application reservation
        std::wstring testName = L"ApplicationLoadTestAssertMergeSplitDomainApplicationResevation";
        Trace.WriteInfo("TestServiceDomain", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        // Enable split domain logic
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        std::wstring applicationName1 = wformatString("{0}_Application1", testName);
        std::wstring applicationName2 = wformatString("{0}_Application2", testName);
        std::wstring applicationName3 = wformatString("{0}_Application3", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/500/100/0,Metric2/400/70/0")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric3/500/100/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // Create two services in two different applications
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", applicationName1, true, CreateMetrics(L"Metric1/1.0/25/10,Metric2/1.0/20/15")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", applicationName2, true, CreateMetrics(L"Metric3/1.0/30/20,Metric4/1.0/35/25")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;

        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 1);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 1);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 1);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 1);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/500/100/0,Metric2/400/70/0,Metric3/500/50/2")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(1u == plb.GetServiceDomains().size()) << fatal;

        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 2);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 2);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 2);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 2);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/500/100/0,Metric2/400/70/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        
        expect(2u == plb.GetServiceDomains().size()) << fatal;

        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 1);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 1);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 1);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 1);
    }

    void Cases::ApplicationLoadTestAssertMergeSplitDomainApplicationResevation2()
    {
        std::wstring testName = L"ApplicationLoadTestAssertMergeSplitDomainApplicationResevation2";
        Trace.WriteInfo("TestServiceDomain", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        // Enable split domain logic
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        std::wstring applicationName1 = wformatString("{0}_Application1", testName);
        std::wstring applicationName2 = wformatString("{0}_Application2", testName);
        std::wstring applicationName3 = wformatString("{0}_Application3", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric3/500/100/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // Create two services in two different applications
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", applicationName1, true, CreateMetrics(L"Metric1/1.0/25/10,Metric2/1.0/20/15")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", applicationName2, true, CreateMetrics(L"Metric3/1.0/30/20,Metric4/1.0/35/25")));

        // Update failover units of those created services and force AddNodeLoad in failover unit update
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;

        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 1);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 1);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 1);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 1);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric3/500/50/2")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(1u == plb.GetServiceDomains().size()) << fatal;

        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 2);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 2);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 2);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 2);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/500/100/0,Metric2/400/70/0,Metric3/500/50/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(1u == plb.GetServiceDomains().size()) << fatal;

        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 2);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 2);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 2);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 2);
    }

    void Cases::MergeDomainsWithoutAppGroups()
    {
        // testing the merging domains scenario
        // with application that doesn't have neither metrics nor scaleout => non-appgroup application
        // first one domain contains Memory metric and StatelessParent service 
        // the other domain contains CPU metric and VolatileParent service

        // Case1: Creation of StatelessChild that is connected with affinity with VolatileParent and has Memory metric
        // triggers merging these two domains => 1 domain

        std::wstring testName = L"MergeDomainsWithoutAppGroups";
        Trace.WriteInfo("TestServiceDomain", "{0}", testName);
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"CPU/30"));
        plb.UpdateNode(CreateNodeDescription(1, L"CPU/80"));
        plb.UpdateNode(CreateNodeDescription(2, L"CPU/80"));
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_App", testName);
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // No Scaleout
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"StatelessServiceType"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"VolatileServiceType"), std::set<NodeId>()));

        // Create stateless parent service
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"StatelessParent",
            L"StatelessServiceType",
            applicationName,
            false,
            CreateMetrics(L"Memory/1.0/15/15")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"StatelessParent"), 0, CreateReplicas(L"I/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(1u == plb.GetServiceDomains().size()) << fatal;
        VerifyApplicationSumLoad(applicationName, L"Memory", 15, 1);

        // Create volatile parent service with CPU metrics
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"VolatileParent",
            L"VolatileServiceType",
            applicationName,
            true,
            CreateMetrics(L"CPU/1.0/10/10")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"VolatileParent"), 0, CreateReplicas(L"P/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;
        VerifyApplicationSumLoad(applicationName, L"CPU", 10, 1);

        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(
            L"StatelessChild",
            L"StatelessServiceType",
            false,
            applicationName,
            L"VolatileParent",
            CreateMetrics(L"Memory/1.0/15/15")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"StatelessChild"), 0, CreateReplicas(L"I/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(1u == plb.GetServiceDomains().size()) << fatal;
        VerifyApplicationSumLoad(applicationName, L"Memory", 30, 1);
        VerifyApplicationSumLoad(applicationName, L"CPU", 10, 1);
    }

    void Cases::MergeDomainsWithoutAppGroupsWithAffinityAndMetric()
    {
        // testing different scenarios of merging domains using affinity and metric connections
        // there are 3 non-appgroup applications(no metrics and no scaleout)
        // there are 3 service with 3 different metrics and they all belong to different application => 3 domains

        // Case1: Created new Service4 that is connected with affinity toward Service2 and has metric M3
        // this creation merged 3services(Service2, Service3 & Service4) => now we have 2 domains

        // Case2: Update application1 with M1 metric and this will merge all domains => 1 domain

        std::wstring testName = L"MergeDomainsWithoutAppGroupsWithAffinityAndMetric";
        Trace.WriteInfo("TestServiceDomain", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName1 = wformatString("{0}_App1", testName);
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            0,  // No Scaleout
            CreateApplicationCapacities(L"")));

        std::wstring applicationName2 = wformatString("{0}_App2", testName);
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            0,  // No Scaleout
            CreateApplicationCapacities(L"")));

        std::wstring applicationName3 = wformatString("{0}_App3", testName);
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName3,
            0,  // No Scaleout
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<NodeId>()));

        // Create service1
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"Service1",
            L"ServiceType",
            applicationName1,
            true,
            CreateMetrics(L"M1/1.0/50/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"Service1"), 0, CreateReplicas(L"P/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Create service2
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"Service2",
            L"ServiceType",
            applicationName2,
            false,
            CreateMetrics(L"M2/1.0/25/25")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"Service2"), 0, CreateReplicas(L"I/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Create service3
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"Service3",
            L"ServiceType",
            applicationName3,
            true,
            CreateMetrics(L"M3/1.0/45/45")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"Service3"), 0, CreateReplicas(L"P/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(3u == plb.GetServiceDomains().size()) << fatal;
        VerifyApplicationSumLoad(applicationName1, L"M1", 50, 1);
        VerifyApplicationSumLoad(applicationName2, L"M2", 25, 1);
        VerifyApplicationSumLoad(applicationName3, L"M3", 45, 1);

        // Create volatile parent service with CPU metrics
        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(
            L"Service4",
            L"ServiceType",
            false,
            applicationName1,
            L"Service2",
            CreateMetrics(L"M3/1.0/10/10")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"Service4"), 0, CreateReplicas(L"I/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;
        // domain1
        VerifyApplicationSumLoad(applicationName1, L"M1", 50, 1);

        // in domain2 -> load for metric M1,M2 & M3 => size = 3
        VerifyApplicationSumLoad(applicationName2, L"M2", 25, 3);
        VerifyApplicationSumLoad(applicationName3, L"M3", 45, 3);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            0,  // No Scaleout
            CreateApplicationCapacities(L"M1/1.0/30/20")));

        expect(1u == plb.GetServiceDomains().size()) << fatal;
        // in domain -> load for metric M1,M2 & M3 => size = 3
        VerifyApplicationSumLoad(applicationName1, L"M1", 50, 3);
        VerifyApplicationSumLoad(applicationName1, L"M3", 10, 3);
        VerifyApplicationSumLoad(applicationName2, L"M2", 25, 3);
        VerifyApplicationSumLoad(applicationName3, L"M3", 45, 3);
    }

    void Cases::MergeSplitDomainsCheckAppLoad()
    {
        // triggering merging and splitting through metric connections

        // first we have 2 domains:
        // Domain1: M1,M2 metric and application1(since App1 is appgroup)
        // Domain1: M3,M4 metric and application2(since App2 is appgroup)

        // Case1: Update App2 to have M1 metric => triggers merging domains => 1 domain

        // Case2: Update Service that contains only M2 metric => triggers splitting domains => 2 domains

        std::wstring testName = L"MergeSplitDomainsCheckAppLoad";
        Trace.WriteInfo("TestServiceDomain", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        // Enable split domain logic
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        std::wstring applicationName1 = wformatString("{0}_Application1", testName);
        std::wstring applicationName2 = wformatString("{0}_Application2", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            2,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            2,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // Create two services in two different applications
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", applicationName1, true, CreateMetrics(L"Metric1/1.0/25/10,Metric2/1.0/20/15")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", applicationName2, true, CreateMetrics(L"Metric3/1.0/30/20,Metric4/1.0/35/25")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;

        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 1);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 1);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 1);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 1);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            2,  // MinimumNodes
            4,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/500/50/4")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(1u == plb.GetServiceDomains().size()) << fatal;

        VerifyApplicationSumLoad(applicationName1, L"Metric1", 45, 2);
        VerifyApplicationSumLoad(applicationName1, L"Metric2", 50, 2);

        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 2);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", 85, 2);

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", applicationName1, true, CreateMetrics(L"Metric2/1.0/20/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", applicationName2, true, CreateMetrics(L"Metric3/1.0/30/20,Metric5/1.0/35/25")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;

        VerifyApplicationSumLoad(applicationName1, L"Metric2", 40, 1);
        VerifyApplicationSumLoad(applicationName1, L"Metric1", -1, 1);

        VerifyApplicationSumLoad(applicationName2, L"Metric1", -1, 1);
        VerifyApplicationSumLoad(applicationName2, L"Metric3", 70, 1);
        VerifyApplicationSumLoad(applicationName2, L"Metric4", -1, 1);
        VerifyApplicationSumLoad(applicationName2, L"Metric5", 85, 1);
    }

    void Cases::AppChangesDomainWithRemovingMetricsWithoutServices()
    {
        // case where application has some metrics and belongs to one domain
        // Application doesn't have any services
        // with removing one metric, application is changing domain

        // Application has metric M1 and M2
        // Domain1: this Application(M1 & M2) and Service1(M1)
        // Domain2: Service2(M3)

        // Case1: Update Application to have metrics M2 and M3 => app changes domain
        // Domai1: Service1(M1)
        // Domain2: Application(M2 & M3) and Service2(M3)

        // Case2: Update Application to have metrics M1, M2 and M3 => merge domains
        // 1 domain(Service1(M1), Service2(M3), App(M1,M2,M3))

        std::wstring testName = L"AppChangesDomainWithRemovingMetricsWithoutServices";
        Trace.WriteInfo("TestServiceDomain", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        // Enable split domain logic
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"M1/500/100/20,M2/400/50/30")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService1", 
            L"TestType", 
            true,
            CreateMetrics(L"M1/1.0/25/10")));

        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService2", 
            L"TestType", 
            true, 
            CreateMetrics(L"M3/1.0/25/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"M2/500/100/20,M3/300/50/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"M1/400/20/10,M2/500/100/20,M3/300/50/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(1u == plb.GetServiceDomains().size()) << fatal;
    }

    void Cases::AppChangesDomainWithRemovingMetrics()
    {
        // case where application has some metrics and belongs to one domain
        // Application(M2) has a service with metric(M1)
        // with removing one metric, application is changing domain

        // Application has metric M2 and Service1 with metric M1
        // Another Service2 with metric M2 
        // => they are in Domain1

        // in Domain2 => Service3 with metric M3

        // Case: change application metric to M3 and this cause application to change domain
        // Domain1: Service2(M2)
        // Domain2: Application(M3) + Service1(M1, belongs to the app) + Servic3(M3)

        std::wstring testName = L"AppChangesDomainWithRemovingMetrics";
        Trace.WriteInfo("TestServiceDomain", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(UseAppGroupsInBoost, bool, false);
        // Enable split domain logic
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        expect(0u == plb.GetServiceDomains().size()) << fatal;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"M2/500/100/20")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // Service1 that belongs to application and has M1 metric
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestType",
            applicationName,
            true,
            CreateMetrics(L"M1/1.0/25/10")));

        // Service2 with metric M2 - no app
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService2",
            L"TestType",
            true,
            CreateMetrics(L"M2/1.0/25/10")));

        // Service3 with metric M3 - no app
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService3",
            L"TestType",
            true,
            CreateMetrics(L"M3/1.0/25/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;
        VerifyApplicationSumLoad(applicationName, L"M1", 45, 1);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"M3/300/50/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(2u == plb.GetServiceDomains().size()) << fatal;
        VerifyApplicationSumLoad(applicationName, L"M1", 45, 1);
        VerifyApplicationSumLoad(applicationName, L"M3", -1, 1);
    }

    static const boost::ut::suite<"TestServiceDomainSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestServiceDomainSuite/BasicTest"_test = [] { Cases().BasicTest(); };
        "TestServiceDomainSuite/DomainMergeTest"_test = [] { Cases().DomainMergeTest(); };
        "TestServiceDomainSuite/AddSameServiceLaterTest"_test = [] { Cases().AddSameServiceLaterTest(); };
        "TestServiceDomainSuite/AffinitizedServiceTest1"_test = [] { Cases().AffinitizedServiceTest1(); };
        "TestServiceDomainSuite/AffinitizedServiceTest2"_test = [] { Cases().AffinitizedServiceTest2(); };
        "TestServiceDomainSuite/AffinitizedServiceTest3"_test = [] { Cases().AffinitizedServiceTest3(); };
        "TestServiceDomainSuite/AffinitizedServiceTest4"_test = [] { Cases().AffinitizedServiceTest4(); };
        "TestServiceDomainSuite/AffinitizedServiceTest5"_test = [] { Cases().AffinitizedServiceTest5(); };
        "TestServiceDomainSuite/AffinityChainDetectionTest"_test = [] { Cases().AffinityChainDetectionTest(); };
        "TestServiceDomainSuite/InsufficientResourceDetectionTest"_test = [] { Cases().InsufficientResourceDetectionTest(); };
        "TestServiceDomainSuite/UpdateServiceDynamicAffinityTest1"_test = [] { Cases().UpdateServiceDynamicAffinityTest1(); };
        "TestServiceDomainSuite/UpdateServiceDynamicAffinityTest2"_test = [] { Cases().UpdateServiceDynamicAffinityTest2(); };
        "TestServiceDomainSuite/UpdateServiceDynamicMetricTest1"_test = [] { Cases().UpdateServiceDynamicMetricTest1(); };
        "TestServiceDomainSuite/UpdateServiceDynamicMetricTest2"_test = [] { Cases().UpdateServiceDynamicMetricTest2(); };
        "TestServiceDomainSuite/ApplicationGroupTest1"_test = [] { Cases().ApplicationGroupTest1(); };
        "TestServiceDomainSuite/ApplicationGroupTest2"_test = [] { Cases().ApplicationGroupTest2(); };
        "TestServiceDomainSuite/ApplicationGroupTest3"_test = [] { Cases().ApplicationGroupTest3(); };
        "TestServiceDomainSuite/ApplicationGroupTest4"_test = [] { Cases().ApplicationGroupTest4(); };
        "TestServiceDomainSuite/ApplicationMinNodeCapacityReservationTest1"_test = [] { Cases().ApplicationMinNodeCapacityReservationTest1(); };
        "TestServiceDomainSuite/AppGroupAndAffinityMetricConnectionTest"_test = [] { Cases().AppGroupAndAffinityMetricConnectionTest(); };
        "TestServiceDomainSuite/BasicRandomMetricConnectionTest"_test = [] { Cases().BasicRandomMetricConnectionTest(); };
        "TestServiceDomainSuite/AdvancedRandomMetricConnectionTest"_test = [] { Cases().AdvancedRandomMetricConnectionTest(); };
        "TestServiceDomainSuite/ApplicationLoadTestAssertMergeDomainWithMetricsAndApplication"_test = [] { Cases().ApplicationLoadTestAssertMergeDomainWithMetricsAndApplication(); };
        "TestServiceDomainSuite/ApplicationLoadTestAssertMergeDomainWithAffinity"_test = [] { Cases().ApplicationLoadTestAssertMergeDomainWithAffinity(); };
        "TestServiceDomainSuite/ApplicationLoadTestAssertMergeSplitDomain"_test = [] { Cases().ApplicationLoadTestAssertMergeSplitDomain(); };
        "TestServiceDomainSuite/ApplicationLoadTestAssertMergeSplitDomainApplicationResevation"_test = [] { Cases().ApplicationLoadTestAssertMergeSplitDomainApplicationResevation(); };
        "TestServiceDomainSuite/ApplicationLoadTestAssertMergeSplitDomainApplicationResevation2"_test = [] { Cases().ApplicationLoadTestAssertMergeSplitDomainApplicationResevation2(); };
        "TestServiceDomainSuite/MergeDomainsWithoutAppGroups"_test = [] { Cases().MergeDomainsWithoutAppGroups(); };
        "TestServiceDomainSuite/MergeDomainsWithoutAppGroupsWithAffinityAndMetric"_test = [] { Cases().MergeDomainsWithoutAppGroupsWithAffinityAndMetric(); };
        "TestServiceDomainSuite/MergeSplitDomainsCheckAppLoad"_test = [] { Cases().MergeSplitDomainsCheckAppLoad(); };
        "TestServiceDomainSuite/AppChangesDomainWithRemovingMetricsWithoutServices"_test = [] { Cases().AppChangesDomainWithRemovingMetricsWithoutServices(); };
        "TestServiceDomainSuite/AppChangesDomainWithRemovingMetrics"_test = [] { Cases().AppChangesDomainWithRemovingMetrics(); };
    };
    }

    void TestServiceDomain::VerifyApplicationSumLoad(std::wstring const& appName, std::wstring const& metricName, std::int64_t expectedLoad, std::int64_t expectedSize)
    {
        PlacementAndLoadBalancingTestHelper const& plbTestHelper = fm_->PLBTestHelper;
        std::int64_t sumAppLoad(0);
        std::int64_t size(0);

        plbTestHelper.GetApplicationSumLoadAndCapacity(appName, metricName, sumAppLoad, size);

        Trace.WriteInfo("TestServiceDomain", "VerifyApplicationSumLoad: For application: {0} (expected sum load: {1}), sumLoad: {2}",
            appName,
            expectedLoad,
            sumAppLoad);

        expect(sumAppLoad == expectedLoad) << fatal;
        expect(size == expectedSize) << fatal;
    }

    bool TestServiceDomain::ClassSetup()
    {
        fm_ = std::make_shared<TestFM>();

        return true;
    }

    bool TestServiceDomain::TestSetup()
    {
        fm_->Load();

        return true;
    }

    bool TestServiceDomain::ClassCleanup()
    {
        Trace.WriteInfo("TestServiceDomain", "Cleaning up the class.");

        // Dispose PLB
        fm_->PLBTestHelper.Dispose();

        return true;
    }

}
