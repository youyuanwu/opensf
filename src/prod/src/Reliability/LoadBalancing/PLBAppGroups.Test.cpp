// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TestFM.h"
#include <cstdint>

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace PlacementAndLoadBalancingUnitTest
{
    using namespace Common;
    using namespace Federation;
    using namespace Reliability::LoadBalancingComponent;


    class TestPLBAppGroups
    {
    protected:
        TestPLBAppGroups() {
            expect(ClassSetup()) << fatal;
            expect(TestSetup()) << fatal;
        }

        ~TestPLBAppGroups()
        {
            expect(ClassCleanup()) << fatal;
        }

        bool ClassSetup();
        bool ClassCleanup();
        bool TestSetup();

        void VerifyReservedCapacityAndLoad(std::wstring const& metricName, std::int64_t expectedReservedCapacity, std::int64_t expectedReservedLoadUsed);
        void VerifyAllApplicationReservedLoadPerNode(std::wstring const& metricName, std::int64_t expectedReservedLoadUsed, Federation::NodeId nodeId);

        std::shared_ptr<TestFM> fm_;

        Reliability::FailoverUnitFlags::Flags upgradingFlag_;
    };

    namespace TestPLBAppGroupsSuite
    {
    struct Cases : TestPLBAppGroups
    {
        void AppGroupsReservationAssertNoneReplicaRepro();
        void AppGroupsComplexCase();
        void AppGroupsReservationAssertRepro();
        void AppGroupsDownNodeScaleout();
        void AppGroupsPlacementWithViolation();
        void AppGroupsDownNodeAppCapacity();
        void AppGroupsReservationSBAndShouldDisappear();
        void AppGroupsReservationNewReplicaViolation();
        void ReallyBigPartitionLoadTest();
        void ReservedLoadBasicTest();
        void ReservedLoadAboveAndBelow();
        void ReservedLoadWithApplicationUpdate();
        void ReservedLoadWithDefragmentation();
        void ApplicationUpdateWithReservation();
        void ApplicationUpdateWithOutsideService();
        void PlacementWithAppGroupReservation();
        void ConstraintCheckScaleoutCountZero();
        void ConstraintCheckStandBy();
        void ConstraintCheckStandBy1();
        void ScaleoutViolationWithStandByTest();
        void ConstraintCheckWithAppGroupReservation();
        void AppGroupsUpgradeNegativeLoadDiff();
        void AppGroupsPlacementClosureTest1();
        void AppGroupsPlacementClosureTest2();
        void AppGroupsPartialConstraintCheck1();
        void AppGroupsPartialConstraintCheck2();
        void AppGroupsUpgradeNodeCapacity();
        void AppGroupsUpgradeDifferentApps();
        void AppGroupsUpgradeShouldDisappear();
        void AppGroupsAffinityBasicUpgradeTest();
        void AppGroupsAffinityBothInUpgrade();
        void AppGroupsAffinityAdvancedUpgradeTest();
        void AppGroupsMetricConnectionsTest();
        void ScaleoutConstraintReplicaStateNoneDropped();
        void AppGroupsPlacementWithReservation();
        void AppGroupsPlacementWithReservationMultipleReplicasCantPlaceTest();
        void AppGroupsPlacementWithReservationAndMetricWithoutService();
        void AppGroupsPlacementWithReservationCantPlace();
        void AppGroupsPlacementMultipleAppsWithReservationCantPlace();
        void AppGroupsPlacementWithReservationMultipleReplicasTest();
        void AppGroupsPlacementWithPartialReservationTest();
        void AppGroupsPlacementWithStandByAndReservationTest();
        void AppGroupsCapacityViolationWithStandByAndReservationTest();
        void AppGroupsDropWithReservationTest();
        void AppGroupsUpgradeSwapWithReservationTest();
        void AppGroupsReservedLoadMoveBasicTest();
        void AppGroupsReservedLoadMoveMultiMetricTest();
        void AppGroupsReservedLoadMoveMultiMetricEdgeCaseTest();
        void AppGroupsReservedLoadNodeCapacityTest();
        void AppGroupsZeroLoadReplicaPlacement();
        void AppGroupsPromoteSBPlacementCheck();
        void AppGroupsUpdateAppLoadOnAddAndDropMoves();
        void AppGroupsUpdateAppLoadInPlacementWithMove();
        void AppGroupsUpdateAppLoadMultipleMetrics();
        void AppGroupsUpdateAppLoadMultipleApps();
        void PromoteSecondaryWithApplicationReservation();
        void PromoteSecondaryWithMultipleApplicationReservation();
        void PromoteSecondaryWithMultipleApplicationReservation2();
        void PromoteSecondaryWithApplicationReservationServiceNoMetric();
        void PromoteSecondaryWithApplicationReservationSecondaryNoLoad();
        void PromoteSecondaryWithApplicationReservationAndApplicationUpdate();
        void PromoteSecondaryWithApplicationReservationServiceNoMetricApplicationUpdate();
        void PromoteSecondaryWithApplicationReservationMultipleMetrics();
        void PromoteSecondaryWithApplicationReservationMultipleMetricsMergeServiceDomain();
        void ApplicationUpdateWithReservationAndClusterCapacity();
        void VerifyApplicationReservationUpdateLoadCost();
        void VerifyApplicationReservationUpdateLoadCost2();
        void VerifyApplicationReservationUpdateLoadCost3();
        void VerifyApplicationReservationUpdateLoadCost4();
        void VerifyApplicationReservationUpdateLoadCost5();
        void AppGroupsUpgradeSwapBack();
        void AppGroupsUpdateCCClosureOnAppUpdate();
        void AppGroupsUpdateCCClosureOnAppGroupCreation();
        void AppGroupsUpdateCCClosureOnAppGroupRemoval();
        void ScaleoutCountRelaxWithNodeCapacity();
        void ScaleoutCountRelaxWithAffinity();
        void ScaleoutCountRelaxNoMovementAllowed();
        void ScaleoutCountRelaxAllowBalancing();
        void ScaleoutCountRelaxFixViolations();
        void ScaleoutCountMoveAllReplicasToNewNode();
        void ScaleoutCountCorrectNodeCapacityConstraint();
        void AppGroupsFixingAlignedAffinityUsingSwaps();
        void AppGroupsFixingAlignedAffinityDWScenario();
        void PLB_AppGroupsIncrementalConstraintCheckFix();
        void ApplicationCreateDeleteServiceCreateTest();
        void AppGroupsReservationInsufficientCapacity();
    };

    void Cases::AppGroupsReservationAssertNoneReplicaRepro()
    {

        std::wstring testName = L"AppGroupsReservationAssertNoneReplicaRepro";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"", L"", std::map<std::wstring, std::wstring>(), L"", false));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"", std::map<std::wstring, std::wstring>(), L"", true));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            2,
            CreateApplicationCapacities(wformatString(L"DwNodeUnit/2/1/1"))));


        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // This one reports the metric!
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"ParentService", L"TestType", L"App1", true, CreateMetrics(L"DwNodeUnit/1/1/1")));

        plb.UpdateService(ServiceDescription(std::wstring(L"IrrelevantService"),
            std::wstring(L"TestType"),
            std::wstring(L"App1"),
            true,
            std::wstring(L""),
            std::wstring(L"ParentService"),
            true,
            std::move(CreateMetrics(L"CPU/1/1/1")),
            FABRIC_MOVE_COST_LOW,
            false));


        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"ParentService"), 0, CreateReplicas(L"S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"ParentService"), 0, CreateReplicas(L"S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"IrrelevantService"), 0, CreateReplicas(L"S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // This update can assert if reserved load is miscalculated earlier.
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"ParentService"), 1, CreateReplicas(L"N/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"ParentService"), 1, CreateReplicas(L"N/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"IrrelevantService"), 1, CreateReplicas(L"N/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
    }

    void Cases::AppGroupsComplexCase()
    {
        //in this test we have a huge number of apps in app capacity violation (stacking of primary replicas)
        //there is also affinity, reservation
        //this can be fixed with swaps only
        std::wstring testName = L"AppGroupsComplexCase";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow, and tests an edge case - execute only in test mode (functional)
            Trace.WriteInfo("PLBAppGroupsTestSource", "Skipping {0} (IsTestMode == false).", testName);
            return;
        }

        PLBConfigScopeChange(ConstraintCheckIterationsPerRound, int, 5);

        for (int i = 0; i < 60; ++i)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, std::wstring(L"Cpu/100")));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        int serviceIndex = 0;
        int guidIndex = 0;
        int nodeIndex = 0;
        for (int i = 0; i < 20; ++i)
        {
            std::wstring appName = wformatString(L"App{0}", i);
            plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
                appName,
                2,
                2,
                CreateApplicationCapacities(wformatString(L"DwNodeUnit/100000/3/1,Cpu/100000/10000/100"))));

            auto parent1 = wformatString(L"TestService{0}", serviceIndex++);
            auto parent2 = wformatString(L"TestService{0}", serviceIndex++);

            auto replicaPlacement = wformatString(L"P/{0},S/{1}", nodeIndex, nodeIndex + 1);
            nodeIndex += 2;

            plb.UpdateService(CreateServiceDescriptionWithApplication(std::wstring(parent1), L"TestType", appName, true, CreateMetrics(L"DwNodeUnit/1/2/1")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(guidIndex++), std::wstring(parent1), 0, CreateReplicas(std::wstring(replicaPlacement)), 0));
            plb.UpdateService(CreateServiceDescriptionWithApplication(std::wstring(parent2), L"TestType", appName, true, CreateMetrics(L"DwNodeUnit/1/2/1")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(guidIndex++), std::wstring(parent2), 0, CreateReplicas(std::wstring(replicaPlacement)), 0));
            for (int j = 0; j < 10; ++j)
            {
                auto childService = wformatString(L"TestService{0}", serviceIndex++);
                plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(std::wstring(childService), L"TestType", true, appName, parent1, CreateMetrics(L"")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(guidIndex++), std::wstring(childService), 0, CreateReplicas(std::wstring(replicaPlacement)), 0));
            }
            for (int j = 0; j < 10; ++j)
            {
                auto childService = wformatString(L"TestService{0}", serviceIndex++);
                plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(std::wstring(childService), L"TestType", true, appName, parent2, CreateMetrics(L"")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(guidIndex++), std::wstring(childService), 0, CreateReplicas(std::wstring(replicaPlacement)), 0));
            }
        }

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(220u == actionList.size()) << fatal;
        expect(220 == CountIf(actionList, ActionMatch(L"* swap primary *<=>*", value))) << fatal;
    }

    void Cases::AppGroupsReservationAssertRepro()
    {
        // This is the case that was causing assert to happen:
        //  - Application has reservation on some metric A.
        //  - There is a single replica from that app on one node.
        //  - Load is reported for any metric for that partition.
        //  - Next update (load or FT) is going to cause assert.
        // We also include affinity in this test to repro the original case found in SQL cluster.
        std::wstring testName = L"AppGroupsReservationAssertRepro";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"", L"", std::map<std::wstring, std::wstring>(), L"", false));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"", std::map<std::wstring, std::wstring>(), L"", true));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            2,
            CreateApplicationCapacities(wformatString(L"DwNodeUnit/2/1/1"))));


        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // This one reports the metric!
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"ParentService", L"TestType", L"App1", true, CreateMetrics(L"DwNodeUnit/1/1/1")));

        plb.UpdateService(ServiceDescription(std::wstring(L"TestService1"),
            std::wstring(L"TestType"),
            std::wstring(L"App1"),
            true,
            std::wstring(L""),
            std::wstring(L"ParentService"),
            true,
            std::move(CreateMetrics(L"CPU/1/1/1")),
            FABRIC_MOVE_COST_LOW,
            false));

        plb.UpdateService(ServiceDescription(std::wstring(L"IrrelevantService"),
            std::wstring(L"TestType"),
            std::wstring(L"App1"),
            true,
            std::wstring(L""),
            std::wstring(L"ParentService"),
            true,
            std::move(CreateMetrics(L"CPU/1/1/1")),
            FABRIC_MOVE_COST_LOW,
            false));


        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(7), std::wstring(L"ParentService"), 0, CreateReplicas(L"P/1/B"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(13), std::wstring(L"IrrelevantService"), 0, CreateReplicas(L"P/1/B"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(7), std::wstring(L"ParentService"), 1, CreateReplicas(L"P/1"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        // This one can cause problems.
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"CPU", 10, 10));

        plb.ProcessPendingUpdatesPeriodicTask();

        // This update can assert if reserved load is miscalculated earlier.
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"CPU", 8, 8));
        plb.ProcessPendingUpdatesPeriodicTask();

        // This update can assert if reserved load is miscalculated earlier.
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"S/0/V,P/1/BP"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
    }

    void Cases::AppGroupsDownNodeScaleout()
    {
        std::wstring testName = L"AppGroupsDownNodeScaleout";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"", L"", std::map<std::wstring, std::wstring>(), L"", false));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"", std::map<std::wstring, std::wstring>(), L"", true));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
             L"App1",
             1,
             1,
             CreateApplicationCapacities(wformatString(L""))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1", false), 0));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::AppGroupsPlacementWithViolation()
    {
        std::wstring testName = L"AppGroupsPlacementWithViolation";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"", L"", std::map<std::wstring, std::wstring>(), L""));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"", std::map<std::wstring, std::wstring>(), L""));
        plb.UpdateNode(CreateNodeDescription(2, L"", L"", std::map<std::wstring, std::wstring>(), L""));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            1,
            CreateApplicationCapacities(wformatString(L""))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add primary 0|1", value))) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");
    }

    void Cases::AppGroupsDownNodeAppCapacity()
    {
        std::wstring testName = L"AppGroupsDownNodeAppCapacity";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"", L"", std::map<std::wstring, std::wstring>(), L"", false));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"", std::map<std::wstring, std::wstring>(), L"", true));


        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            2,
            2,
            CreateApplicationCapacities(wformatString(L"CPU/10000/500/0"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/300/100")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/300/100")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0,S/1"), 0));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::AppGroupsReservationSBAndShouldDisappear()
    {
        std::wstring testName = L"AppGroupsReservationSBAndShouldDisappear";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"", L"", std::map<std::wstring, std::wstring>(), L"CPU/1000"));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"", std::map<std::wstring, std::wstring>(), L"CPU/1000"));
        plb.UpdateNode(CreateNodeDescription(2, L"", L"", std::map<std::wstring, std::wstring>(), L"CPU/300"));
        plb.UpdateNode(CreateNodeDescription(3, L"", L"", std::map<std::wstring, std::wstring>(), L"CPU/300"));
        plb.UpdateNode(CreateNodeDescription(4, L"", L"", std::map<std::wstring, std::wstring>(), L"CPU/1000"));


        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            4,
            CreateApplicationCapacities(wformatString(L"CPU/10000/100000/400"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/2,S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0,SB/2,S/3/V"), 0));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //we cannot fix violation on node 2 because we would need to move both replicas in order to remove reservation
        //but SB replicas are not moveable
        //on node 3 we can because should disappear replicas do not carry reservation
        
        bool justFixingViolation = (CountIf(actionList, ActionMatch(L"0 move secondary 3=>1|4", value)) == 1);
        bool fixingAndBalancing = (CountIf(actionList, ActionMatch(L"0 move secondary 3=>0", value)) == 1 && CountIf(actionList, ActionMatch(L"0 move primary 0=>1|4", value)) == 1);
        bool isOk = justFixingViolation || fixingAndBalancing;
        expect(isOk) << fatal;
    }

    void Cases::AppGroupsReservationNewReplicaViolation()
    {
        std::wstring testName = L"AppGroupsReservationNewReplicaViolation";
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"", L"", std::map<std::wstring, std::wstring>(), L"CPU/1000"));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"", std::map<std::wstring, std::wstring>(), L"CPU/1000"));
        plb.UpdateNode(CreateNodeDescription(2, L"", L"", std::map<std::wstring, std::wstring>(), L"CPU/500"));
        plb.UpdateNode(CreateNodeDescription(3, L"", L"", std::map<std::wstring, std::wstring>(), L"CPU/1000"));


        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            4,
            CreateApplicationCapacities(wformatString(L"CPU/10000/100000/600"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/2"), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/2"), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3,S/2/B"), 1));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(5u == actionList.size()) << fatal;
        expect(5u == CountIf(actionList, ActionMatch(L"0|1|2 add secondary 0|1|3", value))) << fatal;

        fm_->Clear();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/2,S/1,S/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/2,S/1,S/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/3,S/2/B,S/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        //violation cannot be fixed because IB replica cannot be moved but it still carries reservation
        expect(0u == actionList.size()) << fatal;
    }
    void Cases::ReallyBigPartitionLoadTest()
    {
        std::wstring testName = L"ReallyBigPartitionLoadTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 30);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0, L"Metric1/30"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"SurprizeMetric/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Small load
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"SurprizeMetric", 10, 10));

        // Big load
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService", L"SurprizeMetric", INT_MAX / 4, INT_MAX / 4));

        // Bigger load
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService", L"SurprizeMetric", INT_MAX / 2, INT_MAX / 2));

        // Really big load
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(3, L"TestService", L"SurprizeMetric", INT_MAX, INT_MAX));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService", L"SurprizeMetric", INT_MAX, INT_MAX));

        plb.ProcessPendingUpdatesPeriodicTask();
        // No testing here - if PLB does not assert in update load calls above we're good!
    }

    void Cases::ReservedLoadBasicTest()
    {
        std::wstring testName = L"ReservedLoadBasicTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        // App capacity: [total, perNode, reserved] - total reserved capacity: 60
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"SurprizeMetric/100/50/10")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"SurprizeMetric/1.0/10/10,StrangeMetric/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 0, 0);
        VerifyReservedCapacityAndLoad(L"StrangeMetric", 0, 0);

        // Add one metric to capacity and check reservation.
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"SurprizeMetric/100/50/10")));
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 10, 10);
        VerifyReservedCapacityAndLoad(L"StrangeMetric", 0, 0);

        // Add different metric to capacity and remove the first one
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"StrangeMetric/100/50/10")));
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 0, 0);
        VerifyReservedCapacityAndLoad(L"StrangeMetric", 10, 10);

        // Now add both metrics with reservation 0 in metric list
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"StrangeMetric/100/50/0,SurprizeMetric/100/50/0")));
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 0, 0);
        VerifyReservedCapacityAndLoad(L"StrangeMetric", 0, 0);

        // Increase reservation to be smaller than total load and check
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"StrangeMetric/100/50/5,SurprizeMetric/100/50/3")));
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 3, 3);
        VerifyReservedCapacityAndLoad(L"StrangeMetric", 5, 5);

        // Increase both to be greater than total load and check
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"StrangeMetric/100/50/15,SurprizeMetric/100/50/13")));
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 13, 10);
        VerifyReservedCapacityAndLoad(L"StrangeMetric", 15, 10);

        // Remove minimum nodes and check that reservation is zero
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"StrangeMetric/100/50/15,SurprizeMetric/100/50/13")));
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 0, 0);
        VerifyReservedCapacityAndLoad(L"StrangeMetric", 0, 0);

        // Again: Increase both to be greater than total load and check
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"StrangeMetric/100/50/15,SurprizeMetric/100/50/13")));
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 13, 10);
        VerifyReservedCapacityAndLoad(L"StrangeMetric", 15, 10);

        // Minimum nodes remain > 0, but metrics are removed
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"")));
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 0, 0);
        VerifyReservedCapacityAndLoad(L"StrangeMetric", 0, 0);
    }

    void Cases::ReservedLoadAboveAndBelow()
    {
        // Create AppGroup with reservation, and to add FTs with enough load to reach the reservation
        // Then, to change one FT so that it (internally) we remove it and re-add it again.
        // Next, add one FT to go over the reservation.
        // Finally remove two of them to go under the reservation.
        // Purpose: stress internal structures in ServiceDomain to make sure that load sums do not go under zero and we do not assert.
        std::wstring testName = L"ReservedLoadAboveAndBelow";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        // App capacity: [total, perNode, reserved] - total reserved capacity: 60
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"SurprizeMetric/100/50/30")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"SurprizeMetric/1.0/10/10")));

        // Application load: 20, reserved load used: 20
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 60, 20);

        // Application load: 40, reserved load used: 40
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 60, 40);

        // Application load: 60, reserved load used: 60
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 60, 60);

        // Application load: 60, reserved load used: 60
        // Internally, we will reduce application load to 40 and increase reserved load to 20 as an intermediate step
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 1, CreateReplicas(L"S/0,P/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 60, 60);

        // Application load: 80, reserved load used: 60
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 60, 60);

        // Delete FT: Application load: 60, reserved load used: 60
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService")));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 60, 60);

        // Delete FT: Application load: 40, reserved load used: 40
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService")));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 60, 40);
    }

    void Cases::ReservedLoadWithApplicationUpdate()
    {
        std::wstring testName = L"ReservedLoadWithApplicationUpdate";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        // App capacity: [total, perNode, reserved] - total reserved capacity: 60
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes -- no reservation!
            2,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService",
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"SurprizeMetric/1.0/10/10")));

        // Application load: 20, reserved load used: 20
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 0, 0);

        // Application load: 40, reserved load used: 40
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 0, 0);

        // Application load: 60, reserved load used: 60
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();
        VerifyReservedCapacityAndLoad(L"SurprizeMetric", 0, 0);

        // Reserved load goes to 60
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"SurprizeMetric/100/50/30")));

        // Application load: 60, reserved load used: 60
        // Internally, we will reduce application load to 40 and increase reserved load to 20 as an intermediate step
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 1, CreateReplicas(L"S/0,P/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Application load: 80, reserved load used: 60
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Delete FT: Application load: 60, reserved load used: 60
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService")));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Delete FT: Application load: 40, reserved load used: 40
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService")));
        plb.ProcessPendingUpdatesPeriodicTask();

        // No testing here - if PLB does not assert in Update FT calls above we're good!
    }

    void Cases::ReservedLoadWithDefragmentation()
    {
        std::wstring testName = L"ReservedLoadWithDefragmentation";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        std::wstring metricName = L"AppGroups_Defrag";

        // Defragmentation is on
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(metricName, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        for (int nodeNum = 0; nodeNum < 9; nodeNum++)
        {
            plb.UpdateNode(CreateNodeDescription(nodeNum));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        for (int numFU = 0; numFU < 1; numFU++)
        {
            std::wstring serviceName = wformatString("{0}_Service_{1}", applicationName, numFU);
            plb.UpdateService(CreateServiceDescriptionWithApplication(
                std::wstring(serviceName),
                L"TestType",
                std::wstring(applicationName),
                true,
                CreateMetrics(wformatString("{0}/1.0/4/4", metricName))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(numFU), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,S/2"), 0));
        }

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyReservedCapacityAndLoad(metricName, 0, 0);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            6,  // MinimumNodes
            9,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/2700/300/200", metricName))));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyReservedCapacityAndLoad(metricName, 1200, 12);
    }

    //
    // Testing of application updates
    //
    void Cases::ApplicationUpdateWithReservation()
    {
        std::wstring testName = L"ApplicationUpdateWithReservation";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        std::wstring metricName = L"MyMetric";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Total cluster capacity is 200
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, wformatString("{0}/100", metricName)));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, wformatString("{0}/100", metricName)));

        plb.ProcessPendingUpdatesPeriodicTask();
        ErrorCode error;

        std::wstring applicationName = wformatString("{0}_BadApplication", testName);
        // Total capacity = 600, Max node capacity = 300, Reservation capacity = 200
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/600/300/200", metricName))));
        // This creation should not pass
        expect(error.ReadValue() == ErrorCodeValue::InsufficientClusterCapacity) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 0, -1);

        applicationName = wformatString("{0}_GoodApplication", testName);
        // No reservation because MinimumNodes == 0
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/600/300/200", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 0, -1);

        // No reservation because there are no capacities
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"")));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 0, -1);

        // Total capacity == 200, MaxNodeCapacity == 100, NodeReservation == 50
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/50", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 100, -1);

        // Total capacity == 200, MaxNodeCapacity == 100, NodeReservation == 70 (INCREASE)
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/70", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 140, -1);

        // Total capacity == 200, MaxNodeCapacity == 100, NodeReservation == 100 (AT LIMIT)
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/100", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 200, -1);

        std::wstring anotherApplicationName = wformatString("{0}_AnotherApplication", testName);
        // Total capacity == 200, MaxNodeCapacity == 100, NodeReservation == 50 (no space)
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            anotherApplicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/70", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::InsufficientClusterCapacity) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 200, -1);

        // Total capacity == 200, MaxNodeCapacity == 100, NodeReservation == 50 (Reduced)
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/50", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 100, -1);

        // Total capacity == 200, MaxNodeCapacity == 100, NodeReservation == 50 (AT LIMIT)
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            anotherApplicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/50", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 200, -1);
    }


    void Cases::ApplicationUpdateWithOutsideService()
    {
        std::wstring testName = L"ApplicationUpdateWithOutsideService";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        std::wstring metricName = L"MyMetric";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Total cluster capacity is 200
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, wformatString("{0}/100", metricName)));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, wformatString("{0}/100", metricName)));

        plb.ProcessPendingUpdatesPeriodicTask();

        // One outside service and a FT that will use 100 load total
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<Federation::NodeId>()));
        std::wstring serviceName = wformatString("{0}_OutsideService", testName);
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName),
            L"TestType",
            std::wstring(L""),
            true,
            CreateMetrics(wformatString("{0}/1.0/50/50", metricName))));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        ErrorCode error;

        std::wstring applicationName = wformatString("{0}_BadApplication", testName);
        // Total capacity = 200, Max node capacity = 100, Reservation capacity = 160
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/80", metricName))));
        // This creation should not pass
        expect(error.ReadValue() == ErrorCodeValue::InsufficientClusterCapacity) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 0, 0);

        // Application with 100 reserved load should pass
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/50", metricName))));
        // This creation should not pass
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 100, 0);

        // Try to increase reservation to 120 and expect failure
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/60", metricName))));
        // This creation should not pass
        expect(error.ReadValue() == ErrorCodeValue::InsufficientClusterCapacity) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 100, 0);

        // Decrease reservation to 20
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/10", metricName))));
        // This creation should not pass
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 20, 0);
    }

    void Cases::PlacementWithAppGroupReservation()
    {
        std::wstring testName = L"PlacementWithAppGroupReservation";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int nodeId = 0; nodeId < 3; ++nodeId)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(nodeId, L"M1/100,M2/100,M3/100"));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes
            10,  // MaximumNodes
            CreateApplicationCapacities(L"M1/1000/80/80,M2/1000/80/80")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            0,  // MinimumNodes
            10,  // MaximumNodes
            CreateApplicationCapacities(L"M1/1000/80/80,M2/1000/80/80")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App3",
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"")));


        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App4",
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"M3/1.0/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App2", true, CreateMetrics(L"M3/1.0/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType", L"App3", true, CreateMetrics(L"M1/1.0/10/10,M3/1.0/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService4", L"TestType", L"App4", true, CreateMetrics(L"M2/1.0/10/10,M3/1.0/1/1")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1,S/0,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService4"), 0, CreateReplicas(L""), 1));

        // There is no place to add new replicas because of reservation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::ConstraintCheckScaleoutCountZero()
    {
        std::wstring testName = L"ConstraintCheckScaleoutCountZero";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/50/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/30/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
    }

    void Cases::ConstraintCheckStandBy()
    {
        std::wstring testName = L"ConstraintCheckStandBy";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/50/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/30/30")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/30/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,SB/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1,S/3"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == CountIf(actionList, ActionMatch(L"1 move primary 1=>2", value))) << fatal;
    }

    void Cases::ConstraintCheckStandBy1()
    {
        std::wstring testName = L"ConstraintCheckStandByAndPrimaryOnTheSameNode";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/50/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestType",
            L"App1",
            true,
            CreateMetrics(L"CPU/1/30/30")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestType",
            L"App1",
            true,
            CreateMetrics(L"CPU/1/30/20")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(L"TestService1"),
            0, CreateReplicas(L"P/0,SB/1,SB/2"),
            0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(L"TestService2"),
            0,
            CreateReplicas(L"P/0,SB/1,SB/2"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == CountIf(actionList, ActionMatch(L"0 move primary 0=>1|2|3", value))) << fatal;
    }

    void Cases::ScaleoutViolationWithStandByTest()
    {
        std::wstring testName = L"ScaleoutViolationWithStandByTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));


        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);
        std::wstring otherServiceName = wformatString("{0}_OtherService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            1,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/100/100/100")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/100/100")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            otherServiceName,
            L"TestType",
            std::wstring(L""),
            true,
            CreateMetrics(L"CPU/1.0/50/50")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(applicationServiceName), 0, CreateReplicas(L"P/0, SB/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 move primary 0=>1", value))) << fatal;
    }

    void Cases::ConstraintCheckWithAppGroupReservation()
    {
        std::wstring testName = L"ConstraintCheckWithAppGroupReservation";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int nodeId = 0; nodeId < 2; ++nodeId)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(nodeId, L"M1/100,M3/100"));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"M1/1000/80/80")));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"M3/1/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App2", true, CreateMetrics(L"M1/1/15/15,M3/1/1/1")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType", L"App2", true, CreateMetrics(L"M1/1/15/15,M3/1/1/1")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;

    }

    void Cases::AppGroupsUpgradeNegativeLoadDiff()
    {
        std::wstring testName = L"AppGroupsUpgradeNegativeLoadDiff";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/500"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/200/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/50/100")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/100/100")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1,S/2"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        upgradingFlag_.SetUpgrading(true);

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0/I,S/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
    }

    void Cases::AppGroupsPlacementClosureTest1()
    {
        //this test is testing that we respect scaleout and app capacity even if not all of the partitions are in the closure during placement
        std::wstring testName = L"AppGroupsPlacementClosureTest1";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"CPU/500"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            3,
            CreateApplicationCapacities(wformatString(L"CPU/1000/300/0"))));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            1,
            3,
            CreateApplicationCapacities(wformatString(L"CPU/1000/500/350"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/300/150")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/150/150")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType", L"App2", true, CreateMetrics(L"")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/2,S/1,S/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        //node 3 is not good due to scaleout
        //node 2 is not good due to node app capacity
        //node 1 is not good due to node capacity because of reservation
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add primary 0", value))) << fatal;
    }

    void Cases::AppGroupsPlacementClosureTest2()
    {
        //this test is testing whether we respect max app capacity with more than 1 metric and scaleout
        std::wstring testName = L"AppGroupsPlacementClosureTest2";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/1000,Memory/1000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/1000,Memory/1000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/1000,Memory/1000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"CPU/600,Memory/1000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"CPU/500,Memory/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(5, L"CPU/1000,Memory/1000"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/1000/100000/0,Memory/1100/1000000/0"))));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            0,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/10000/1000/100,Memory/10000/1000/50"))));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App3",
            0,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/10000/1000/50,Memory/10000/1000/0"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/100/100,Memory/1/100/100")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App2", true, CreateMetrics(L"CPU/1/0/0,Memory/1/500/0")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType", L"App3", true, CreateMetrics(L"CPU/1/350/350,Memory/1/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/2,S/3,S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/4,S/1,S/2,S/3,S/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 4));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 4));

        fm_->RefreshPLB(Stopwatch::Now());

        //we can only place 5 replicas due to the limit on max CPU usage
        //node 5 is bad due to scaleout, node 4 and 3 due to node capacity
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(5u == actionList.size()) << fatal;
        expect(5u == CountIf(actionList, ActionMatch(L"4|5 add * 0|1|2", value))) << fatal;
    }

    void Cases::AppGroupsPartialConstraintCheck1()
    {
        //this test is verifying that partial constraint check closure is correctly expanded with all partitions of an app when needed
        std::wstring testName = L"AppGroupsPartialConstraintCheck1";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/500"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            1,
            CreateApplicationCapacities(wformatString(L""))));
        std::set<NodeId> blockList1;
        std::set<NodeId> blockList2;
        blockList1.insert(CreateNodeId(0));
        blockList1.insert(CreateNodeId(1));
        blockList2.insert(CreateNodeId(0));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            5,
            5,
            CreateApplicationCapacities(wformatString(L""))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType2"), std::set<NodeId>(blockList1)));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType3"), std::set<NodeId>(blockList2)));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType1", L"App1", true, CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType3", L"", true, CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService3", L"TestType3", true, L"TestService2", CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService4", L"TestType3", L"App2", true, CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService5", L"TestType1", L"App2", true, CreateMetrics(L"")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService4"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService5"), 0, CreateReplicas(L"P/0"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyPLBAction(plb, L"ConstraintCheck");
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        //we cannot fix affinity
        //we need this to enforce a partial constraint check closure
        expect(0u == actionList.size()) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService6", L"TestType2", L"App1", true, CreateMetrics(L"")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService6"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            1,
            1,
            CreateApplicationCapacities(wformatString(L""))));

        fm_->Clear();
        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinConstraintCheckInterval);
        VerifyPLBAction(plb, L"ConstraintCheck");
        actionList = GetActionListString(fm_->MoveActions);
        //we can only fix scaleout of app1 by moving the old FT, we need to be sure that both are in the closure
        expect(1u == CountIf(actionList, ActionMatch(L"0 move primary 0=>1", value))) << fatal;
        //the app2 is now in violation due to scaleout, we can only fix by moving service5
        expect(1u == CountIf(actionList, ActionMatch(L"4 move primary 0=>1", value))) << fatal;
    }

    void Cases::AppGroupsPartialConstraintCheck2()
    {
        //this test is verifying that we properly expand the closure and detect node capacity violations when we have reservation
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        std::wstring testName = L"AppGroupsPartialConstraintCheck2";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"CPU/4000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"CPU/4000"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/100000/100000/400"))));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            5,
            5,
            CreateApplicationCapacities(wformatString(L""))));
        std::set<NodeId> blockList1;
        std::set<NodeId> blockList2;
        blockList1.insert(CreateNodeId(1));
        blockList1.insert(CreateNodeId(2));
        blockList1.insert(CreateNodeId(3));
        blockList1.insert(CreateNodeId(4));
        blockList2.insert(CreateNodeId(0));
        blockList2.insert(CreateNodeId(2));
        blockList2.insert(CreateNodeId(3));
        blockList2.insert(CreateNodeId(4));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>(blockList1)));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType2"), std::set<NodeId>(blockList2)));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType3"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType1", L"", true, CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType2", true, L"TestService1", CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType3", L"", true, CreateMetrics(L"CPU/1.0/100/100")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService4", L"TestType3", L"App1", true, CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService5", L"TestType3", L"App2", true, CreateMetrics(L"")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService4"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService5"), 0, CreateReplicas(L"P/1,S/2"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyPLBAction(plb, L"ConstraintCheck");
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        //we cannot fix affinity
        expect(0u == actionList.size()) << fatal;

        std::map<NodeId, unsigned int> newLoads;
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService3", L"CPU", 200, newLoads));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            5,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/100000/100000/600"))));
        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->Clear();
        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinConstraintCheckInterval);
        VerifyPLBAction(plb, L"ConstraintCheck");
        actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        //we are in violation on node 0 because load is 200 + 400
        expect(1u == CountIf(actionList, ActionMatch(L"2|3 move primary 0=>*", value))) << fatal;
        //on node 1 and 2 we are in violation due to reservation
        expect(2u == CountIf(actionList, ActionMatch(L"4 move * 1|2=>3|4", value))) << fatal;
    }

    void Cases::AppGroupsUpgradeNodeCapacity()
    {
        std::wstring testName = L"AppGroupsNodeCapacity";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/500,Memory/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/500,Memory/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/500,Memory/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"CPU/500,Memory/500"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/1000/200/0,Disc/1000/200/0"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/100/100,Memory/1/200/200")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/150/100")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0,S/1,S/2"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        upgradingFlag_.SetUpgrading(true);

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0/I,S/1,S/2"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //we can only swap to node 1 since swapping to node 2 would cause application capacity constraint violation
        expect(1u == CountIf(actionList, ActionMatch(L"1 swap primary 0<=>1", value))) << fatal;
    }

    void Cases::AppGroupsUpgradeDifferentApps()
    {
        std::wstring testName = L"AppGroupsUpgradeDifferentApps";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/500,Memory/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/500,Memory/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/500,Memory/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"CPU/500,Memory/500"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/1000/200/0"))));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            1,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/1000/200/0"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/150/100")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App2", true, CreateMetrics(L"CPU/1/150/100")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2,S/1"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        upgradingFlag_.SetUpgrading(true);

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0/I,S/1"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/2/I,S/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //App2 should not prevent App1 upgrade due to node capacity and vice verca
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 swap primary 2<=>1", value))) << fatal;
    }

    void Cases::AppGroupsUpgradeShouldDisappear()
    {
        std::wstring testName = L"AppGroupsUpgradeShouldDisappear";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(RelaxCapacityConstraintForUpgrade, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/500,Memory/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/500,Memory/500"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/500,Memory/500"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/1000/450/0"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/150/100")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/150/100")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/2,S/1"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        upgradingFlag_.SetUpgrading(true);

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0/I,S/1"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0/I,S/1"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/2,S/1/D"), 0));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //should disappear replicas should also be considered therefore we can promote only a single replica
        expect(1u == actionList.size()) << fatal;
    }

    void Cases::AppGroupsAffinityBasicUpgradeTest()
    {
        std::wstring testName = L"AppGroupsAffinityBasicUpgradeTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(CheckAlignedAffinityForUpgrade, bool, true);
        PLBConfigScopeChange(RelaxCapacityConstraintForUpgrade, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/1000,Memory/1000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/1000,Memory/1000"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            10,
            CreateApplicationCapacities(wformatString(L"Memory/1000/400/0"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"Memory/1/200/150")));
        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(L"TestService2", L"TestType", true, L"App1", L"TestService1", CreateMetrics(L"Memory/1/250/200")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0,S/1"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        upgradingFlag_.SetUpgrading(true);

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0/I,S/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //we cannot promote both to node 1 due to capacity violation
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::AppGroupsAffinityBothInUpgrade()
    {
        std::wstring testName = L"AppGroupsAffinityBothInUpgrade";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(CheckAlignedAffinityForUpgrade, bool, true);
        PLBConfigScopeChange(RelaxCapacityConstraintForUpgrade, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"Memory/2000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"Memory/2000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"Memory/2000"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            10,
            CreateApplicationCapacities(wformatString(L"Memory/1000/200/0"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"Memory/1/150/50")));
        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(L"TestService2", L"TestType", true, L"App1", L"TestService1", CreateMetrics(L"Memory/1/100/50")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2,S/1"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        upgradingFlag_.SetUpgrading(true);

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0/I,S/1"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/2/I,S/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //we can promote only a child or parent here
        //affinity check is best effort
        expect(1u == actionList.size()) << fatal;
    }

    void Cases::AppGroupsAffinityAdvancedUpgradeTest()
    {
        std::wstring testName = L"AppGroupsAffinityAdvancedUpgradeTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(CheckAlignedAffinityForUpgrade, bool, true);
        PLBConfigScopeChange(RelaxCapacityConstraintForUpgrade, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/2000,Memory/2000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/2000,Memory/2000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/2000,Memory/2000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"CPU/2000,Memory/2000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"CPU/2000,Memory/2000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(5, L"CPU/2000,Memory/2000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(6, L"CPU/2000,Memory/2000"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            10,
            CreateApplicationCapacities(wformatString(L"CPU/1000/400/0"))));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App2",
            1,
            10,
            CreateApplicationCapacities(wformatString(L"CPU/1000/350/0,Memory/1000/600/0"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/200/100,Memory/1/200/200")));
        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(L"TestService2", L"TestType", true, L"App1", L"TestService1", CreateMetrics(L"CPU/1/150/100,Memory/1/200/200")));
        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(L"TestService3", L"TestType", true, L"App2", L"TestService1", CreateMetrics(L"CPU/1/150/100,Memory/1/250/200")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService4", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/100/100,Memory/1/200/200")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService5", L"TestType", L"App2", true, CreateMetrics(L"CPU/1/250/250")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService6", L"TestType", L"App2", true, CreateMetrics(L"CPU/1/100/100,Memory/1/200/200")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1,S/2,S/3,S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0,S/1,S/2,S/3,S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0,S/1,S/2,S/3,S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService4"), 0, CreateReplicas(L"P/6,S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService5"), 0, CreateReplicas(L"P/5,S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService6"), 0, CreateReplicas(L"P/5,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(6), std::wstring(L"TestService6"), 0, CreateReplicas(L"P/6,S/2"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        upgradingFlag_.SetUpgrading(true);

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0/I,S/1,S/2,S/3,S/4"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //we can only swap to node 1
        //app2 is violating node2 for memory, app2 is violating node3 for cpu and app1 is violating node4 for cpu when promoting both parent and child
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 swap primary 0<=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 swap primary 0<=>1", value))) << fatal;
    }

    void Cases::AppGroupsMetricConnectionsTest()
    {
        //this test has no verify(), it should simply avoid causing an assert...
        std::wstring testName = L"AppGroupsMetricConnectionsTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        std::wstring metricName = L"MyMetric";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Just so that we have non-zero nodes...
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, wformatString("{0}/100", metricName)));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        //Update Min nodes only
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/8/16/64,{1}/1024/4096/16384", L"CPU", L"Memory"))));

        //Update Max Nodes
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/8/16/64,{1}/1024/4096/16384", L"CPU", L"Memory"))));

        //Update Capacities
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/1024/4096/16384", L"Memory"))));

        //Clear Capacities
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        //change all
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            2,  // MinimumNodes
            4,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/200/100/50", metricName))));

        //remove all
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        //Delete Application
        plb.DeleteApplication(applicationName);
    }

    void Cases::ScaleoutConstraintReplicaStateNoneDropped()
    {
        std::wstring testName = L"ScaleoutConstraintReplicaStateNoneDropped";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService",
            L"TestType",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, S/1, N/2, D/3"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        //there is one None and one Dropped replica so it should not violate scaleout constraint
        VerifyPLBAction(plb, L"NoActionNeeded");
    }

    void Cases::AppGroupsPlacementWithReservation()
    {
        // Scenario: replica can't be placed because reservation that it carries can't fit anywhere
        // Node 0: Capacity of 100, no load on it
        // Node 1: Capacity of 100, load of 10 from external service
        // Replica that needs to be placed has load of 10, and application has reservation of 100 - so only node 0
        std::wstring testName = L"AppGroupsPlacementWithReservation";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring outsideServiceName = wformatString("{0}_OutsideService", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/500/100")));

        // Add one application that will have metric, but no services - just to make sure that noting asserts.
        // Potential problem is when calculating global metric indices for this application because no service has them.
        std::wstring irrelevantApplicationName = wformatString("{0}_IrrelevantApplication", testName);
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            irrelevantApplicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"IrrelevantCPU/1000/500/100")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/10/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            outsideServiceName,
            L"TestType",
            std::wstring(L""),
            true,
            CreateMetrics(L"CPU/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(outsideServiceName), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(applicationServiceName), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Node 1 can't accept replica because it does not have capacity to accept reservation of 100
        expect(1u == CountIf(actionList, ActionMatch(L"1 add primary 0", value))) << fatal;
    }

    void Cases::AppGroupsPlacementWithReservationMultipleReplicasCantPlaceTest()
    {
        // Scenario: reservation is equal to node capacity, some replicas can fit, one cant
        std::wstring testName = L"AppGroupsPlacementWithReservationMultipleReplicasCantPlaceTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/500/100")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/30/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(applicationServiceName), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(applicationServiceName), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(applicationServiceName), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(applicationServiceName), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Node 1 can't accept replica because it does not have capacity to accept reservation of 100
        expect(3u == CountIf(actionList, ActionMatch(L"* add primary 0", value))) << fatal;
    }

    void Cases::AppGroupsPlacementWithReservationAndMetricWithoutService()
    {
        // Scenario: Application has capacity and reservation for metric CPU, but its only service reports only metric Memory.
        std::wstring testName = L"AppGroupsPlacementWithReservationAndMetricWithoutService";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/500/150")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"Memory/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(applicationServiceName), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Node 1 can't accept replica because it does not have capacity to accept reservation of 100
        expect(1u == CountIf(actionList, ActionMatch(L"0 add primary 0", value))) << fatal;
    }

    void Cases::AppGroupsPlacementWithReservationCantPlace()
    {
        // Scenario: 1 app with 1 service and 1 replica. Replica load is 10, but reservation is 100.
        // Node capacity is 90, so we can't place the replica.
        std::wstring testName = L"AppGroupsPlacementWithReservationCantPlace";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/90"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring serviceName = wformatString("{0}_Service", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/500/100")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            serviceName,
            L"TestType",
            applicationName,
            true,
            CreateMetrics(L"CPU/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::AppGroupsPlacementMultipleAppsWithReservationCantPlace()
    {
        // Scenario: 2 applications, each with same reservation that is not used.
        // Node capacity is enough to fit both applications with 1 service each and reservation
        // We can't place new service in either aplication because it would have to increase load so that it can't be placed.
        std::wstring testName = L"AppGroupsPlacementMultipleAppsWithReservationCantPlace";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring application1Name = wformatString("{0}_Application1", testName);
        std::wstring service11Name = wformatString("{0}_Service11", testName);
        std::wstring service12Name = wformatString("{0}_Service12", testName);
        std::wstring application2Name = wformatString("{0}_Application2", testName);
        std::wstring service21Name = wformatString("{0}_Service21", testName);
        std::wstring service22Name = wformatString("{0}_Service22", testName);


        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            application1Name,
            0,  // MinimumNodes - no reservation
            1,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/100/100/50")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            application2Name,
            0,  // MinimumNodes - no reservation
            1,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/100/100/50")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            service11Name,
            L"TestType",
            application1Name,
            true,
            CreateMetrics(L"CPU/1.0/30/30")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            service12Name,
            L"TestType",
            application1Name,
            true,
            CreateMetrics(L"CPU/1.0/30/30")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            service21Name,
            L"TestType",
            application2Name,
            true,
            CreateMetrics(L"CPU/1.0/30/30")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            service22Name,
            L"TestType",
            application2Name,
            true,
            CreateMetrics(L"CPU/1.0/30/30")));

        // Application 1 reserves 50, uses 30 
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(service11Name), 0, CreateReplicas(L"P/0"), 0));
        // Application 1 reserves 50, uses 30.
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(service21Name), 0, CreateReplicas(L"P/0"), 0));

        // Two services with new replicas
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(service12Name), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(service22Name), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::AppGroupsPlacementWithReservationMultipleReplicasTest()
    {
        // Scenario: Placing a new replica on nodes that have reserved load, and new replica fits into it.
        // Both nodes have capacity of 100 for metric CPU, application has reservation of 100 for metric CPU.
        // FT 0 has one replica on node 0 (load 10, reserving 100 load), and needs one extra replica (load 10).
        // FT 1 does not have replicas and needs two extra replicas (both with load 100).
        // After placing everything we should have reservation of 100 and load of 20 on both nodes.
        std::wstring testName = L"AppGroupsPlacementWithReservationMultipleReplicasTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/500/100")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(applicationServiceName), 0, CreateReplicas(L"P/0"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(applicationServiceName), 0, CreateReplicas(L""), 2));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
        expect(2u == CountIf(actionList, ActionMatch(L"1 add * 0|1", value))) << fatal;
    }

    void Cases::AppGroupsPlacementWithPartialReservationTest()
    {
        // Scenario: Placing a new replica on nodes that have reserved load, and new replica will use part of reservation.
        // Both nodes have capacity of 100 for metric CPU, application has reservation of 90 for metric CPU.
        // FT 0 has one replica on node 0 (load 5, reserving 90 load), and one replica on node 1 (load 60, reserving 90).
        // FT 1 has default load of 95 and needs 2 replicas: we can place only on node 0
        std::wstring testName = L"AppGroupsPlacementWithPartialReservationTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/500/90")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/95/95")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(applicationServiceName), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(applicationServiceName), 0, CreateReplicas(L""), 2));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, applicationServiceName, L"CPU", 5, 60));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add primary 0", value))) << fatal;
    }

    void Cases::AppGroupsPlacementWithStandByAndReservationTest()
    {
        std::wstring testName = L"AppGroupsPlacementWithStandByAndReservationTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);
        std::wstring otherServiceName = wformatString("{0}_OtherService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            1,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/100/100/100")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/50/50")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            otherServiceName,
            L"TestType",
            std::wstring(L""),
            true,
            CreateMetrics(L"CPU/1.0/50/50")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(applicationServiceName), 0, CreateReplicas(L"SB/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(otherServiceName), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::AppGroupsCapacityViolationWithStandByAndReservationTest()
    {
        // Scenario: application is on node 0, replicas report no load, but reservation violates.
        // There is a standby replica on the node that can't be moved, so reservation will remain on node 0.
        // Expectation: we should not move anything from this application.
        std::wstring testName = L"AppGroupsCapacityViolationWithStandByAndReservationTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        // Only one attempt should be enough to resolve the only violation that we have because there are 2 nodes.
        PLBConfigScopeChange(ConstraintCheckSearchTimeout, Common::TimeSpan, Common::TimeSpan::FromSeconds(0));

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/50"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/500"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);
        std::wstring outsideServiceName = wformatString("{0}_OutsideService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/200/100/100")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/0/0")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            outsideServiceName,
            L"TestType",
            std::wstring(L""),
            true,
            CreateMetrics(L"CPU/1.0/120/120")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(applicationServiceName), 0, CreateReplicas(L"SB/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(applicationServiceName), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(outsideServiceName), 0, CreateReplicas(L"P/0"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 move primary 0=>1", value))) << fatal;
        VerifyPLBAction(plb, L"ConstraintCheck");
    }

    void Cases::AppGroupsDropWithReservationTest()
    {
        // Scenario: we need to drop a replica of a service when application has reservation.
        // Checks that structures will be updated correctly when one of nodes in the movement is nullptr.
        std::wstring testName = L"AppGroupsDropWithReservationTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);


        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/300/100/100")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(applicationServiceName), 0, CreateReplicas(L"P/0,S/1,S/2"), -1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 drop secondary *", value))) << fatal;
    }

    void Cases::AppGroupsUpgradeSwapWithReservationTest()
    {
        // Scenario: Swapping a primary with higher load to a secondary with lower load when reservation is equal to node capacity.
        // FT 0 has a primary on node 0 (load 100, reservation 100), and one secondary on node 1 (load 50, reservation 100).
        // FT 1 has default load of 95 and needs 2 replicas: we can place only on node 0
        std::wstring testName = L"AppGroupsUpgradeSwapWithReservationTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);
        PLBConfigScopeChange(RelaxCapacityConstraintForUpgrade, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::wstring applicationServiceName = wformatString("{0}_ApplicationService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/200/100/100")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            applicationServiceName,
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/100/50")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(applicationServiceName), 0, CreateReplicas(L"P/0/I,S/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
    }

    void Cases::AppGroupsReservedLoadMoveBasicTest()
    {
        // Scenario: 2 applications, both with reservation of 100, with one replica each placed on node 0.
        // Node 0 has capacity, but replicas are in affinity violation so they need to be moved to node 1.
        // Node 1 has the parent replica, but does not have capacity to accept both reservations.
        std::wstring testName = L"AppGroupsReservedLoadMoveBasicTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::wstring application1Name = wformatString("{0}_Application1", testName);
        std::wstring service1Name = wformatString("{0}_Service1", testName);
        std::wstring application2Name = wformatString("{0}_Application2", testName);
        std::wstring service2Name = wformatString("{0}_Service2", testName);
        std::wstring parentServiceName = wformatString("{0}_ParentService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            application1Name,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/500/60")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            application2Name,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/1000/500/60")));

        // Add one application that will have metric, but no services - just to make sure that noting asserts.
        // Potential problem is when calculating global metric indices for this application because no service has them.
        std::wstring irrelevantApplicationName = wformatString("{0}_IrrelevantApplication", testName);
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            irrelevantApplicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"IrrelevantCPU/1000/500/100")));

        plb.UpdateService(CreateServiceDescription(parentServiceName, L"TestType", true));

        plb.UpdateService(ServiceDescription(std::wstring(service1Name),
            std::wstring(L"TestType"),
            std::wstring(application1Name),
            true,
            std::wstring(L""),
            std::wstring(parentServiceName),
            true,
            std::move(CreateMetrics(L"CPU/1.0/10/10")),
            FABRIC_MOVE_COST_LOW,
            false));
        plb.UpdateService(ServiceDescription(std::wstring(service2Name),
            std::wstring(L"TestType"),
            std::wstring(application2Name),
            true,
            std::wstring(L""),
            std::wstring(parentServiceName),
            true,
            std::move(CreateMetrics(L"CPU/1.0/10/10")),
            FABRIC_MOVE_COST_LOW,
            false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(parentServiceName), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(service1Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(service1Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(service2Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(service2Name), 0, CreateReplicas(L"P/0"), 0));

        // Add one more node to force full closure. Irrelevant for this test because it has no capacity.
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/0"));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        std::size_t movesApp1 = CountIf(actionList, ActionMatch(L"1|2 move primary 0=>1", value));
        std::size_t movesApp2 = CountIf(actionList, ActionMatch(L"3|4 move primary 0=>1", value));
        expect(movesApp1 == 2 || movesApp2 == 2) << fatal;
        VerifyPLBAction(plb, L"ConstraintCheck");
    }

    void Cases::AppGroupsReservedLoadMoveMultiMetricTest()
    {
        // Scenario: 3 applications, but different metrics:
        //      Application1:  Metric1 - Reservation 100, Metric2 - Reservation 100
        //      Application11: Metric1 - Reservation 100, Metric2 - Reservation 100
        //      Application2:  Metric2 - Reservation 100, Metric3 - Reservation 100
        //      Applicaiton3:  Metric1 - Reservation 100, Metric3 - Reservation 100
        // Each application will have one primary on node 0, but affinity will be broken - parent partition will be on nodes 1 and 2.
        // Nodes 1 and 2 have enough capacity to accept just 1 replica:
        //      Node 1 can accept the primary of Application1 or of Application11, but not both
        //      Node 2 can accept the primary of Application2
        std::wstring testName = L"AppGroupsReservedLoadMoveMultiMetricTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"Metric1/200,Metric2/200,Metric3/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"Metric1/100,Metric2/100,Metric3/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"Metric1/10,Metric2/100,Metric3/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::wstring application1Name = wformatString("{0}_Application1", testName);
        std::wstring service1Name = wformatString("{0}_Service1", testName);
        std::wstring application11Name = wformatString("{0}_Application11", testName);
        std::wstring service11Name = wformatString("{0}_Service11", testName);
        std::wstring application2Name = wformatString("{0}_Application2", testName);
        std::wstring service2Name = wformatString("{0}_Service2", testName);
        std::wstring application3Name = wformatString("{0}_Application3", testName);
        std::wstring service3Name = wformatString("{0}_Service3", testName);
        std::wstring parentServiceName = wformatString("{0}_ParentService", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            application1Name,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/200/100/100,Metric2/200/100/100")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            application11Name,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/200/100/100,Metric2/200/100/100")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            application2Name,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric2/200/100/100,Metric3/200/100/100")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            application3Name,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/200/100/100,Metric3/200/100/100")));

        plb.UpdateService(CreateServiceDescription(parentServiceName, L"TestType", true));

        plb.UpdateService(ServiceDescription(std::wstring(service1Name),
            std::wstring(L"TestType"),
            std::wstring(application1Name),
            true,
            std::wstring(L""),
            std::wstring(parentServiceName),
            false,
            std::move(CreateMetrics(L"Metric1/1.0/10/10,Metric2/1.0/10/10")),
            FABRIC_MOVE_COST_LOW,
            false));
        plb.UpdateService(ServiceDescription(std::wstring(service11Name),
            std::wstring(L"TestType"),
            std::wstring(application11Name),
            true,
            std::wstring(L""),
            std::wstring(parentServiceName),
            false,
            std::move(CreateMetrics(L"Metric1/1.0/10/10,Metric2/1.0/10/10")),
            FABRIC_MOVE_COST_LOW,
            false));
        plb.UpdateService(ServiceDescription(std::wstring(service2Name),
            std::wstring(L"TestType"),
            std::wstring(application2Name),
            true,
            std::wstring(L""),
            std::wstring(parentServiceName),
            false,
            std::move(CreateMetrics(L"Metric2/1.0/10/10,Metric3/1.0/10/10")),
            FABRIC_MOVE_COST_LOW,
            false));
        plb.UpdateService(ServiceDescription(std::wstring(service3Name),
            std::wstring(L"TestType"),
            std::wstring(application3Name),
            true,
            std::wstring(L""),
            std::wstring(parentServiceName),
            false,
            std::move(CreateMetrics(L"Metric1/1.0/10/10,Metric3/1.0/10/10")),
            FABRIC_MOVE_COST_LOW,
            false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(parentServiceName), 0, CreateReplicas(L"P/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(service1Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(service2Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(service3Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(service11Name), 0, CreateReplicas(L"P/0"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1|4 move primary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 move primary 0=>2", value))) << fatal;
        VerifyPLBAction(plb, L"ConstraintCheck");
    }

    void Cases::AppGroupsReservedLoadMoveMultiMetricEdgeCaseTest()
    {
        // Scenario: 3 applications, but different metrics. Edge case when each service has different metric:
        // Single application with reservation of 100 for 3 metrics.
        // 3 services, each with different metric
        // Each service will have one primary on node 0, but placement constraints will be broken - enough capacity is on node 0.
        // No moves can be generated:
        //   Service1 will report only Metric1: it can fit to Node1 (together with reservation), but it brings reservation for other metrics that can't fit.
        //   Service2 will report only Metric2: it can fit to Node2 (together with reservation), but it brings reservation for other metrics that can't fit.
        //   Service3 will report only Metric2: it can fit to Node3 (together with reservation), but it brings reservation for other metrics that can't fit.
        std::wstring testName = L"AppGroupsReservedLoadMoveMultiMetricEdgeCaseTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        if (PLBConfig::GetConfig().IsTestMode)
        {
            // This test can create intermediate violations due to bug in node capacity logic with reservation.
            // Skip it in test mode (without test mode additional violations should not happen).
            Trace.WriteInfo("PLBAppGroupsTestSource", "Skipping {0} (IsTestMode == true).", testName);
            return;
        }

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        std::map<std::wstring, std::wstring> node1Properties;
        node1Properties.insert(std::make_pair(L"Property", L"NotOK"));
        std::map<std::wstring, std::wstring> node2Properties;
        node2Properties.insert(std::make_pair(L"Property", L"OK"));
        std::map<std::wstring, std::wstring> node3Properties;
        node3Properties.insert(std::make_pair(L"Property", L"OK"));
        std::map<std::wstring, std::wstring> node4Properties;
        node4Properties.insert(std::make_pair(L"Property", L"OK"));
        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(0, L"Metric1/100,Metric2/100,Metric3/100", std::move(node1Properties)));
        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(1, L"Metric1/100,Metric2/10,Metric3/10", std::move(node2Properties)));
        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(2, L"Metric1/10,Metric2/100,Metric3/10", std::move(node3Properties)));
        // TODO: if we duplicate 2 instead of creating node 3 - by mistake - we will end up with a move to node 1 of P0
        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(3, L"Metric1/10,Metric2/10,Metric3/100", std::move(node4Properties)));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::wstring applicationName = wformatString("{0}_Application1", testName);
        std::wstring service1Name = wformatString("{0}_Service1", testName);
        std::wstring service2Name = wformatString("{0}_Service2", testName);
        std::wstring service3Name = wformatString("{0}_Service3", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/200/100/100,Metric2/200/100/100,Metric3/200/100/100")));

        plb.UpdateService(ServiceDescription(std::wstring(service1Name),
            std::wstring(L"TestType"),
            std::wstring(applicationName),
            true,
            std::wstring(L"Property==OK"),
            std::wstring(L""),
            true,
            std::move(CreateMetrics(L"Metric1/1.0/10/10")),
            FABRIC_MOVE_COST_LOW,
            false));
        plb.UpdateService(ServiceDescription(std::wstring(service2Name),
            std::wstring(L"TestType"),
            std::wstring(applicationName),
            true,
            std::wstring(L"Property==OK"),
            std::wstring(L""),
            true,
            std::move(CreateMetrics(L"Metric2/1.0/10/10")),
            FABRIC_MOVE_COST_LOW,
            false));
        plb.UpdateService(ServiceDescription(std::wstring(service3Name),
            std::wstring(L"TestType"),
            std::wstring(applicationName),
            true,
            std::wstring(L"Property==OK"),
            std::wstring(L""),
            true,
            std::move(CreateMetrics(L"Metric3/1.0/10/10")),
            FABRIC_MOVE_COST_LOW,
            false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(service1Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(service2Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(service3Name), 0, CreateReplicas(L"P/0"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
        VerifyPLBAction(plb, L"ConstraintCheck");
    }

    void Cases::AppGroupsReservedLoadNodeCapacityTest()
    {
        // Scenario: Application reports one metric with reservation.
        //           One multi-partitioned service reports no metrics at all one node 0.
        //           One multi-partitioned service reports load smaller than reservation on node 1.
        //           Reservation is enough to violate capacity on nodes 0 and 1.
        std::wstring testName = L"AppGroupsReservedLoadNodeCapacityTest";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"Metric1/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"Metric1/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::wstring applicationName = wformatString("{0}_Application1", testName);
        std::wstring service1Name = wformatString("{0}_Service1", testName);
        std::wstring service2Name = wformatString("{0}_Service2", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes - no reservation
            2,  // MaximumNodes
            CreateApplicationCapacities(L"Metric1/300/150/150")));

        // This service will report default metrics
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(service1Name),
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"")));

        // This service will report Metric1, but well below reservation
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(service2Name),
            L"TestType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"Metric1/1.0/10/10")));

        // On node 0, load for Metric1 is 0, but reservation is 150.
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(service1Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(service1Name), 0, CreateReplicas(L"P/0"), 0));
        // One node 1, load for Metric1 is 20, but reservation is 150.
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(service2Name), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(service2Name), 0, CreateReplicas(L"P/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;
        expect(4u == CountIf(actionList, ActionMatch(L"* move primary 0|1=>2", value))) << fatal;
        VerifyPLBAction(plb, L"ConstraintCheck");
    }

    void Cases::AppGroupsZeroLoadReplicaPlacement()
    {
        std::wstring testName = L"AppGroupsZeroLoadReplicaPlacement";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/10,M2/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/10,M2/10"));
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = L"TestApplication";
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            2,  // MaximumNodes
            CreateApplicationCapacities(L"M1/8/4/0,M2/10/5/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"ServiceWithMetricM1",
            L"ServiceType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"M1/1.0/5/5")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"ServiceWithZeroMetricM1",
            L"ServiceType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"M1/1.0/0/0")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"ServiceWithMetricM2",
            L"ServiceType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"M2/1.0/5/5")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"ServiceWithMetricM1"), 0, CreateReplicas(L"P/0,S/1"), 0));

        // Insert new replicas of service which reports zero load for the overcommited metric
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"ServiceWithZeroMetricM1"), 0, CreateReplicas(L""), 2));
        // Insert new replicas within of service which doesn't report the overcommited metric load
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"ServiceWithMetricM2"), 0, CreateReplicas(L""), 2));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add primary *", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary *", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add primary *", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add secondary *", value))) << fatal;
    }

    void Cases::AppGroupsPromoteSBPlacementCheck()
    {
        std::wstring testName = L"AppGroupsPromoteSBPlacementCheck";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Primary replica location
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/100,M2/100"));
        // Candidate node
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/100,M2/100"));
        // Node which doesn't have enough M1 metric capacity
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/50,M2/100"));
        // Node which doesn't have enough M2 metric capacity
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/100,M2/50"));
        // Block-listed node
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"M1/100,M2/100"));
        // Location of SB replica which doesn't have enough M1 metric load to be promoted
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(5, L"M1/100,M2/100"));
        // Location of SB replica which doesn't have enough M2 metric load to be promoted
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(6, L"M1/100,M2/100"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp",
            1,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L"M1/530/100/0,M2/530/100/0"))); //Full capacity on both M1 and M2

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(4));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::move(blockList)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService", L"TestServiceType", L"TestApp", true, CreateMetrics(L"M1/1/100/100,M2/1/100/100")));

        // Create new secondary replica and place it on nodeId=5, as SB replica on nodeId=2 doesn't have big enough load on metric M1
        // Default load for the new secondary is: M1 = 71, M2 = 71
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,SB/1,SB/2,SB/3,SB/4,SB/5,SB/6"), 1));

        std::map<NodeId, unsigned int> newLoads;
        // Update load for metric M1
        newLoads.insert(std::make_pair(CreateNodeId(1), 90)); // M1: nodeId=1, capacity = 100, SB_load = 90
        newLoads.insert(std::make_pair(CreateNodeId(2), 50));
        newLoads.insert(std::make_pair(CreateNodeId(3), 100));
        newLoads.insert(std::make_pair(CreateNodeId(4), 100));
        newLoads.insert(std::make_pair(CreateNodeId(5), 0)); // M1: nodeId=5, capacity = 100, SB_load = 0
        newLoads.insert(std::make_pair(CreateNodeId(6), 90)); // M1: nodeId=6, capacity = 100, SB_load = 90
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"M1", 100, newLoads));

        //Update load for metric M2
        newLoads.clear();
        newLoads.insert(std::make_pair(CreateNodeId(1), 90)); // M2: nodeId=1, capacity = 100, SB_load = 90
        newLoads.insert(std::make_pair(CreateNodeId(2), 100));
        newLoads.insert(std::make_pair(CreateNodeId(3), 50));
        newLoads.insert(std::make_pair(CreateNodeId(4), 100));
        newLoads.insert(std::make_pair(CreateNodeId(5), 90)); // M2: nodeId=5, capacity = 100, SB_load = 90
        newLoads.insert(std::make_pair(CreateNodeId(6), 0));  // M2: nodeId=6, capacity = 100, SB_load = 0
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"M2", 100, newLoads));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
    }

    void Cases::AppGroupsUpdateAppLoadOnAddAndDropMoves()
    {
        std::wstring testName = L"AppGroupsUpdateAppLoadOnAddAndDropMoves";
        Trace.WriteInfo("AppGroupsUpdateAppLoadOnAddAndDropMoves", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        for (int nodeId = 0; nodeId < 4; ++nodeId)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(nodeId, L"M1/200"));
        }
        plb.ProcessPendingUpdatesPeriodicTask();
 
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp",
            1, // MinimumNodes
            4, // MaximumNodes
            CreateApplicationCapacities(L"M1/340/200/0")));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestServiceType", L"TestApp", true, CreateMetrics(L"M1/1/20/20")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestServiceType", L"TestApp", true, CreateMetrics(L"M1/1/100/100")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1,S/2,S/3"), -1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0,SB/1,P/2,SB/3"), 2));

        std::map<NodeId, unsigned int> newLoads;
        newLoads.insert(std::make_pair(CreateNodeId(0), 100));
        newLoads.insert(std::make_pair(CreateNodeId(1), 20));
        newLoads.insert(std::make_pair(CreateNodeId(3), 40));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService2", L"M1", 100, newLoads));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == CountIf(actionList, ActionMatch(L"1 drop secondary *", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add secondary 3", value))) << fatal;
    }

    void Cases::AppGroupsUpdateAppLoadInPlacementWithMove()
    {
        std::wstring testName = L"AppGroupsUpdateAppLoadInPlacementWithMove";
        Trace.WriteInfo("AppGroupsUpdateAppLoadInPlacementWithMove", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 0.5);
        PLBConfigScopeChange(MinConstraintCheckInterval, Common::TimeSpan, Common::TimeSpan::FromSeconds(1.0));
        PLBConfigScopeChange(MinLoadBalancingInterval, Common::TimeSpan, Common::TimeSpan::FromSeconds(5.0));
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/60"));
        plb.ProcessPendingUpdatesPeriodicTask();
 
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp",
            1, // MinimumNodes
            4, // MaximumNodes
            CreateApplicationCapacities(L"M1/340/100/0")));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService", L"TestServiceType", L"TestApp", true, CreateMetrics(L"M1/1/100/100")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1,S/2,SB/3"), 1));

        std::map<NodeId, unsigned int> newLoads;
        newLoads.insert(std::make_pair(CreateNodeId(1), 100));
        newLoads.insert(std::make_pair(CreateNodeId(2), 60));
        newLoads.insert(std::make_pair(CreateNodeId(3), 60));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService", L"M1", 100, newLoads));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"NewReplicaPlacementWithMove");
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary *", value))) << fatal;
    }

    void Cases::AppGroupsUpdateAppLoadMultipleMetrics()
    {
        std::wstring testName = L"AppGroupsUpdateAppLoadMultipleMetrics";
        Trace.WriteInfo("AppGroupsUpdateAppLoadMultipleMetrics", "{0}", testName);
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/100,M2/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/100,M2/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/100,M2/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/100,M2/100"));
        plb.ProcessPendingUpdatesPeriodicTask();
 
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp",
            1, // MinimumNodes
            4, // MaximumNodes
            CreateApplicationCapacities(L"M1/240/100/0,M2/240/100/0")));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestServiceType", L"TestApp", true, CreateMetrics(L"M1/1/20/20,M2/1/20/20")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestServiceType", L"TestApp", true, CreateMetrics(L"M1/1/20/20")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestServiceType", L"TestApp", true, CreateMetrics(L"M2/1/20/20")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService5", L"TestServiceType", L"TestApp", true, CreateMetrics(L"M5/1/20/20")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/1,S/2,S/3"), -1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"SB/0,P/1,S/2"), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L"SB/0,S/1,P/2"), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService1"), 0, CreateReplicas(L"SB/0,SB/1,SB/2,P/3"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService5"), 0, CreateReplicas(L"P/0,S/1,S/3"), 1));

        std::map<NodeId, unsigned int> newLoads;
        newLoads.insert(std::make_pair(CreateNodeId(0), 20));
        newLoads.insert(std::make_pair(CreateNodeId(2), 30));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService2", L"M1", 30, newLoads));
        
        newLoads.clear();
        newLoads.insert(std::make_pair(CreateNodeId(0), 20));
        newLoads.insert(std::make_pair(CreateNodeId(1), 30));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(3, L"TestService3", L"M2", 30, newLoads));

        newLoads.clear();
        newLoads.insert(std::make_pair(CreateNodeId(0), 25));
        newLoads.insert(std::make_pair(CreateNodeId(1), 0));
        newLoads.insert(std::make_pair(CreateNodeId(2), 25));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService1", L"M1", 30, newLoads));
        newLoads.clear();
        newLoads.insert(std::make_pair(CreateNodeId(0), 25));
        newLoads.insert(std::make_pair(CreateNodeId(1), 25));
        newLoads.insert(std::make_pair(CreateNodeId(2), 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService1", L"M2", 30, newLoads));


        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == CountIf(actionList, ActionMatch(L"1 drop secondary *", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add secondary 0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 add secondary 0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"4 add secondary 0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"5 add secondary 2", value))) << fatal;
    }

    void Cases::AppGroupsUpdateAppLoadMultipleApps()
    {
        std::wstring testName = L"AppGroupsUpdateAppLoadMultipleApps";
        Trace.WriteInfo("AppGroupsUpdateAppLoadMultipleApps", "{0}", testName);
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/100,M2/100,M3/100,M4/100,M5/100,M6/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/100,M2/100,M3/100,M4/100,M5/100,M6/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/100,M2/100,M3/100,M4/100,M5/100,M6/100"));
        plb.ProcessPendingUpdatesPeriodicTask();
 
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp1",
            1, // MinimumNodes
            3, // MaximumNodes
            CreateApplicationCapacities(L"M1/110/60/0,M2/90/60/0,M3/60/60/0")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp2",
            1, // MinimumNodes
            3, // MaximumNodes
            CreateApplicationCapacities(L"M4/150/60/0,M5/150/60/0,M6/150/60/0")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp3",
            1, // MinimumNodes
            3, // MaximumNodes
            CreateApplicationCapacities(L"M3/20/10/0")));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestServiceType", L"TestApp1", true, CreateMetrics(L"M1/1/10/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestServiceType", L"TestApp1", true, CreateMetrics(L"M1/1/10/10,M2/1/10/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestServiceType", L"TestApp1", true, CreateMetrics(L"M1/1/20/20,M2/1/20/20,M3/1/20/20")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1,S/2"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"SB/0,S/1,P/2"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L"S/0,S/1,P/2"), -1));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService4", L"TestServiceType", L"TestApp2", true, CreateMetrics(L"M4/1/20/20,M5/1/20/20,M6/1/20/20")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService4"), 0, CreateReplicas(L"P/1,S/2"), 1));
        std::map<NodeId, unsigned int> newLoads;
        newLoads.insert(std::make_pair(CreateNodeId(2), 10));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService4", L"M4", 10, newLoads));
        newLoads.clear();
        newLoads.insert(std::make_pair(CreateNodeId(2), 10));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService4", L"M5", 10, newLoads));
        newLoads.clear();
        newLoads.insert(std::make_pair(CreateNodeId(2), 10));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService4", L"M6", 10, newLoads));
        newLoads.clear();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService4"), 0, CreateReplicas(L"SB/0,S/1,P/2"), 1));
        newLoads.insert(std::make_pair(CreateNodeId(0), 10));
        newLoads.insert(std::make_pair(CreateNodeId(1), 30));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(5, L"TestService4", L"M4", 30, newLoads));
        newLoads.clear();
        newLoads.insert(std::make_pair(CreateNodeId(0), 10));
        newLoads.insert(std::make_pair(CreateNodeId(1), 30));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(5, L"TestService4", L"M5", 30, newLoads));
        newLoads.clear();
        newLoads.insert(std::make_pair(CreateNodeId(0), 10));
        newLoads.insert(std::make_pair(CreateNodeId(1), 30));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(5, L"TestService4", L"M6", 30, newLoads));
        newLoads.clear();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(6), std::wstring(L"TestService4"), 0, CreateReplicas(L"S/0,S/1,P/2"), -1));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService5", L"TestServiceType", L"TestApp3", true, CreateMetrics(L"M3/1/10/10")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(7), std::wstring(L"TestService5"), 0, CreateReplicas(L"P/1,S/2"), 1));


        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary 0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add secondary 0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 drop secondary *", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"4 add secondary 0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"5 add secondary 0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"6 drop secondary *", value))) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"7 add secondary *", value))) << fatal;

    }
    
    void Cases::PromoteSecondaryWithApplicationReservation()
    {
        std::wstring testName = L"PromoteSecondaryWithApplicationReservation";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/9"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/9"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"MyMetric/300/30/6"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName);
        std::wstring serviceName1 = wformatString("serviceName1");

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/6/2")));

        plb.UpdateService(CreateServiceDescription(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            false,
            CreateMetrics(L"MyMetric/1.0/3/3")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1, S/2, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"I/2, I/3"),
            0));

        // Node:                    0         1          2           3  
        // Node Capacity           10        10          9           9
        // App Capacity            30        30          30       30 
        //----------------------------------------------------------
        // service0                   P(6)        S(2)     S(2)       S(2) 
        // service1                    -        -         S(3)       S(3)
        //----------------------------------------------------------
        // App Reservation                    +R(4)     +R(4)       +R(4)

        fm_->RefreshPLB(Stopwatch::Now());

        // score better for Node1
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(2))) << fatal;
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;

        // same because both have reservation for the same application
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;
    }

    void Cases::PromoteSecondaryWithMultipleApplicationReservation()
    {
        std::wstring testName = L"PromoteSecondaryWithMultipleApplicationReservation";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/25"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/25"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/25"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName1 = wformatString("fabric:/{0}_Application1", testName);
        std::wstring applicationName2 = wformatString("fabric:/{0}_Application2", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName1),
            CreateApplicationCapacities(L"MyMetric/300/30/10"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName2),
            CreateApplicationCapacities(L"MyMetric/300/30/11"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName1);
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName2);
        std::wstring serviceName2 = wformatString("{0}/serviceName2", applicationName2);
        std::wstring serviceName3 = wformatString("{0}/serviceName3", applicationName1);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName1),
            true,
            CreateMetrics(L"MyMetric/1.0/7/5")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName2),
            true,
            CreateMetrics(L"MyMetric/1.0/10/7")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName2),
            std::wstring(serviceTypeName),
            std::wstring(applicationName2),
            true,
            CreateMetrics(L"MyMetric/1.0/8/5")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName3),
            std::wstring(serviceTypeName),
            std::wstring(applicationName1),
            true,
            CreateMetrics(L"MyMetric/1.0/3/2")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1, S/2, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"P/2, I/1, I/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(serviceName2),
            0,
            CreateReplicas(L"P/1, S/2, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3),
            std::wstring(serviceName3),
            0,
            CreateReplicas(L"I/1, I/2, I/3"),
            0));


        // Node:                    0         1          2           3  
        // Node Capacity           10        25          25       25
        //-------------------------------------------------------------------
        // App1 Reservation - 10
        // App2 Reservation - 11
        //-------------------------------------------------------------------
        // service0                   P(7)        S(5)     S(5)       S(5)        -app1
        // service1                    -        S(7)     P(10)       S(7)        -app2
        // service2                    -        P(8)     S(5)       S(5)        -app2    
        // service3                    -        S(2)     S(2)       S(2)        -app1
        //-------------------------------------------------------------------
        // App Reservation1           +R(3)    +R(3)     +R(3)       +R(3)
        // App Reservation2           -        -          -            -

        fm_->RefreshPLB(Stopwatch::Now());

        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(2))) << fatal;

        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(2), CreateNodeId(3))) << fatal;
    }

    void Cases::PromoteSecondaryWithMultipleApplicationReservation2()
    {
        std::wstring testName = L"PromoteSecondaryWithMultipleApplicationReservation2";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/60"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/55"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName0 = wformatString("fabric:/{0}_Application1", testName);
        std::wstring applicationName1 = wformatString("fabric:/{0}_Application2", testName);
        std::wstring applicationName2 = wformatString("fabric:/{0}_Application3", testName);

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName0),
            CreateApplicationCapacities(L"MyMetric/300/30/15"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName1),
            CreateApplicationCapacities(L"MyMetric/300/30/20"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName2),
            CreateApplicationCapacities(L"MyMetric/300/30/20"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName0);
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName1);
        std::wstring serviceName2 = wformatString("{0}/serviceName2", applicationName2);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName0),
            true,
            CreateMetrics(L"MyMetric/1.0/20/10")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName1),
            true,
            CreateMetrics(L"MyMetric/1.0/20/10")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName2),
            std::wstring(serviceTypeName),
            std::wstring(applicationName2),
            true,
            CreateMetrics(L"MyMetric/1.0/20/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1, S/2, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"I/1, I/2, I/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(serviceName2),
            0,
            CreateReplicas(L"S/0, S/2, S/3"),
            0));



        // Node:                    0         1          2           3  
        // Node Capacity           100        40         60           55
        //------------------------------------------------------------------------
        // service0                   P(20)    S(10)     S(10)       S(10)        -app1
        // service1                    -        S(10)     S(10)       S(10)        -app2
        // service2                   S(10)    -        S(10)       S(10)        -app3    
        //------------------------------------------------------------------------
        // App Reservation0           -        +R(5)     +R(5)       +R(5)
        // App Reservation1           -        +R(10)     +R(10)       +R(10)
        // App Reservation2           +R(10)    -        +R(10)       +R(10)

        fm_->RefreshPLB(Stopwatch::Now());

        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;

        // score better for Node1
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(2))) << fatal;
    }

    void Cases::PromoteSecondaryWithApplicationReservationServiceNoMetric()
    {
        std::wstring testName = L"PromoteSecondaryWithApplicationReservationServiceNoMetric";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/120"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/80"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/130"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName0 = wformatString("fabric:/{0}_Application0", testName);
        std::wstring applicationName1 = wformatString("fabric:/{0}_Application1", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName0),
            CreateApplicationCapacities(L"MyMetric/300/50/50"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName1),
            CreateApplicationCapacities(L"MyMetric/300/50/50"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName0);
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName1);
        std::wstring serviceName2 = wformatString("serviceName2");

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName0),
            true));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName1),
            true,
            CreateMetrics(L"MyMetric/1.0/40/20")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName2),
            std::wstring(serviceTypeName),
            std::wstring(applicationName0),
            true,
            CreateMetrics(L"MyMetric/1.0/40/30")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"P/0, I/1, I/2, I/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(serviceName2),
            0,
            CreateReplicas(L"P/0, S/1, S/3"),
            0));

        // Node:                    0         1          2           3  
        // Node Capacity           100        120          80       130
        //---------------------------------------------------------------------
        // service0                    P        S           -         S        - app0
        // service1                   P(40)    S(20)     S(20)       S(20)    - app1
        // service2                P(40)    S(30)      -       S(30)    - app0
        //---------------------------------------------------------------------
        // App Reservation0           +R(10)    +R(20)               +R(20)
        // App Reservation1           +R(10)    +R(30)     +R(30)    +R(30)       

        fm_->RefreshPLB(Stopwatch::Now());


        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName1), CreateGuid(1), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName1), CreateGuid(1), CreateNodeId(2), CreateNodeId(3))) << fatal;

        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;

        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(2), CreateNodeId(3))) << fatal;
    }

    void Cases::PromoteSecondaryWithApplicationReservationSecondaryNoLoad()
    {
        std::wstring testName = L"PromoteSecondaryWithApplicationReservationSecondaryNoLoad";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/65"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/60"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/70"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"MyMetric/300/50/30"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName);
        std::wstring serviceName1 = wformatString("/serviceName1");

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/40/0")));

        plb.UpdateService(CreateServiceDescription(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            false,
            CreateMetrics(L"MyMetric/1.0/30/30")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1, S/2, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"I/1, I/2, I/3"),
            0));

        // Node:                    0         1          2           3  
        // Node Capacity           100        65          60       70
        //----------------------------------------------------------------------
        // service0                   P(40)    S           S        S        - app0
        // service1                   -        S(30)     S(30)       S(30)    - no app
        //----------------------------------------------------------------------
        // App Reservation                    +R(30)     +R(30)    +R(30)

        fm_->RefreshPLB(Stopwatch::Now());


        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(2))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;
    }

    void Cases::PromoteSecondaryWithApplicationReservationAndApplicationUpdate()
    {
        std::wstring testName = L"PromoteSecondaryWithApplicationReservationAndApplicationUpdate";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/20"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/17"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/17"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 10;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"MyMetric/400/30/12"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring serviceName0 = wformatString("serviceName0");
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName);
        std::wstring serviceName2 = wformatString("serviceName2");
        std::wstring serviceName3 = wformatString("{0}serviceName3", applicationName);

        plb.UpdateService(CreateServiceDescription(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            true,
            CreateMetrics(L"MyMetric/1.0/6/5")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            false,
            CreateMetrics(L"MyMetric/1.0/4/4")));

        plb.UpdateService(CreateServiceDescription(
            std::wstring(serviceName2),
            std::wstring(serviceTypeName),
            true,
            CreateMetrics(L"MyMetric/1.0/11/4")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName3),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            false,
            CreateMetrics(L"MyMetric/1.0/7/7")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/2, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"I/1, I/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(serviceName2),
            0,
            CreateReplicas(L"I/1, P/2"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3),
            std::wstring(serviceName3),
            0,
            CreateReplicas(L"I/1, I/3"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());

        // Node:                    0         1          2          3  
        // Node Capacity           10        20         17          17
        // App Capacity            30        30         30          30 
        //---------------------------------------------------------------
        // service0                   P(6)        -         S(5)      S(5) -noApp
        // service1                    -        S(4)     -          S(4) -app
        // service2                    -        S(4)     P(11)      -
        // service3                    -        S(7)     -          S(7) -app
        //---------------------------------------------------------------
        // App Reservation            -        +R(1)     -          +R(1)

        // no app reservation on Node2
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"MyMetric/400/30/11"),
            minimumNodes,
            appScaleoutCount));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Node:                    0         1          2          3  
        // Node Capacity           10        20         17          17
        // App Capacity            30        30         30          30 
        //--------------------------------------------------------
        // service0                   P(6)        -         S(5)      S(5) -noApp
        // service1                    -        S(4)     -          S(4) 
        // service2                    -        S(4)     P(11)      -
        // service3                    -        S(7)     -          S(7)
        //---------------------------------------------------------
        // App Reservation            -        +R(0)     -          +R(0)

        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;
    }

    void Cases::PromoteSecondaryWithApplicationReservationServiceNoMetricApplicationUpdate()
    {
        std::wstring testName = L"PromoteSecondaryWithApplicationReservationServiceNoMetricApplicationUpdate";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/130"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/90"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/130"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName0 = wformatString("fabric:/{0}_Application0", testName);
        std::wstring applicationName1 = wformatString("fabric:/{0}_Application1", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName0),
            CreateApplicationCapacities(L"MyMetric/300/50/50"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName1),
            CreateApplicationCapacities(L"MyMetric/300/50/50"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName0);
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName1);
        std::wstring serviceName2 = wformatString("{0}/serviceName2", applicationName0);
        std::wstring serviceName3 = wformatString("serviceName3");

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName0),
            true));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName1),
            true,
            CreateMetrics(L"MyMetric/1.0/40/20")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName2),
            std::wstring(serviceTypeName),
            std::wstring(applicationName0),
            true,
            CreateMetrics(L"MyMetric/1.0/40/30")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName3),
            std::wstring(serviceTypeName),
            std::wstring(),
            true,
            CreateMetrics(L"MyMetric/1.0/20/10")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"P/0, I/1, I/2, I/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(serviceName2),
            0,
            CreateReplicas(L"P/0, S/1, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3),
            std::wstring(serviceName3),
            0,
            CreateReplicas(L"P/0, S/1, S/2, S/3"),
            0));

        // Node:                    0         1          2           3  
        // Node Capacity           100        130          90       130
        //----------------------------------------------------------------------
        // service0                    P        S           -         S        - app0
        // service1                   P(40)    S(20)     S(20)       S(20)    - app1
        // service2                P(40)    S(30)      -       S(30)    - app0
        // service3                P(20)    S(10)     S(10)    S(10)    - no app
        //----------------------------------------------------------------------
        // App Reservation0           +R(10)    +R(20)               +R(20)
        // App Reservation1           +R(10)    +R(30)     +R(30)    +R(30)       

        fm_->RefreshPLB(Stopwatch::Now());


        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName1), CreateGuid(1), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName1), CreateGuid(1), CreateNodeId(2), CreateNodeId(3))) << fatal;

        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;


        // update apps
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName0),
            CreateApplicationCapacities(L""),
            minimumNodes,
            appScaleoutCount));


        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName1),
            CreateApplicationCapacities(L"MyMetric/1000/150/75"),
            minimumNodes,
            appScaleoutCount));

        plb.ProcessPendingUpdatesPeriodicTask();


        // Node:                    0         1          2           3  
        // Node Capacity           100        130          90       130
        //----------------------------------------------------------------------
        // service0                    P        S           -         S        - app0
        // service1                   P(40)    S(20)     S(20)       S(20)    - app1
        // service2                P(40)    S(30)      -       S(30)    - app0
        // service3                P(20)    S(10)    S(10)     S(10)    - no app
        //----------------------------------------------------------------------
        // App Reservation1           -        +R(55)     +R(55)    +R(55)       

        fm_->RefreshPLB(Stopwatch::Now());


        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName3), CreateGuid(3), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName3), CreateGuid(3), CreateNodeId(2), CreateNodeId(3))) << fatal;


        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;
    }

    void Cases::PromoteSecondaryWithApplicationReservationMultipleMetrics()
    {
        std::wstring testName = L"PromoteSecondaryWithApplicationReservationMultipleMetrics";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/60, HDD/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/60, HDD/30"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/60, HDD/30"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"CPU/60, HDD/30"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"CPU/500/50/50, HDD/1000/70/30"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName);
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName);
        std::wstring serviceName2 = wformatString("{0}/serviceName2", applicationName);
        std::wstring serviceName3 = wformatString("{0}/serviceName3", applicationName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/40/20, HDD/1.0/20/15")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName2),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/30/10")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName3),
            std::wstring(serviceTypeName),
            std::wstring(),
            true,
            CreateMetrics(L"HDD/1.0/20/10")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1, S/2, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"P/1, S/2, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(serviceName2),
            0,
            CreateReplicas(L"P/0, S/1, S/2"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3),
            std::wstring(serviceName3),
            0,
            CreateReplicas(L"P/0, S/1, S/2, S/3"),
            0));

        // Node:                    0             1            2            3  
        // Node Capacity           60/40        60/30        60/30        60/30
        //-------------------------------------------------------------------------------
        // Application res - [CPU - 50 / HDD - 30]
        //-------------------------------------------------------------------------------
        // service0                    P            S            S              S           - app
        // service1                   -            P(40/20)    S(20/15)    S(20/15)    - app
        // service2                P(30/-)      S(10/-)     S(10/-)       -         - app
        // service3                P(-/20)      S(-/10)     S(-/10)     S(-/10)     - app
        //-------------------------------------------------------------------------------
        // App CPU reservation:       +R(20)        +R(0)        +R(20)      +R(30)    
        // App HDD reservation:       +R(10)        +R(0)        +R(5)       +R(5)   

        fm_->RefreshPLB(Stopwatch::Now());

        // Better score for N3
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName1), CreateGuid(1), CreateNodeId(2), CreateNodeId(3))) << fatal;

        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(1), CreateNodeId(2))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(2), CreateNodeId(3))) << fatal;

        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName3), CreateGuid(3), CreateNodeId(2), CreateNodeId(1))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName3), CreateGuid(3), CreateNodeId(3), CreateNodeId(1))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName3), CreateGuid(3), CreateNodeId(2), CreateNodeId(3))) << fatal;
    }
    

    void Cases::PromoteSecondaryWithApplicationReservationMultipleMetricsMergeServiceDomain()
    {
        std::wstring testName = L"PromoteSecondaryWithApplicationReservationMultipleMetricsMergeServiceDomain";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/20,M2/30,M3/60"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/20,M2/28,M3/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/20,M2/30,M3/42"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/17,M2/30,M3/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"M1/20,M2/30,M3/45"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName1 = wformatString("fabric:/{0}_Application1", testName);
        std::wstring applicationName2 = wformatString("fabric:/{0}_Application2", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName1),
            CreateApplicationCapacities(L"M1/500/50/15, M2/1000/80/25"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName2),
            CreateApplicationCapacities(L"M3/700/80/40"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName1);
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName1);
        std::wstring serviceName2 = wformatString("{0}/serviceName2", applicationName2);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName1),
            true,
            CreateMetrics(L"M1/1.0/20/10")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName1),
            true,
            CreateMetrics(L"M2/1.0/30/20")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName2),
            std::wstring(serviceTypeName),
            std::wstring(applicationName2),
            true,
            CreateMetrics(L"M3/1.0/45/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1, S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"P/0, S/1, S/2"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(serviceName2),
            0,
            CreateReplicas(L"P/0, S/1, S/2, S/3, S/4"),
            0));
         

        fm_->RefreshPLB(Stopwatch::Now());

        // Node:                    0             1            2            3            4
        // Node Capacity           20/30/60        20/28/40    20/30/42    17/30/40     20/30/45    [M1/M2/M3]
        //---------------------------------------------------------------------------------------------
        // Application1 res - [M1 - 15 / M2 - 25]
        // Application2 res - [M3 - 40] 
        //---------------------------------------------------------------------------------------------
        // Domain1
        // service0                   P(M1-20)        S(M1-10)        -          S(M1-10)      -         - app1
        // service1                   P(M2-30)     S(M2-20)    S(M2-20)    -             -         - app1
        // App1 M1 reservation:       +R(0)        +R(5)        -           +R(5)         - 
        // App2 M2 reservation:       +R(0)        +R(5)        +R(5)        -            -

        //----------------------------------------------------------------------------------------------
        // Domain2
        // service2                P(M3-45)     S(M3-30)    S(M3-30)    S(M3-30)      S(M3-30)   - app2
        // App2 M3 reservation:       +R(0)        +R(10)        +R(10)      +R(10)        +R(10)  

       
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName1), CreateGuid(1), CreateNodeId(1), CreateNodeId(2))) << fatal;

        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(1), CreateNodeId(2))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(2), CreateNodeId(3))) << fatal;

        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(1), CreateNodeId(4))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(2), CreateNodeId(4))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(3), CreateNodeId(4))) << fatal;

        // affinity toward service0 ->  merge domains
        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(
            std::wstring(serviceName2),
            std::wstring(serviceTypeName),
            true,
            std::wstring(applicationName2),
            std::wstring(serviceName0),
            CreateMetrics(L"M3/1.0/40/30")));

        fm_->RefreshPLB(Stopwatch::Now());

        expect(-1 == plb.CompareNodeForPromotion(std::wstring(serviceName0), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(serviceName1), CreateGuid(1), CreateNodeId(1), CreateNodeId(2))) << fatal;

        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(1), CreateNodeId(2))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(2), CreateNodeId(3))) << fatal;

        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(1), CreateNodeId(4))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(2), CreateNodeId(4))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(serviceName2), CreateGuid(2), CreateNodeId(3), CreateNodeId(4))) << fatal;
    }

    void Cases::ApplicationUpdateWithReservationAndClusterCapacity()
    {
        std::wstring testName = L"ApplicationUpdateWithReservationAndClusterCapacity";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        std::wstring metricName = L"MyMetric";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Total cluster capacity is 500
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, wformatString("{0}/300", metricName)));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, wformatString("{0}/200", metricName)));

        plb.ProcessPendingUpdatesPeriodicTask();
        ErrorCode error;

        std::wstring applicationName1 = wformatString("{0}_Application1", testName);
        // Total capacity = 500, Max node capacity = 50, Reservation capacity = 50
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            5,  // MinimumNodes
            5,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/500/50/50", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 250, -1);

        std::wstring applicationName2 = wformatString("{0}_Application2", testName);
        // Total capacity == 500, MaxNodeCapacity == 100, NodeReservation == 70
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            5,  // MinimumNodes
            5,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/500/100/70", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::InsufficientClusterCapacity) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 250, -1);

        // Total capacity == 500, MaxNodeCapacity == 100, NodeReservation == 50 (decrease)
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            5,  // MinimumNodes
            5,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/500/100/50", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 500, -1);

        plb.DeleteApplication(applicationName2);
        plb.ProcessPendingUpdatesPeriodicTask();

        // Total capacity == 500, MaxNodeCapacity == 100, NodeReservation == 60
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName1,
            5,  // MinimumNodes
            5,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/500/100/60", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 300, -1);

        // Total capacity == 500, MaxNodeCapacity == 100, NodeReservation == 50 (no space)
        error = plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName2,
            5,  // MinimumNodes
            5,  // MaximumNodes
            CreateApplicationCapacities(wformatString("{0}/500/100/50", metricName))));
        expect(error.ReadValue() == ErrorCodeValue::InsufficientClusterCapacity) << fatal;
        VerifyReservedCapacityAndLoad(metricName, 300, -1);
    }

    void Cases::VerifyApplicationReservationUpdateLoadCost()
    {
        // single service
        std::wstring testName = L"VerifyApplicationReservationUpdateLoadCost";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"CPU/500/100/50"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));
        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/65/55")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(1));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 40, 30));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 10, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 20, CreateNodeId(1));
    }
    
    void Cases::VerifyApplicationReservationUpdateLoadCost2()
    {
        // multiple services
        std::wstring testName = L"VerifyApplicationReservationUpdateLoadCost2";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"CPU/500/100/50"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));
        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName);
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/65/20")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/20/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 30, CreateNodeId(1));

        //--------------------------------------------------------------------
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"P/0, S/1"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 20, CreateNodeId(1));

        //--------------------------------------------------------------------
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, serviceName1, L"CPU", 40, 30));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(1));

        //--------------------------------------------------------------------
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 5, 5));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 5, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 15, CreateNodeId(1));

        //--------------------------------------------------------------------
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, serviceName1, L"CPU", 10, 5));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 35, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 40, CreateNodeId(1));
    }

    void Cases::VerifyApplicationReservationUpdateLoadCost3()
    {
        // service no metrics but has application reservation
        std::wstring testName = L"VerifyApplicationReservationUpdateLoadCost3";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"CPU/500/100/50"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));
        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName);
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/20/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 50, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 50, CreateNodeId(1));

        //--------------------------------------------------------------------
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"P/0, S/1"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 30, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 40, CreateNodeId(1));

        //--------------------------------------------------------------------
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/25/15")));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 5, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 25, CreateNodeId(1));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 10, 5));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 20, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 35, CreateNodeId(1));

        //--------------------------------------------------------------------
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 40, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 45, CreateNodeId(1));
    }

    void Cases::VerifyApplicationReservationUpdateLoadCost4()
    {
        // multiple metrics
        std::wstring testName = L"VerifyApplicationReservationUpdateLoadCost4";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100,HDD/150"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100,HDD/150"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/100,HDD/150"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"CPU/500/100/60,HDD/500/70/45"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));
        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName);
        std::wstring serviceName1 = wformatString("{0}/serviceName1", applicationName);
        std::wstring serviceName2 = wformatString("{0}/serviceName2", applicationName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/40/20,HDD/1.0/30/20")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName1),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/20/10")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName2),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"HDD/1.0/25/15")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 20, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 15, CreateNodeId(0));

        VerifyAllApplicationReservedLoadPerNode(L"CPU", 40, CreateNodeId(1));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 25, CreateNodeId(1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(serviceName1),
            0,
            CreateReplicas(L"P/1, S/2"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 20, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 15, CreateNodeId(0));

        VerifyAllApplicationReservedLoadPerNode(L"CPU", 20, CreateNodeId(1));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 25, CreateNodeId(1));

        VerifyAllApplicationReservedLoadPerNode(L"CPU", 50, CreateNodeId(2));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 45, CreateNodeId(2));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(serviceName2),
            0,
            CreateReplicas(L"S/0, P/2"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 20, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 0, CreateNodeId(0));

        VerifyAllApplicationReservedLoadPerNode(L"CPU", 20, CreateNodeId(1));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 25, CreateNodeId(1));

        VerifyAllApplicationReservedLoadPerNode(L"CPU", 50, CreateNodeId(2));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 20, CreateNodeId(2));
        //-----------------------------------------------------------------------
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 10, 5));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 50, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 35, CreateNodeId(1));


        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"HDD", 10, 5));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 20, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 40, CreateNodeId(1));

        //-----------------------------------------------------------------------
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, serviceName1, L"CPU", 30, 25));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 25, CreateNodeId(1));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 35, CreateNodeId(2));

        //-----------------------------------------------------------------------
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, serviceName2, L"HDD", 35, 30));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 5, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"HDD", 10, CreateNodeId(2));

    }

    void Cases::VerifyApplicationReservationUpdateLoadCost5()
    {
        // single service different situations
        std::wstring testName = L"VerifyApplicationReservationUpdateLoadCost5";

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow, and tests an edge case - execute only in test mode (functional)
            Trace.WriteInfo("PLBAppGroupsTestSource", "Skipping {0} (IsTestMode == false).", testName);
            return;
        }

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        int minimumNodes = 2;
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"CPU/500/100/95"),
            minimumNodes,
            appScaleoutCount));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));
        std::wstring serviceName0 = wformatString("{0}/serviceName0", applicationName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(serviceName0),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"CPU/1.0/30/15")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName0),
            0,
            CreateReplicas(L"P/0, S/1"),
            0));

        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 65, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 80, CreateNodeId(1));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 70, 60));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 25, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 35, CreateNodeId(1));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 100, 100));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(1));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 95, 90));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 5, CreateNodeId(1));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 70, 50));
        fm_->RefreshPLB(Stopwatch::Now());
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 25, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 45, CreateNodeId(1));

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"CPU/1000/150/65"),
            minimumNodes,
            appScaleoutCount));

        fm_->RefreshPLB(Stopwatch::Now());

        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 15, CreateNodeId(1));

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"CPU/1000/150/40"),
            minimumNodes,
            appScaleoutCount));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 30, 15));
        fm_->RefreshPLB(Stopwatch::Now());

        VerifyAllApplicationReservedLoadPerNode(L"CPU", 10, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 25, CreateNodeId(1));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 45, 10));
        fm_->RefreshPLB(Stopwatch::Now());

        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 30, CreateNodeId(1));

        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"CPU/1000/150/0"),
            minimumNodes,
            appScaleoutCount));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName0, L"CPU", 20, 15));
        fm_->RefreshPLB(Stopwatch::Now());

        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(0));
        VerifyAllApplicationReservedLoadPerNode(L"CPU", 0, CreateNodeId(1));
    }

    void Cases::AppGroupsUpgradeSwapBack()
    {
        std::wstring testName = L"AppGroupsUpgradeSwapBack";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PLBConfigScopeChange(RelaxCapacityConstraintForUpgrade, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/1000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/1000"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            1,
            5,
            CreateApplicationCapacities(wformatString(L"CPU/1000/450/0"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/150/100")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/150/100")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType", L"App1", true, CreateMetrics(L"CPU/1/100/100")));

        upgradingFlag_.SetUpgrading(true);

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"P/0,S/1/J"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0,S/1/J"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 1, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 1, CreateReplicas(L"P/1"), 0));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //only 1 replica can be swapped back due to app capacity constraint
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0|1 swap primary 0<=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0|1 void movement on 1", value))) << fatal;
        expect(actionList[0][0] != actionList[1][0]) << fatal;
    }

    void Cases::AppGroupsUpdateCCClosureOnAppUpdate()
    {
        std::wstring testName = L"AppGroupsUpdateCCClosureOnAppUpdate";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PLBConfigScopeChange(MinConstraintCheckInterval, Common::TimeSpan, Common::TimeSpan::FromSeconds(0));
        PLBConfig::KeyDoubleValueMap balancingThresholds;
        balancingThresholds.insert(std::make_pair(std::wstring(L"M1"), 30));
        PLBConfigScopeChange(MetricBalancingThresholds, PLBConfig::KeyDoubleValueMap, balancingThresholds);
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/20"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/40"));
        plb.ProcessPendingUpdatesPeriodicTask();
 
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp1", 1, 4, CreateApplicationCapacities(L"M1/80/20/0")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp2", 1, 4, CreateApplicationCapacities(L"M1/80/20/0")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp3", 1, 3, CreateApplicationCapacities(L"M1/32/8/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestServiceType", L"TestApp1", true, CreateMetrics(L"M1/1/10/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestServiceType", L"TestApp2", true, CreateMetrics(L"M1/1/10/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestServiceType", L"TestApp3", true, CreateMetrics(L"M1/1/2/2")));

        fm_->FuMap.insert(std::make_pair(CreateGuid(1), FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/2"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(2), FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0,S/3"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(3), FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(4), FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(5), FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1,S/2"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(6), FailoverUnitDescription(CreateGuid(6), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/1"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(7), FailoverUnitDescription(CreateGuid(7), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/2"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(8), FailoverUnitDescription(CreateGuid(8), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/3"), 0)));
        fm_->UpdatePlb();

        // Initial placement (N0 in capacity violation):
        // Nodes:            N0(M1:20)    N1(M1:40)    N2(M1: 40)    N3(M1:40)
        // App1, S1, FT1:    P(M1:10)                  S(M1:10)
        // App1, S1, FT2:    P(M1:10)                                S(M1:10)
        // App1, S1, FT3:    P(M1:10)
        // App2, S2, FT4:                 P(M1:10)
        // App2, S2, FT5:                 P(M1:10)     S(M1:10)
        // App3, S3, FT6:                 P(M1:2)
        // App3, S3, FT7:                              P(M1:2)
        // App3, S3, FT8:                                            P(M1:2)

        // Replicas on node N0 are in node capacity violation, hence one of them will be moved
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"ConstraintCheck");
        expect(1u == CountIf(actionList, ActionMatch(L"1|2|3 move primary 0=>*", value))) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Lower down App2 capacity per instance to 15, hence application will end up in violation on node 1
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp2", 1, 4, CreateApplicationCapacities(L"M1/80/15/0")));
        // Lower down App3 scaleout, hence application will end up in scaleout violaion
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp3", 1, 1, CreateApplicationCapacities(L"M1/32/8/0")));

        
        // There are no placements, and cluster is balanced,
        // hence constraint check is run to fix the app per instance capacity violation on node 1
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"ConstraintCheck");

        bool justFixViolation = (CountIf(actionList, ActionMatch(L"4|5 move primary 1=>3", value)) == 1);
        bool fixAndBalance = (CountIf(actionList, ActionMatch(L"4|5 move primary 1=>0", value)) == 1 && CountIf(actionList, ActionMatch(L"1|2|3 move primary 0=>1", value)) == 1);
        bool isOk = justFixViolation || fixAndBalance;
        expect(isOk) << fatal;

        // Fix scaleout violation
        expect(2u == CountIf(actionList, ActionMatch(L"6|7|8 move primary *=>*", value))) << fatal;
    }

    void Cases::AppGroupsUpdateCCClosureOnAppGroupCreation()
    {
        std::wstring testName = L"AppGroupsUpdateCCClosureOnAppGroupCreation";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PLBConfigScopeChange(MinConstraintCheckInterval, Common::TimeSpan, Common::TimeSpan::FromSeconds(0));
        PLBConfig::KeyDoubleValueMap balancingThresholds;
        balancingThresholds.insert(std::make_pair(std::wstring(L"M1"), 40));
        PLBConfigScopeChange(MetricBalancingThresholds, PLBConfig::KeyDoubleValueMap, balancingThresholds);
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/15"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/40"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(ApplicationDescription(std::wstring(L"TestApp1")));
        plb.UpdateApplication(ApplicationDescription(std::wstring(L"TestApp2")));
        plb.UpdateApplication(ApplicationDescription(std::wstring(L"TestApp3")));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestServiceType", L"TestApp1", true, CreateMetrics(L"M1/1/10/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestServiceType", L"TestApp2", true, CreateMetrics(L"M1/1/10/5")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestServiceType", L"TestApp3", true, CreateMetrics(L"M1/1/2/2")));

        fm_->FuMap.insert(std::make_pair(CreateGuid(1), FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(2), FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(3), FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(4), FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(5), FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/1"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(6), FailoverUnitDescription(CreateGuid(6), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/2"), 0)));
        fm_->UpdatePlb();

        // Initial placement (N0 in capacity violation):
        // Nodes:            N0(M1:15)    N1(M1:40)    N2(M1: 40)
        // App1, S1, FT1:    P(M1:10)
        // App1, S1, FT2:    P(M1:10)
        // App2, S2, FT3:                 P(M1:10)
        // App2, S2, FT4:                 P(M1:10)
        // App3, S3, FT5:                 P(M1:2)
        // App3, S3, FT6:                              P(M1:2)

        // Replicas on node N0 are in node capacity violation, hence one of them will be moved
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"ConstraintCheck");
        expect(1u == CountIf(actionList, ActionMatch(L"1|2 move primary 0=>*", value))) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Create AppGroup from TestApp2, which produces per instance capacity violation on node 1
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp2", 1, 3, CreateApplicationCapacities(L"M1/45/15/0")));
        // Create AppGroup from TestApp3, which produces scalecout violation
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp3", 1, 1, CreateApplicationCapacities(L"")));

        // Constraint check closure should be updated to include partitions from TestApp2 appGroup,
        // hence constraint check run would fix the violation
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"ConstraintCheck");
        expect(1u == CountIf(actionList, ActionMatch(L"3|4 move primary 1=>2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"5|6 move primary 1|2=>1|2", value))) << fatal;
    }

    void Cases::AppGroupsUpdateCCClosureOnAppGroupRemoval()
    {
        std::wstring testName = L"AppGroupsUpdateCCClosureOnAppGroupRemoval";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PLBConfigScopeChange(MinConstraintCheckInterval, Common::TimeSpan, Common::TimeSpan::FromSeconds(0));
        PLBConfig::KeyDoubleValueMap balancingThresholds;
        balancingThresholds.insert(std::make_pair(std::wstring(L"M1"), 40));
        PLBConfigScopeChange(MetricBalancingThresholds, PLBConfig::KeyDoubleValueMap, balancingThresholds);
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/15"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/40"));
        plb.ProcessPendingUpdatesPeriodicTask();
 
        plb.UpdateApplication(ApplicationDescription(std::wstring(L"TestApp1")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp2", 1, 2, CreateApplicationCapacities(L"M1/80/15/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestServiceType", L"TestApp1", true, CreateMetrics(L"M1/1/10/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestServiceType", L"TestApp2", true, CreateMetrics(L"M1/1/10/5")));

        fm_->FuMap.insert(std::make_pair(CreateGuid(1), FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(2), FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(3), FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1,S/2"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(4), FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2"), 0)));
        fm_->UpdatePlb();

        // Initial placement (N0 in capacity violation):
        // Nodes:            N0(M1:15)    N1(M1:40)    N2(M1: 40)    N3(M1:40)
        // App1, S1, FT1:    P(M1:10)
        // App1, S1, FT2:    P(M1:10)
        // App2, S2, FT3:                 P(M1:10)     S(M1:5)
        // App2, S2, FT4:                              P(M1:10)
        // App2, S2, FT5:                 P(M1:10)..................S(M1:5)

        // Replicas on node N0 are in node capacity violation, hence one of them will be moved
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"ConstraintCheck");
        expect(1u == CountIf(actionList, ActionMatch(L"1|2|3 move primary 0=>*", value))) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Add new failover unit which produces both scaleout and max node capacity violation for TestApp2 application
        fm_->FuMap.insert(std::make_pair(CreateGuid(5), FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1,S/3"), 0)));
        fm_->UpdatePlb();

        // Convert the application group TestApp2 to a simple application
        plb.UpdateApplication(ApplicationDescription(std::wstring(L"TestApp2")));

        // No movements are expected in ConstraintCheck action,
        // as there are no violaions after applicaion update
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"NoActionNeeded");
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::ScaleoutCountRelaxWithNodeCapacity()
    {
        std::wstring testName = L"ScaleoutCountRelaxWithNodeCapacity";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/100,Memory/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/100,Memory/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/100,Memory/30"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes - no reservation
            1,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestType",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/100/100")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestType",
            std::wstring(L""),
            true,
            CreateMetrics(L"CPU/1.0/0/0,Memory/1.0/30/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // move replica R2 from Node 0 -> Node 2 to fix node capacity
        // scaleoutCount cannot be fixed
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 move primary 0=>2", value))) << fatal;
    }

    void Cases::ScaleoutCountRelaxWithAffinity()
    {
        std::wstring testName = L"ScaleoutCountRelaxWithAffinity";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/45"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/45"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/55"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"CPU/30"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes - no reservation
            1,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService0",
            L"TestType",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/20/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestType",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/30/20")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestType",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/50/30")));

        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(L"TestService3", L"TestType", true, L"", L"TestService0", CreateMetrics(L"CPU/1.0/25/15")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/3"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // move replica R3 from Node 3 -> Node 0 to fix affinity
        // scaleoutCount cannot be fixed
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 move primary 3=>0", value))) << fatal;
    }

    void Cases::ScaleoutCountRelaxNoMovementAllowed()
    {
        std::wstring testName = L"ScaleoutCountRelaxNoMovementAllowed";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        // force only balancing
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(BalancingDelayAfterNodeDown, TimeSpan, TimeSpan::Zero);
        PLBConfigScopeChange(BalancingDelayAfterNewNode, TimeSpan, TimeSpan::Zero);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/45"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/25"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/55"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes - no reservation
            1,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        std::set<NodeId> blockList0;
        blockList0.insert(CreateNodeId(1));
        blockList0.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType0"), std::move(blockList0)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService0",
            L"TestServiceType0",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/30/10")));

        std::set<NodeId> blockList1;
        blockList1.insert(CreateNodeId(0));
        blockList1.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType1"), std::move(blockList1)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestServiceType1",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/20/10")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestType",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // scaleoutCount cannot be fixed
        // check if balancing is going to make worse violation
        // it is not supposed to move replica R2 to Node3 and increase scaleoutCount for App1
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::ScaleoutCountRelaxAllowBalancing()
    {
        std::wstring testName = L"ScaleoutCountRelaxAllowBalancing";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        // force only balancing
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(BalancingDelayAfterNodeDown, TimeSpan, TimeSpan::Zero);
        PLBConfigScopeChange(BalancingDelayAfterNewNode, TimeSpan, TimeSpan::Zero);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/45"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/45"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/55"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes - no reservation
            1,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService0",
            L"TestType",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/30/10")));

        std::set<NodeId> blockList1;
        blockList1.insert(CreateNodeId(0));
        blockList1.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType1"), std::move(blockList1)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestServiceType1",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/20/10")));

        std::set<NodeId> blockList2;
        blockList2.insert(CreateNodeId(1));
        blockList2.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType2"), std::move(blockList2)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestServiceType2",
            std::wstring(L""),
            true,
            CreateMetrics(L"CPU/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // scaleoutCount cannot be fixed
        // allow movement: R0 should be moved from Node0 to Node2
        // it will be more balanced cluster and scaleoutCount for App1 is the same (it is not getting worse)
        expect(1u == CountIf(actionList, ActionMatch(L"0 move primary 0=>2", value))) << fatal;
    }

    void Cases::ScaleoutCountRelaxFixViolations()
    {
        std::wstring testName = L"ScaleoutCountRelaxFixViolations";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/65"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/65"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/40"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App1",
            0,  // MinimumNodes - no reservation
            1,  // MaximumNodes
            CreateApplicationCapacities(L"CPU/100/35/15")));

        std::set<NodeId> blockList0;
        blockList0.insert(CreateNodeId(1));
        blockList0.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType0"), std::move(blockList0)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService0",
            L"TestType0",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/10/10")));

        std::set<NodeId> blockList1;
        blockList1.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::move(blockList1)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestType1",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/20/20")));

        std::set<NodeId> blockList2;
        blockList2.insert(CreateNodeId(0));
        blockList2.insert(CreateNodeId(1));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType2"), std::move(blockList2)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestType2",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/15/10")));

        std::set<NodeId> blockList3;
        blockList3.insert(CreateNodeId(0));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType3"), std::move(blockList3)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService3",
            L"TestType3",
            std::wstring(L"App1"),
            true,
            CreateMetrics(L"CPU/1.0/20/10")));

        std::set<NodeId> blockList4;
        blockList4.insert(CreateNodeId(0));
        blockList4.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType4"), std::move(blockList4)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService4",
            L"TestType4",
            std::wstring(L""),
            true,
            CreateMetrics(L"CPU/1.0/30/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService4"), 0, CreateReplicas(L"P/1"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // ScaleoutCount cannot be fixed completely, but it can be reduced from 3 to 2 by moving replicas on Node0 & Node2 respecting block listed nodes
        // This will fix application capacity on Node1 as well
        // replica of failoverUnit4 will remain on Node1
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 move primary 1=>0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 move primary 1=>2", value))) << fatal;
    }

    void Cases::ScaleoutCountMoveAllReplicasToNewNode()
    {
        std::wstring testName = L"ScaleoutCountMoveAllReplicasToNewNode";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/200"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App",
            0,  // MinimumNodes - no reservation
            1,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        std::set<NodeId> blockList0;
        blockList0.insert(CreateNodeId(1));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType0"), std::move(blockList0)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService0",
            L"TestType0",
            std::wstring(L"App"),
            true,
            CreateMetrics(L"CPU/1.0/40/20")));

        std::set<NodeId> blockList1;
        blockList1.insert(CreateNodeId(0));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::move(blockList1)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestType1",
            std::wstring(L"App"),
            true,
            CreateMetrics(L"CPU/1.0/40/20")));

        std::set<NodeId> blockList2;
        blockList2.insert(CreateNodeId(1));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType2"), std::move(blockList2)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestType2",
            std::wstring(L"App"),
            true,
            CreateMetrics(L"CPU/1.0/40/20")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // move replicas R0, R1 & R2 -> Node 2 to fix scaleout
        expect(3u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 move primary 0=>2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 move primary 1=>2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 move primary 0=>2", value))) << fatal;
    }

    void Cases::ScaleoutCountCorrectNodeCapacityConstraint()
    {
        std::wstring testName = L"ScaleoutCountCorrectNodeCapacityConstraint";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/100"));

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"App",
            0,  // MinimumNodes - no reservation
            1,  // MaximumNodes
            CreateApplicationCapacities(L"")));

        std::set<NodeId> blockList0;
        blockList0.insert(CreateNodeId(1));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType0"), std::move(blockList0)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService0",
            L"TestType0",
            std::wstring(L"App"),
            true,
            CreateMetrics(L"CPU/1.0/40/20")));

        std::set<NodeId> blockList1;
        blockList1.insert(CreateNodeId(0));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::move(blockList1)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestType1",
            std::wstring(L"App"),
            true,
            CreateMetrics(L"CPU/1.0/40/20")));

        std::set<NodeId> blockList2;
        blockList2.insert(CreateNodeId(1));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType2"), std::move(blockList2)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestType2",
            std::wstring(L"App"),
            true,
            CreateMetrics(L"CPU/1.0/40/20")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType3"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService3",
            L"TestType3",
            std::wstring(L""),
            true,
            CreateMetrics(L"CPU/1.0/120/100")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/2"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // move P3 to Node1 to fix node capacity constraint
        expect(1u == CountIf(actionList, ActionMatch(L"3 move primary 2=>1", value))) << fatal;
    }

    void Cases::AppGroupsFixingAlignedAffinityUsingSwaps()
    {
        std::wstring testName = L"AppGroupsFixingAlignedAffinityUsingSwaps";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        int numberOfChildren = 120;

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow - execute only in test mode (functional)
            Trace.WriteInfo("PLBAppGroupsTestSource", "Skipping {0} (IsTestMode == false).", testName);
            return;
        }

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(0, L"FD0", L"UD0", L"M1/10"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(1, L"FD1", L"UD1", L"M1/5"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(2, L"FD2", L"UD2", L"M1/5"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp", 1, 3, CreateApplicationCapacities(L"")));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ParentServiceType"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ChildServiceType"), std::set<NodeId>()));

        plb.UpdateService(ServiceDescription(
            std::wstring(L"ParentService"),
            std::wstring(L"ParentServiceType"),
            std::wstring(L"TestApp"),
            true,                   // isStateful
            std::wstring(L""),           // placementConstraints
            std::wstring(L""),           // affinitizedService
            true,                   // alignedAffinity
            CreateMetrics(L"M1/1/10/5"),
            FABRIC_MOVE_COST_LOW,
            false,                  // onEveryNode
            1,                      // partitionCount
            2,                      // targetReplicaSetSize
            false));                // hasPersistedState
        fm_->FuMap.insert(std::make_pair(CreateGuid(1), FailoverUnitDescription(CreateGuid(1), std::wstring(L"ParentService"), 0, CreateReplicas(L"P/1,S/0"), 0)));

        plb.UpdateService(ServiceDescription(
            std::wstring(L"ChildService"),
            std::wstring(L"ChildServiceType"),
            std::wstring(L"TestApp"),
            true,                               // isStateful
            std::wstring(L""),                       // placementConstraints
            std::wstring(L"ParentService"),          // affinitizedService
            true,                               // alignedAffinity
            CreateMetrics(L""),
            FABRIC_MOVE_COST_LOW,
            false,                              // onEveryNode
            numberOfChildren,                   // partitionCount
            2,                                  // targetReplicaSetSize
            true));                             // hasPersistedState

        for (int i = 0; i<numberOfChildren; i++)
        {
            fm_->FuMap.insert(std::make_pair(CreateGuid(i + 2), FailoverUnitDescription(CreateGuid(i + 2), std::wstring(L"ChildService"), 0, CreateReplicas(L"P/1,S/0"), 0)));
        }
        fm_->UpdatePlb();
        fm_->Clear();

        // Initial placement:
        // Nodes:   |   N0(M1:10)    |   N2(M1:5)     |   N3(M1:5)    |
        // Parent:  | Parent - S     | Parent - P     |               |
        // Child:   | P1 - S         | P1 - P         |               |
        //          | P2 - S         | P2 - P         |               |

        // Fixing node capacity and newly created affinity violations
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Create the expected action lists
        std::wstring swapPrimaryList = L"";
        for (int i = 1; i < numberOfChildren + 2; i++)
        {
            swapPrimaryList += std::to_wstring(i);
            if (i < numberOfChildren + 1)
            {
                swapPrimaryList += L"|";
            }
        }
        swapPrimaryList += L" swap primary 1<=>0";
        expect(121u == actionList.size()) << fatal;
        expect(121u == CountIf(actionList, ActionMatch(swapPrimaryList, value))) << fatal;
    }

    void Cases::AppGroupsFixingAlignedAffinityDWScenario()
    {
        std::wstring testName = L"AppGroupsFixingAlignedAffinityDWScenario";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow, and tests an edge case - execute only in test mode (functional)
            Trace.WriteInfo("PLBAppGroupsTestSource", "Skipping {0} (IsTestMode == false).", testName);
            return;
        }

        PlacementAndLoadBalancing & plb = fm_->PLB;
        int numberOfParents = 3;
        int numberOfChildren = 120;

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(0, L"FD0", L"UD0", L"CPU/15"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(1, L"FD1", L"UD1", L"CPU/15"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(2, L"FD2", L"UD2", L"CPU/15"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"DWComputeApp", 1, 3, CreateApplicationCapacities(L"CPU/100/30/0")));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"LogicalServerComputeType"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"DistributionDBType"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"CacheType"), std::set<NodeId>()));

        for (int i = 0; i < numberOfParents; i++)
        {
            plb.UpdateService(ServiceDescription(
                std::wstring(L"LogicalServerCompute" + std::to_wstring(i)),
                std::wstring(L"LogicalServerComputeType"),
                std::wstring(L"DWComputeApp"),
                true,                   // isStateful
                std::wstring(L""),           // placementConstraints
                std::wstring(L""),           // affinitizedService
                true,                   // alignedAffinity
                CreateMetrics(L"CPU/1/10/5"),
                FABRIC_MOVE_COST_LOW,
                false,                  // onEveryNode
                1,                      // partitionCount
                2,                      // targetReplicaSetSize
                false));                // hasPersistedState
        }
        fm_->FuMap.insert(std::make_pair(CreateGuid(1), FailoverUnitDescription(CreateGuid(1), std::wstring(L"LogicalServerCompute0"), 0, CreateReplicas(L"P/1,S/0"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(2), FailoverUnitDescription(CreateGuid(2), std::wstring(L"LogicalServerCompute1"), 0, CreateReplicas(L"P/1,S/2"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(3), FailoverUnitDescription(CreateGuid(3), std::wstring(L"LogicalServerCompute2"), 0, CreateReplicas(L"P/2,S/0"), 0)));


        for (int i = 0; i < numberOfChildren; i++)
        {
            for (int j = 0; j < numberOfParents; j++)
            {
                plb.UpdateService(ServiceDescription(
                    std::wstring(L"Cache" + std::to_wstring(i*numberOfParents + j)),
                    std::wstring(L"CacheType"),
                    std::wstring(L"DWComputeApp"),
                    true,                                                   // isStateful
                    std::wstring(L""),                                           // placementConstraints
                    std::wstring(L"LogicalServerCompute" + std::to_wstring(j)),  // affinitizedService
                    true,                                                   // alignedAffinity
                    CreateMetrics(L"Disk/1/10/10"),
                    FABRIC_MOVE_COST_LOW,
                    false,                                                  // onEveryNode
                    1,                                                      // partitionCount
                    2,                                                      // targetReplicaSetSize
                    true));                                                 // hasPersistedState

                plb.UpdateService(ServiceDescription(
                    std::wstring(L"DistributionDB" + std::to_wstring(i*numberOfParents + j)),
                    std::wstring(L"DistributionDBType"),
                    std::wstring(L"DWComputeApp"),
                    true,                                                   // isStateful
                    std::wstring(L""),                                           // placementConstraints
                    std::wstring(L"LogicalServerCompute" + std::to_wstring(j)),  // affinitizedService
                    true,                                                   // alignedAffinity
                    CreateMetrics(L"Disk/1/10/10"),
                    FABRIC_MOVE_COST_LOW,
                    false,                                                  // onEveryNode
                    1,                                                      // partitionCount
                    2,                                                      // targetReplicaSetSize
                    false));                                                // hasPersistedState
            }

            fm_->FuMap.insert(std::make_pair(CreateGuid(4 + i),
                FailoverUnitDescription(CreateGuid(4 + i), std::wstring(L"Cache" + std::to_wstring(i*numberOfParents + 0)), 0, CreateReplicas(L"P/1,S/0"), 0)));
            fm_->FuMap.insert(std::make_pair(CreateGuid((4 + numberOfChildren) + i),
                FailoverUnitDescription(CreateGuid((4 + numberOfChildren) + i), std::wstring(L"DistributionDB" + std::to_wstring(i*numberOfParents + 0)), 0, CreateReplicas(L"P/1"), 0)));
            fm_->FuMap.insert(std::make_pair(CreateGuid((4 + 2*numberOfChildren) + i),
                FailoverUnitDescription(CreateGuid((4 + 2*numberOfChildren) + i), std::wstring(L"Cache" + std::to_wstring(i*numberOfParents + 1)), 0, CreateReplicas(L"P/1,S/2"), 0)));
            fm_->FuMap.insert(std::make_pair(CreateGuid((4 + 3*numberOfChildren) + i),
                FailoverUnitDescription(CreateGuid((4 + 3*numberOfChildren) + i), std::wstring(L"DistributionDB" + std::to_wstring(i*numberOfParents + 1)), 0, CreateReplicas(L"P/1"), 0)));
            fm_->FuMap.insert(std::make_pair(CreateGuid((4 + 4*numberOfChildren) + i),
                FailoverUnitDescription(CreateGuid((4 + 4*numberOfChildren) + i), std::wstring(L"Cache" + std::to_wstring(i*numberOfParents + 2)), 0, CreateReplicas(L"P/2,S/0"), 0)));
            fm_->FuMap.insert(std::make_pair(CreateGuid((4 + 5*numberOfChildren) + i),
                FailoverUnitDescription(CreateGuid((4 + 5*numberOfChildren) + i), std::wstring(L"DistributionDB" + std::to_wstring(i*numberOfParents + 2)), 0, CreateReplicas(L"P/2"), 0)));
        }
        fm_->UpdatePlb();
        fm_->Clear();

        // Initial placement:
        // Nodes:   |   N0(CPU:10)   |   N1(CPU:10)   |   N2(CPU: 10)   |
        // LSCs:    | LSC1s   LSC3s  | LSC1p   LSC2p  | LSC2s    LSC3p  |
        // Caches:  | C1s     C3s    | C1p     C2p    | C2s      C3p    |
        // DBs:     |                | DB1p    DB2p   |          DB3p   |

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Create the expected action lists
        std::wstring swapPrimaryList = L"1|";
        std::wstring movePrimaryList = L"";
        for (int i = 0; i < numberOfChildren; i++)
        {
            swapPrimaryList += std::to_wstring(4 + i);
            movePrimaryList += std::to_wstring((4 + numberOfChildren) + i);
            if (i < numberOfChildren - 1)
            {
                swapPrimaryList += L"|";
                movePrimaryList += L"|";
            }
        }
        swapPrimaryList += L" swap primary 1<=>0";
        movePrimaryList += L" move primary 1=>0";
        expect(241u == actionList.size()) << fatal;
        expect(121u == CountIf(actionList, ActionMatch(swapPrimaryList, value))) << fatal;
        expect(120u == CountIf(actionList, ActionMatch(movePrimaryList, value))) << fatal;
    }

    void Cases::PLB_AppGroupsIncrementalConstraintCheckFix()
    {
        std::wstring testName = L"PLB_AppGroupsIncrementalConstraintCheckFix";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PLBConfigScopeChange(ConstraintCheckSearchTimeout, TimeSpan, Common::TimeSpan::FromSeconds(0.5));
        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, -1);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        int numOfNodes = 9;
        int numOfServices = 100;

        for (int i = 0; i < numOfNodes; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"M1/300"));
        }
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = L"fabric:/LoadBalancingAppType";
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            1,
            4,
            CreateApplicationCapacities(wformatString(L""))));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceTypeTest"), std::set<NodeId>()));

        for (int serviceIndex = 0; serviceIndex < numOfServices; serviceIndex++)
        {
            std::wstring serviceName = wformatString("Service_{0}",serviceIndex);
            plb.UpdateService(CreateServiceDescriptionWithApplication(serviceName, L"ServiceTypeTest", applicationName, true, CreateMetrics(L"M1/1.0/4/4")));
            std::wstring replicaString = wformatString("P/{0},S/{1},S/{2}", serviceIndex % numOfNodes, (serviceIndex + 1) % numOfNodes, (serviceIndex + 2) % numOfNodes);
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(serviceIndex), std::wstring(serviceName), 0, CreateReplicas(replicaString), 0));
        }

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        VerifyPLBAction(plb, L"ConstraintCheck");
        expect(0u != actionList.size()) << fatal;
    }

    void Cases::ApplicationCreateDeleteServiceCreateTest()
    {
        std::wstring testName = L"BalancingInterruptedByApplicationUpdateNoScaleoutTest";
        Trace.WriteInfo("PLBBalancingTestSource", "{0}", testName);
        std::wstring metric = L"myMetric";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, wformatString("{0}/200", metric)));
        }

        plb.UpdateApplication(ApplicationDescription(std::wstring(L"App1"), std::map<std::wstring, ApplicationCapacitiesDescription>(), 1));
        plb.DeleteApplication(L"App1");

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        ErrorCode error = plb.UpdateService(CreateServiceDescriptionWithApplication(serviceName, testType, L"App1", true, CreateMetrics(wformatString("{0}/1/50/50", metric))));
        expect(error.ReadValue() == ErrorCodeValue::ApplicationInstanceDeleted) << fatal;
    }

    void Cases::AppGroupsReservationInsufficientCapacity()
    {
        std::wstring testName = L"AppGroupsReservationInsufficientCapacity";
        Trace.WriteInfo("PLBAppGroupsTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        int nodeCount = 3;
        int nodeIndex = 0;
        int guidIndex = 0;

        for (int i = 0; i < nodeCount; ++i)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", L"", std::map<std::wstring, std::wstring>(), L"", true));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring appName = L"App1";
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            appName,
            1,
            241,
            CreateApplicationCapacities(wformatString(L"DwNodeUnit/241/1/1"))));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        for (int i = 0; i < 3; ++i)
        {
            auto serviceName = wformatString(L"{0}_Service_{1}", appName, i);
            plb.UpdateService(CreateServiceDescriptionWithApplication(std::wstring(serviceName), L"TestType", std::wstring(appName), true, CreateMetrics(L"DwNodeUnit/0/1/0")));
        }

        for (int i = 0; i < 3; ++i)
        {
            auto serviceName = wformatString(L"{0}_Service_{1}", appName, i);
            auto replicaPlacement = wformatString(L"P/{0}", nodeIndex++);
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(guidIndex++), std::wstring(serviceName),
                0, CreateReplicas(std::wstring(replicaPlacement)), 0));
        }

        appName = L"App2";
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            appName,
            1,
            241,
            CreateApplicationCapacities(wformatString(L"DwNodeUnit/241/1/1"))));

        for (int i = 0; i < 3; ++i)
        {
            auto serviceName = wformatString(L"{0}_Service_{1}", appName, i);
            plb.UpdateService(CreateServiceDescriptionWithApplication(std::wstring(serviceName), L"TestType", std::wstring(appName), true, CreateMetrics(L"DwNodeUnit/0/1/0")));
        }

        for (int i = 0; i < 3; ++i)
        {
            auto serviceName = wformatString(L"{0}_Service_{1}", appName, i);
            auto replicaPlacement = wformatString(L"P/{0}", nodeIndex++);
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(guidIndex++), std::wstring(serviceName),
                0, CreateReplicas(std::wstring(replicaPlacement)), 0));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        std::wstring metric1 = L"MyMetric1";
        std::wstring metric2 = L"DwNodeUnit";

        // there should be domain merge
        plb.UpdateService(CreateServiceDescription(L"Service1", L"TestType", true, CreateMetrics(wformatString("{0}/1.0/1/1", metric1))));
        plb.UpdateService(CreateServiceDescription(L"Service2", L"TestType", true, CreateMetrics(wformatString("{0}/1.0/1/1,{1}/1.0/1/1", metric1, metric2))));

        plb.ProcessPendingUpdatesPeriodicTask();

        // 2 applications with reserved load = 1 => reserved capacity and load = 2
        VerifyReservedCapacityAndLoad(metric2, 2, 2);

        // verify that creating new app will succeed
        appName = L"App3";
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            appName,
            1,
            241,
            CreateApplicationCapacities(wformatString(L"DwNodeUnit/241/1/1"))));

        fm_->RefreshPLB(Stopwatch::Now());

        // 3 applications with reserved load = 1 => reserved capacity = 3
        // reserved load for app3 still doesn't exist
        VerifyReservedCapacityAndLoad(metric2, 3, 2);
    }

    static const boost::ut::suite<"TestPLBAppGroupsSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestPLBAppGroupsSuite/AppGroupsReservationAssertNoneReplicaRepro"_test = [] { Cases().AppGroupsReservationAssertNoneReplicaRepro(); };
        "TestPLBAppGroupsSuite/AppGroupsComplexCase"_test = [] { Cases().AppGroupsComplexCase(); };
        "TestPLBAppGroupsSuite/AppGroupsReservationAssertRepro"_test = [] { Cases().AppGroupsReservationAssertRepro(); };
        "TestPLBAppGroupsSuite/AppGroupsDownNodeScaleout"_test = [] { Cases().AppGroupsDownNodeScaleout(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementWithViolation"_test = [] { Cases().AppGroupsPlacementWithViolation(); };
        "TestPLBAppGroupsSuite/AppGroupsDownNodeAppCapacity"_test = [] { Cases().AppGroupsDownNodeAppCapacity(); };
        "TestPLBAppGroupsSuite/AppGroupsReservationSBAndShouldDisappear"_test = [] { Cases().AppGroupsReservationSBAndShouldDisappear(); };
        "TestPLBAppGroupsSuite/AppGroupsReservationNewReplicaViolation"_test = [] { Cases().AppGroupsReservationNewReplicaViolation(); };
        "TestPLBAppGroupsSuite/ReallyBigPartitionLoadTest"_test = [] { Cases().ReallyBigPartitionLoadTest(); };
        "TestPLBAppGroupsSuite/ReservedLoadBasicTest"_test = [] { Cases().ReservedLoadBasicTest(); };
        "TestPLBAppGroupsSuite/ReservedLoadAboveAndBelow"_test = [] { Cases().ReservedLoadAboveAndBelow(); };
        "TestPLBAppGroupsSuite/ReservedLoadWithApplicationUpdate"_test = [] { Cases().ReservedLoadWithApplicationUpdate(); };
        "TestPLBAppGroupsSuite/ReservedLoadWithDefragmentation"_test = [] { Cases().ReservedLoadWithDefragmentation(); };
        "TestPLBAppGroupsSuite/ApplicationUpdateWithReservation"_test = [] { Cases().ApplicationUpdateWithReservation(); };
        "TestPLBAppGroupsSuite/ApplicationUpdateWithOutsideService"_test = [] { Cases().ApplicationUpdateWithOutsideService(); };
        "TestPLBAppGroupsSuite/PlacementWithAppGroupReservation"_test = [] { Cases().PlacementWithAppGroupReservation(); };
        "TestPLBAppGroupsSuite/ConstraintCheckScaleoutCountZero"_test = [] { Cases().ConstraintCheckScaleoutCountZero(); };
        "TestPLBAppGroupsSuite/ConstraintCheckStandBy"_test = [] { Cases().ConstraintCheckStandBy(); };
        "TestPLBAppGroupsSuite/ConstraintCheckStandBy1"_test = [] { Cases().ConstraintCheckStandBy1(); };
        "TestPLBAppGroupsSuite/ScaleoutViolationWithStandByTest"_test = [] { Cases().ScaleoutViolationWithStandByTest(); };
        "TestPLBAppGroupsSuite/ConstraintCheckWithAppGroupReservation"_test = [] { Cases().ConstraintCheckWithAppGroupReservation(); };
        "TestPLBAppGroupsSuite/AppGroupsUpgradeNegativeLoadDiff"_test = [] { Cases().AppGroupsUpgradeNegativeLoadDiff(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementClosureTest1"_test = [] { Cases().AppGroupsPlacementClosureTest1(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementClosureTest2"_test = [] { Cases().AppGroupsPlacementClosureTest2(); };
        "TestPLBAppGroupsSuite/AppGroupsPartialConstraintCheck1"_test = [] { Cases().AppGroupsPartialConstraintCheck1(); };
        "TestPLBAppGroupsSuite/AppGroupsPartialConstraintCheck2"_test = [] { Cases().AppGroupsPartialConstraintCheck2(); };
        "TestPLBAppGroupsSuite/AppGroupsUpgradeNodeCapacity"_test = [] { Cases().AppGroupsUpgradeNodeCapacity(); };
        "TestPLBAppGroupsSuite/AppGroupsUpgradeDifferentApps"_test = [] { Cases().AppGroupsUpgradeDifferentApps(); };
        "TestPLBAppGroupsSuite/AppGroupsUpgradeShouldDisappear"_test = [] { Cases().AppGroupsUpgradeShouldDisappear(); };
        "TestPLBAppGroupsSuite/AppGroupsAffinityBasicUpgradeTest"_test = [] { Cases().AppGroupsAffinityBasicUpgradeTest(); };
        "TestPLBAppGroupsSuite/AppGroupsAffinityBothInUpgrade"_test = [] { Cases().AppGroupsAffinityBothInUpgrade(); };
        "TestPLBAppGroupsSuite/AppGroupsAffinityAdvancedUpgradeTest"_test = [] { Cases().AppGroupsAffinityAdvancedUpgradeTest(); };
        "TestPLBAppGroupsSuite/AppGroupsMetricConnectionsTest"_test = [] { Cases().AppGroupsMetricConnectionsTest(); };
        "TestPLBAppGroupsSuite/ScaleoutConstraintReplicaStateNoneDropped"_test = [] { Cases().ScaleoutConstraintReplicaStateNoneDropped(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementWithReservation"_test = [] { Cases().AppGroupsPlacementWithReservation(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementWithReservationMultipleReplicasCantPlaceTest"_test = [] { Cases().AppGroupsPlacementWithReservationMultipleReplicasCantPlaceTest(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementWithReservationAndMetricWithoutService"_test = [] { Cases().AppGroupsPlacementWithReservationAndMetricWithoutService(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementWithReservationCantPlace"_test = [] { Cases().AppGroupsPlacementWithReservationCantPlace(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementMultipleAppsWithReservationCantPlace"_test = [] { Cases().AppGroupsPlacementMultipleAppsWithReservationCantPlace(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementWithReservationMultipleReplicasTest"_test = [] { Cases().AppGroupsPlacementWithReservationMultipleReplicasTest(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementWithPartialReservationTest"_test = [] { Cases().AppGroupsPlacementWithPartialReservationTest(); };
        "TestPLBAppGroupsSuite/AppGroupsPlacementWithStandByAndReservationTest"_test = [] { Cases().AppGroupsPlacementWithStandByAndReservationTest(); };
        "TestPLBAppGroupsSuite/AppGroupsCapacityViolationWithStandByAndReservationTest"_test = [] { Cases().AppGroupsCapacityViolationWithStandByAndReservationTest(); };
        "TestPLBAppGroupsSuite/AppGroupsDropWithReservationTest"_test = [] { Cases().AppGroupsDropWithReservationTest(); };
        "TestPLBAppGroupsSuite/AppGroupsUpgradeSwapWithReservationTest"_test = [] { Cases().AppGroupsUpgradeSwapWithReservationTest(); };
        "TestPLBAppGroupsSuite/AppGroupsReservedLoadMoveBasicTest"_test = [] { Cases().AppGroupsReservedLoadMoveBasicTest(); };
        "TestPLBAppGroupsSuite/AppGroupsReservedLoadMoveMultiMetricTest"_test = [] { Cases().AppGroupsReservedLoadMoveMultiMetricTest(); };
        "TestPLBAppGroupsSuite/AppGroupsReservedLoadMoveMultiMetricEdgeCaseTest"_test = [] { Cases().AppGroupsReservedLoadMoveMultiMetricEdgeCaseTest(); };
        "TestPLBAppGroupsSuite/AppGroupsReservedLoadNodeCapacityTest"_test = [] { Cases().AppGroupsReservedLoadNodeCapacityTest(); };
        "TestPLBAppGroupsSuite/AppGroupsZeroLoadReplicaPlacement"_test = [] { Cases().AppGroupsZeroLoadReplicaPlacement(); };
        "TestPLBAppGroupsSuite/AppGroupsPromoteSBPlacementCheck"_test = [] { Cases().AppGroupsPromoteSBPlacementCheck(); };
        "TestPLBAppGroupsSuite/AppGroupsUpdateAppLoadOnAddAndDropMoves"_test = [] { Cases().AppGroupsUpdateAppLoadOnAddAndDropMoves(); };
        "TestPLBAppGroupsSuite/AppGroupsUpdateAppLoadInPlacementWithMove"_test = [] { Cases().AppGroupsUpdateAppLoadInPlacementWithMove(); };
        "TestPLBAppGroupsSuite/AppGroupsUpdateAppLoadMultipleMetrics"_test = [] { Cases().AppGroupsUpdateAppLoadMultipleMetrics(); };
        "TestPLBAppGroupsSuite/AppGroupsUpdateAppLoadMultipleApps"_test = [] { Cases().AppGroupsUpdateAppLoadMultipleApps(); };
        "TestPLBAppGroupsSuite/PromoteSecondaryWithApplicationReservation"_test = [] { Cases().PromoteSecondaryWithApplicationReservation(); };
        "TestPLBAppGroupsSuite/PromoteSecondaryWithMultipleApplicationReservation"_test = [] { Cases().PromoteSecondaryWithMultipleApplicationReservation(); };
        "TestPLBAppGroupsSuite/PromoteSecondaryWithMultipleApplicationReservation2"_test = [] { Cases().PromoteSecondaryWithMultipleApplicationReservation2(); };
        "TestPLBAppGroupsSuite/PromoteSecondaryWithApplicationReservationServiceNoMetric"_test = [] { Cases().PromoteSecondaryWithApplicationReservationServiceNoMetric(); };
        "TestPLBAppGroupsSuite/PromoteSecondaryWithApplicationReservationSecondaryNoLoad"_test = [] { Cases().PromoteSecondaryWithApplicationReservationSecondaryNoLoad(); };
        "TestPLBAppGroupsSuite/PromoteSecondaryWithApplicationReservationAndApplicationUpdate"_test = [] { Cases().PromoteSecondaryWithApplicationReservationAndApplicationUpdate(); };
        "TestPLBAppGroupsSuite/PromoteSecondaryWithApplicationReservationServiceNoMetricApplicationUpdate"_test = [] { Cases().PromoteSecondaryWithApplicationReservationServiceNoMetricApplicationUpdate(); };
        "TestPLBAppGroupsSuite/PromoteSecondaryWithApplicationReservationMultipleMetrics"_test = [] { Cases().PromoteSecondaryWithApplicationReservationMultipleMetrics(); };
        "TestPLBAppGroupsSuite/PromoteSecondaryWithApplicationReservationMultipleMetricsMergeServiceDomain"_test = [] { Cases().PromoteSecondaryWithApplicationReservationMultipleMetricsMergeServiceDomain(); };
        "TestPLBAppGroupsSuite/ApplicationUpdateWithReservationAndClusterCapacity"_test = [] { Cases().ApplicationUpdateWithReservationAndClusterCapacity(); };
        "TestPLBAppGroupsSuite/VerifyApplicationReservationUpdateLoadCost"_test = [] { Cases().VerifyApplicationReservationUpdateLoadCost(); };
        "TestPLBAppGroupsSuite/VerifyApplicationReservationUpdateLoadCost2"_test = [] { Cases().VerifyApplicationReservationUpdateLoadCost2(); };
        "TestPLBAppGroupsSuite/VerifyApplicationReservationUpdateLoadCost3"_test = [] { Cases().VerifyApplicationReservationUpdateLoadCost3(); };
        "TestPLBAppGroupsSuite/VerifyApplicationReservationUpdateLoadCost4"_test = [] { Cases().VerifyApplicationReservationUpdateLoadCost4(); };
        "TestPLBAppGroupsSuite/VerifyApplicationReservationUpdateLoadCost5"_test = [] { Cases().VerifyApplicationReservationUpdateLoadCost5(); };
        "TestPLBAppGroupsSuite/AppGroupsUpgradeSwapBack"_test = [] { Cases().AppGroupsUpgradeSwapBack(); };
        "TestPLBAppGroupsSuite/AppGroupsUpdateCCClosureOnAppUpdate"_test = [] { Cases().AppGroupsUpdateCCClosureOnAppUpdate(); };
        "TestPLBAppGroupsSuite/AppGroupsUpdateCCClosureOnAppGroupCreation"_test = [] { Cases().AppGroupsUpdateCCClosureOnAppGroupCreation(); };
        "TestPLBAppGroupsSuite/AppGroupsUpdateCCClosureOnAppGroupRemoval"_test = [] { Cases().AppGroupsUpdateCCClosureOnAppGroupRemoval(); };
        "TestPLBAppGroupsSuite/ScaleoutCountRelaxWithNodeCapacity"_test = [] { Cases().ScaleoutCountRelaxWithNodeCapacity(); };
        "TestPLBAppGroupsSuite/ScaleoutCountRelaxWithAffinity"_test = [] { Cases().ScaleoutCountRelaxWithAffinity(); };
        "TestPLBAppGroupsSuite/ScaleoutCountRelaxNoMovementAllowed"_test = [] { Cases().ScaleoutCountRelaxNoMovementAllowed(); };
        "TestPLBAppGroupsSuite/ScaleoutCountRelaxAllowBalancing"_test = [] { Cases().ScaleoutCountRelaxAllowBalancing(); };
        "TestPLBAppGroupsSuite/ScaleoutCountRelaxFixViolations"_test = [] { Cases().ScaleoutCountRelaxFixViolations(); };
        "TestPLBAppGroupsSuite/ScaleoutCountMoveAllReplicasToNewNode"_test = [] { Cases().ScaleoutCountMoveAllReplicasToNewNode(); };
        "TestPLBAppGroupsSuite/ScaleoutCountCorrectNodeCapacityConstraint"_test = [] { Cases().ScaleoutCountCorrectNodeCapacityConstraint(); };
        "TestPLBAppGroupsSuite/AppGroupsFixingAlignedAffinityUsingSwaps"_test = [] { Cases().AppGroupsFixingAlignedAffinityUsingSwaps(); };
        "TestPLBAppGroupsSuite/AppGroupsFixingAlignedAffinityDWScenario"_test = [] { Cases().AppGroupsFixingAlignedAffinityDWScenario(); };
        "TestPLBAppGroupsSuite/PLB_AppGroupsIncrementalConstraintCheckFix"_test = [] { Cases().PLB_AppGroupsIncrementalConstraintCheckFix(); };
        "TestPLBAppGroupsSuite/ApplicationCreateDeleteServiceCreateTest"_test = [] { Cases().ApplicationCreateDeleteServiceCreateTest(); };
        "TestPLBAppGroupsSuite/AppGroupsReservationInsufficientCapacity"_test = [] { Cases().AppGroupsReservationInsufficientCapacity(); };
    };
    }

    void TestPLBAppGroups::VerifyAllApplicationReservedLoadPerNode(std::wstring const& metricName, std::int64_t expectedReservedLoad, Federation::NodeId nodeId)
    {
        PlacementAndLoadBalancingTestHelper const& plbTestHelper = fm_->PLBTestHelper;
        std::int64_t reservedLoad(0);
        
        plbTestHelper.GetReservedLoadNode(metricName, reservedLoad, nodeId);

        Trace.WriteInfo("PLBAppGroupsTestSource", "VerifyAllApplicationReservedLoadPerNode: All reservations on node {1} : {2} (expected {3})",
            nodeId,
            reservedLoad,
            expectedReservedLoad);

        expect(reservedLoad == expectedReservedLoad) << fatal;
    }

    void TestPLBAppGroups::VerifyReservedCapacityAndLoad(std::wstring const& metricName,
        std::int64_t expectedReservedCapacity,
        std::int64_t expectedReservedLoadUsed)
    {
        PlacementAndLoadBalancingTestHelper const& plbTestHelper = fm_->PLBTestHelper;
        std::int64_t reservedCapacity(0);
        std::int64_t reservedLoadUsed(0);

        plbTestHelper.GetReservedLoad(metricName, reservedCapacity, reservedLoadUsed);

        Trace.WriteInfo("PLBAppGroupsTestSource", "VerifyReservedCapacityAndLoad: Capacity: {0} (expected {1}), loadUsed: {2} (expected {3})",
            reservedCapacity,
            expectedReservedCapacity,
            reservedLoadUsed,
            expectedReservedLoadUsed);

        expect(true) << fatal;
        expect(reservedCapacity == expectedReservedCapacity) << fatal;
        expect(reservedLoadUsed == expectedReservedLoadUsed) << fatal;
    }

    bool TestPLBAppGroups::ClassSetup()
    {
        Trace.WriteInfo("PLBAppGroupsTestSource", "Random seed: {0}", PLBConfig::GetConfig().InitialRandomSeed);

        fm_ = std::make_shared<TestFM>();

        upgradingFlag_.SetUpgrading(true);

        return true;
    }

    bool TestPLBAppGroups::TestSetup()
    {
        fm_->Load();

        return true;
    }

    bool TestPLBAppGroups::ClassCleanup()
    {
        Trace.WriteInfo("PLBConstraintCheckTestSource", "Cleaning up the class.");

        // Dispose PLB
        fm_->PLBTestHelper.Dispose();

        return true;
    }
}
