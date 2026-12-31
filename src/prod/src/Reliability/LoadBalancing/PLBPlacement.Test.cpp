// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TestFM.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.failover.config;

using boost::ut::expect;
using boost::ut::fatal;

namespace PlacementAndLoadBalancingUnitTest
{
    using namespace Common;
    using namespace Federation;
    using namespace Reliability::LoadBalancingComponent;

    class TestPLBPlacement
    {
    protected:
        TestPLBPlacement() {
            expect(ClassSetup()) << fatal;
            expect(TestSetup()) << fatal;
        }

        ~TestPLBPlacement()
        {
            expect(ClassCleanup()) << fatal;
        }

        bool ClassSetup();
        bool ClassCleanup();
        bool TestSetup();

        void PlacementWithUpgradeAndStandByReplicasHelper(std::wstring testName, PlacementAndLoadBalancing & plb);
        void PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Helper(
            std::wstring testName,
            PlacementAndLoadBalancing & plb,
            std::wstring & volatileParentService,
            std::wstring & volatileChildService,
            std::wstring & persistedParentService,
            std::wstring & persistedChildService);

        void PlacementMissingReplicasWithQuorumBasedDomainHelper(PlacementAndLoadBalancing & plb, bool fdTreeExists);

        void PlacementWithExistingReplicaMoveThrottleTestHelper(bool placementExpected);

        void NodeBufferPercentageWithPrimaryToBePlacedTest();

        void UseHeuristicDuringPlacementOfHugeBatchTest();

        void PlacementOnNodeWithShouldDisapperLoadTestHelper(std::wstring const& testName, bool featureSwitch);

        std::shared_ptr<TestFM> fm_;
        Reliability::FailoverUnitFlags::Flags upgradingFlag_;
        Reliability::FailoverUnitFlags::Flags swappingPrimaryFlag_;
    };

    namespace TestPLBPlacementSuite
    {
    struct Cases : TestPLBPlacement
    {
        void PlacementBasicTest();
        void PromoteAndSwapbackPlacementConstraint();
        void PlacementPreferredPrimary();
        void PlacementWithLBDomainTest();
        void PlacementWithFailoverUnitVersionChange();
        void PlacementBalancedTest();
        void PlacementAffinityNoParentPartition();
        void PlacementFaultDomainDeactivationCompleteNodes();
        void PlacementFaultDomainSafetyCheckCompleteNodes();
        void PlacementFaultDomainDeactivatedNodesBlockList();
        void PlacementWithStandbyTest();
        void PlacementWithUpgradeTest1();
        void PlacementWithServiceUpdate();
        void PlacementWithUpgradeTest2();
        void PlacementWithUpgradeTest3();
        void PlacementWithUpgradeTest4();
        void PlacementWithUpgradeTest5();
        void PlacementWithUpgradeWithPreferredLocationConstraintTest();
        void PlacementWithUpgradeAndPrimaryToBeSwappedOutAndMissingReplicasTest();
        void PlacementWithUpgradeAndStandByReplicasTest();
        void PlacementWithUpgradeAndStandByReplicasWithNoTransientOvercommitTest();
        void PlacementWithUpgradeTest7();
        void PlacementWithUpgradeTest8();
        void PlacementWithUpgradeTest9();
        void PlacementWithUpgradeTest10();
        void PlacementWithUpgradeWithDeactivatingNodesTest();
        void PlacementWithUpgradeWithDeactivatingNodesAndWithSt1Test();
        void PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test1();
        void PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test2();
        void PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test3();
        void PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test4();
        void PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test1();
        void PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test2();
        void PlacementWithUpgradeTest11();
        void PlacementAddPrimaryToNodeWithStandByTest();
        void PlacementAddSecondaryToNodeWithStandByTest();
        void PlacementAddSecondaryBySelectingStandByTest();
        void PlacementWithoutDefaultLoadTest();
        void PlacementWithDefaultLoadTest();
        void PlacementWithServiceOnEveryNodeDefaultLoadConfig();
        void PlacementFaultDomainWithDeactivation();
        void PlacementFaultDomainMultiLevelWithDeactivation();
        void PlacementWithCapacityTest();
        void PlacementWithCapacityTest2();
        void PlacementWithBlockListTest();
        void PlacementOnAllNodesWithBlockListTest();
        void PlacementWithFaultDomainTest();
        void PlacementWithFaultDomainAndUpgradeDomainTest();
        void PlacementWithUpgradeDomainAndPlacementConstraints();
        void PlacementWithSkewFaultDomainAndUpgradeDomainTest();
        void PlacementWithFaultDomainAndBlockListTest();
        void PlacementWithAffinityTest();
        void PlacementWithAffinityTest2();
        void PlacementWithAffinityTest3();
        void PlacementWithAffinityTest4();
        void PlacementWithAffinityTest5();
        void PlacementWithAffinityTest6();
        void PlacementWithAffinityTest7();
        void PlacementWithAffinityTest8();
        void PlacementWithAffinityTest9();
        void PlacementWithAffinityTest10();
        void PlacementWithAffinityNonPrimaryAlignmentTest();
        void PlacementWithAffinityAndBlockList();
        void PlacementWithAffinityChildTargetLargerDropParentReplica();
        void PlacementWithAffinityChildTargetLargerDropChildReplicas();
        void PlacementWithAffinityChildTargetLargerDropParentReplicaBelowTarget();
        void PlacementWithAffinityChildTargetLargerDropChildAndParentReplicas();
        void PlacementWithAffinityChildTargetLargerDropChildToBeDropped();
        void PlacementWithAffinityChildTargetLargerMissingChildReplicas();
        void PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTarget();
        void PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTargetAndNotColocated();
        void PlacementWithAffinityChildTargetLargerMissingParentReplica();
        void PlacementWithAffinityChildTargetLargerMissingParentAndChildReplica();
        void PlacementWithAffinityChildTargetLargerMissingChildReplicaPlacementWithMove();
        void PlacementWithAffinityParentTargetLargerDropParentReplica();
        void PlacementWithAffinityParentTargetLargerDropChildReplica();
        void PlacementWithAffinityParentTargetLargerMissingParentReplica();
        void PlacementWithAffinityParentTargetLargerMissingChildReplica();
        void PlacementWithInitialViolationsTest();
        void PlacementWithMissingNodePropertiesTest();
        void PromoteSecondaryTest();
        void PromoteSecondaryWithAffinityTest();
        void PromoteSecondaryWithAffinityTest2();
        void PromoteSecondaryWithApplicationCapacity();
        void PromoteSecondaryWithApplicationCapacityAndOutsideService();
        void PromoteSecondaryWithApplicationCapacityMultiMetrics();
        void NoServicesTest();
        void NoPartitionsTest();
        void NoReplicasTest();
        void NoMatchingReplicasTest();
        void PlacementManyServicesTest();
        void PlacementOnEveryNodeWithFaultDomain();
        void PlacementOnEveryNodeWithCapacity();
        void PlacementOnEveryNodeWithAddAndDrop();
        void PlacementOnEveryNodeNotNeededWithPausedNode();
        void ServiceOnEveryNodeReplicaDrop();
        void PlacementOnEveryNodeWithDeactivatedNodes();
        void PlacementOnEveryNodeWithDeactivatedNodes2();
        void PlacementWithRelaxConstraintsTest();
        void PlacementWithPrimaryReplicaFaultDomainConstraintsTest();
        void PlacementWithPrimaryReplicaFaultDomainConstraintsTest2();
        void PlacementWithLimitedTimeTest();
        void PlacementWithFaultDomainNonpackDistributionTest();
        void PlacementWithFaultDomainNonpackDistributionTest2();
        void PlacementWithFaultDomainViolationTest();
        void PlacementMissingReplicasWithDeactivatedNodesQuorumBasedDomainTest();
        void PlacementMissingReplicasWithEmptyDomainsQuorumBasedDomainTest();
        void PlacementMissingReplicasWithQuorumBasedFaultDomainTest();
        void PlacementUpgradeReplicasWithaultDomainViolationTest();
        void PlacementMissingReplicasWithQuorumBasedUpgradeDomainTest();
        void PlacementMissingReplicasWithQuorumBasedUpgradeAndFaultDomainTest();
        void PlacementMissingReplicasWithQuorumBasedMultiLevelFaultDomainTest();
        void PlacementMissingReplicasWithTwoQuorumBasedFaultDomainsTest();
        void PlacementUpgradeReplicasWithQuorumBasedFaultDomainTest();
        void PlacementUpgradeSingletonWithQuorumBasedFaultDomainTest();
        void PlacementUpgradeSingletonWithQuorumBasedFaultDomainWithSATest();
        void PlacementUpgradeReplicasWithQuorumBasedFaultDomainNoOptimizationTest();
        void PlacementDropExtraReplicasWithQuorumBasedFaultDomainNoTreesTest();
        void PlacementDropExtraReplicasWithQuorumBasedFaultDomainTest();
        void PlacementDropExtraReplicasOfServiceOnEveryNodeWithQuorumBasedFaultDomainTest();
        void PlacementSmallServicesWithQuorumBasedFaultDomainsTest();
        void PlacementWithAffinityViolationTest();
        void PlacementWithCapacityViolationTest();
        void PlacementWithCapacityViolationNewPartitionTest();
        void PlacementWithDirectionalAffinityAndBlockList();
        void PlacementWithExistingReplicaMoveTest();
        void PlacementWithExistingReplicaMovementWithLimitedMaxPercentageToMoveTest();
        void PlacementWithExistingReplicaMoveThrottleTestNegative();
        void PlacementWithExistingReplicaMoveThrottleTestPositive();
        void PlacementWithExistingReplicaMovePercentageThrottleTestNegative();
        void PlacementWithExistingReplicaMovePercentageThrottleTestPositive();
        void PlacementWithExistingReplicaMoveGlobalThrottleTestNegative();
        void PlacementWithExistingReplicaMoveGlobalThrottleTestPositive();
        void PlacementWithExistingReplicaMovePercentageGlobalThrottleTestNegative();
        void PlacementWithExistingReplicaMovePercentageGlobalThrottleTestPositive();
        void PlacementAndBalancingWithExistingReplicaMoveThrottleTest();
        void PlacementWithExistingReplicaMoveMultiNewReplicasTest();
        void PlacementWithExistingReplicaMoveNonSolutionTest();
        void PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationTest();
        void PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationAndNoChainViolationsTest();
        void PlacementWithNoneRoleReplicasTest();
        void PlacementWithDynamicPlacementConstraintTest1();
        void PlacementWithDynamicNodePropertyTest1();
        void PlacementWithDynamicBlockListTest1();
        void DroppingWithFaultDomainConstraint();
        void DroppingWithFaultAndUpgradeDomainConstraint();
        void DroppingWithMultipleConstraints();
        void DroppingWithMultiPartitionedAffinity();
        void DroppingWithMoveInProgressAndNodeBlocklistConstraint();
        void DroppingWithMoveInProgressAndPlacementConstraint();
        void MultipleDropsWithMoveInProgressAndPlacementConstraint();
        void MultipleDropsWithMoveInProgressAndPlacementConstraintWithDomains();
        void DroppingWithMoveInProgressAndFaultDomainAndReplicaExclusionConstraint();
        void DroppingWithMoveInProgressAndFaultAndUpgradeDomainConstraint();
        void DroppingWithMoveInProgressReplicaInParentServiceAndAffinityConstraints();
        void DroppingWithMoveInProgressReplicaInChildServiceAndAffinityConstraints();
        void DroppingWithMoveInProgressAndUpgradeAndFaultDomainAndAffinityTest();
        void DroppingWithMoveInProgressAndFaultDomainAndAffinityConstraints();
        void DropOneInstanceFromEachDomain();
        void DroppingWithFailoverUnitInUpgradeTest();
        void DroppingWithDeactivatingNodesTest();
        void PlacementWithSeparateSecondaryLoadTest1();
        void PlacementWithDefragTest();
        void PlacementWithDefragWithCapacityViolationTest();
        void NodeBufferPercentageWithPrimaryToBeSwappedTest();
        void NodeBufferPercentageWithPrimaryToBePlacedTest();
        void NodeBufferPercentageWithStandByReplicaToBePlacedTest();
        void NodeBufferPercentageWithDroppedReplicaToBePlacedTest();
        void NodeBufferPercentageWithMissingReplicaTest();
        void PlacementWithDeactivatingNodesTest();
        void PlacementStatefullVolatileTarget1WithDeactivatingNodesTest();
        void PlacementWithNodeDeactivationTest2();
        void PlacementWithNodeDeactivationTest3();
        void PlacementWithClusterUpgradeRelaxAffinity();
        void PlacementWithShouldDisappearReplicasTest();
        void PlacementWithShouldDisappearPrimaryTest();
        void PlacementWithShouldDisappearPrimaryAndSwappedOutTest();
        void PlacementWithShouldDisappearPrimaryAndSwappedOutToLowCapacityNodeTest();
        void PlacementWithShouldDisappearPrimaryAndSwappedOutButNoSecondaryTest();
        void PlacementWithToBeDroppedAndOneExtraReplicaTest();
        void PlacementWithShouldDisappearAndPrimaryToBeSwappedOutTest();
        void PlacementWithShouldDisappearAndPrimaryToBePlacedTest();
        void PlacementWithExtraReplicaTest();
        void PlacementWithPrimaryToBeSwappedOutAndOneExtraReplicaTest();
        void PlacementWithOneParititionInUpgradeAndAnotherPartitionWithTwoExtraReplicasTest();
        void PlacementWithUpgradeAndPreferLocationTest();
        void PlacementWithOneParititionInUpgradeAndAnotherToBeCreatedTest();
        void PlacementWithParititionInUpgradeAndOnePrimaryToBeSwappedOut();
        void PlacementWithUpgradePlaceReplicaBackAndFaultDomainTest();
        void PlacementWithNewReplicaToUnderloadedDomainTest();
        void PlacementWithApplicationScaleoutCountTest1();
        void PlacementWithApplicationScaleoutCountTest2();
        void PlacementWithApplicationScaleoutCountTest3();
        void PlacementWithApplicationScaleoutViolation();
        void PlacementWithWithApplicationCapacityTest1();
        void PlacementWithWithApplicationCapacityTest2();
        void PlacementWithWithApplicationCapacityTest3();
        void PlacementWithApplicationCapacityAndDisappearingReplicas();
        void PlacementWithApplicationAndClusterWideService();
        void PlacementALotOfParallelApplicationUpdatesTest();
        void PlacementWithApplicationReservationCapacityAndOutsideService();
        void PlacementWithApplicationAndOutsideServicePositiveNegative();
        void PlacementWithApplicationReservationWithAppsCreationAndDeletion();
        void PlacementWithBigLoads();
        void PlacementWithAffinityUpgrade1();
        void PlacementWithAffinityUpgrade2();
        void ApplicationUpgradeWithReservedLoadAndAllignedAffinity();
        void PlacementWithStatelessServiceAndAlignedAffinity();
        void PlacementSingletonPromoteSecondary();
        void PlacementWithDownNode();
        void PlacementWithDownNodesAndUD();
        void PlacementWithDownNodesAndFD();
        void PlacementWithUpgradeCompletedUDsInvertedSwap();
        void PlacementWithUpgradeCompletedUDsTest1Inverted();
        void PlacementWithUpgradeCompletedUDsTest1();
        void PlacementWithUpgradeCompletedUDsTest2Inverted();
        void PlacementWithUpgradeCompletedUDsTest2();
        void PlacementWithUpgradeCompletedUDsTest3Inverted();
        void PlacementWithUpgradeCompletedUDsTest3();
        void PlacementWithUpgradeCompletedUDsTest4Inverted();
        void PlacementWithUpgradeCompletedUDsTest4();
        void PlacementWithUpgradeCompletedUDsTest5();
        void PlacementWithUpgradeCompletedUDsTest6();
        void BalancingExistingReplicaDuringPlacement();
        void ImprovePlacementWithSingleReplicaMove();
        void ImprovePlacementWithMoveWithAffinity();
        void ImprovePlacementWithMoveWithScaleoutCount();
        void ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithTwoReplicas();
        void ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithOneReplica();
        void ImprovePlacementWithMoveWithSingleReplicaAndAffinity();
        void ImprovePlacementWithMoveWithSingleReplicaAndScaleoutCount();
        void ImprovePlacementWithMovePreventTransientOverCommitNoMovement();
        void ImprovePlacementWithMovePreventTransientOverCommitCreateMovement();
        void ImprovePlacementWithMoveBigTest();
        void UseHeuristicDuringPlacementIncomingLoadFallbackTest();
        void UseHeuristicDuringPlacementHalfEmptySpaceFallbackTest();
        void UseHeuristicDuringPlacementTestIncomingLoadFactor();
        void UseHeuristicDuringPlacementHalfEmptySpace();
        void UseHeuristicDuringPlacementWithBothParameters1();
        void UseHeuristicDuringPlacementWithBothParameters2();
        void PlacementWithoutHeuristicAndDefragOn();
        void PlacementWithoutHeuristictWithMixedMetrics();
        void UseHeuristicDuringPlacementWithMixedMetrics();
        void UseHeuristicDuringPlacementWithBlockListedNodes();
        void UseHeuristicDuringPlacementWithLocalDomains();
        void UseHeuristicDuringPlacementWithCheckAffinityForUpgrade();
        void PromoteAndDrop();
        void PlacementWithFaultDomainAndPlacementConstraintNodeSetTest();
        void PlacementRespectBalancingScoreTargetUnderloadedNodes();
        void PlacementRespectBalancingScoreWithBalancingPlacementPolicy();
        void PlacementRespectBalancingScoreWithPackingPlacementPolicy();
        void PlacementRespectBalancingScoreWithNoPreferencePlacementPolicy();
        void PlacementRespectBalancingScoreTargetUnderloadedNodesUnderHalfEmptySpace();
        void PlacementRespectBalancingScoreTargetUnderloadedNodesOverHalfEmptySpace();
        void PlacementRespectBalancingScoreTargetUnderloadedNodesInfiniteCapacity();
        void PrimaryReplicaMoveInUpgrade();
        void BatchPlacementTest1();
        void PlacementWithUpgradeCompletedUDsRelaxTest1();
        void PlacementWithUpgradeCompletedUDsRelaxTest2();
        void PlacementWithUpgradeCompletedUDsRelaxTest3();
        void PreferredContainerPlacementBasicTest();
        void PreferredContainerPlacementBasicTestWithoutRG();
        void PreferredContainerPlacementWithNodePropertiesBasicTest();
        void PreferredContainerPlacementWithNodeCapacityBasicTest();
        void PreferredContainerPlacementWithNodeCapacityBasicTestWithoutRG();
        void PreferredContainerPlacementNoBalancingTest();
        void PreferredContainerPlacementCCWithAffinityTest();
        void PreferredContainerPlacementBalanceOnSimilarNodesTest();
        void PlacementOnNodeWithShouldDisapperLoadTest();
        void PlacementOnNodeWithShouldDisapperLoadTestFeatureSwitchOff();
    };

    /*BOOST_AUTO_TEST_CASE(NodeBufferPercentageWithPrimaryToBePlacedTest2)
    {
            NodeBufferPercentageWithPrimaryToBePlacedTest(false);
    }*/

    void Cases::PlacementBasicTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementBasicTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"I/1"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService"), 0, CreateReplicas(L"N/1"), 1)); // when there is no primary but with down secondaries

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary *", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"1 add secondary *", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add instance *", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"3 add * *", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"4 add primary *", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"4 add secondary *", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"5 add primary *", value))) << fatal;
    }

    void Cases::PromoteAndSwapbackPlacementConstraint()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PromoteAndSwapbackPlacementConstraint");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> nodeProp1;
        nodeProp1[L"Color"] = L"Blue";
        std::map<std::wstring, std::wstring> nodeProp2;
        nodeProp2[L"Color"] = L"Red";
        std::map<std::wstring, std::wstring> nodeProp3;
        nodeProp3[L"Color"] = L"Red";
        plb.UpdateNode(CreateNodeDescription(0, L"", L"", std::move(nodeProp1)));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"", std::move(nodeProp2)));
        plb.UpdateNode(CreateNodeDescription(2, L"", L"", std::move(nodeProp3)));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::set<NodeId> blockList;
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::move(blockList)));
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService1", L"TestType", true, L"Color == Blue"));
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService2", L"TestType", true, L"Color == Red"));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0/I, S/1"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1/J"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1, S/0/J"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1/I, S/0"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1/I, S/2"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1, S/2/J"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(5 == actionList.size()) << fatal;
        //will get in violation
        expect(0 == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 void movement on 1", value))) << fatal;
        //already is in violation but if we swap primary will be fine so we should allow it
        expect(1 == CountIf(actionList, ActionMatch(L"2 swap primary 1<=>0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 swap primary 1<=>0", value))) << fatal;
        //these are fine
        expect(1 == CountIf(actionList, ActionMatch(L"4 swap primary 1<=>2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"5 swap primary 1<=>2", value))) << fatal;
    }

    void Cases::PlacementPreferredPrimary()
    {
        Trace.WriteInfo("PLBPlacementTestSource", " PlacementPreferredPrimary ");

        //this test checks whether we are considering proper loads during upgrade
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/30"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/30"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/30/5")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/25/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0/I,S/1"), 0, upgradingFlag_));
        fm_->Clear();
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"* swap primary 0<=>1", value))) << fatal;

        fm_->Clear();
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"S/0/L,P/1"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinPlacementInterval);
        actionList = GetActionListString(fm_->MoveActions);
        //the primary on node 1 should report load of 30 and secondary on node 0 load of 5 so we can only place on node 0
        expect(1 == CountIf(actionList, ActionMatch(L"1 add primary 0", value))) << fatal;
    }

    void Cases::PlacementWithLBDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithLBDomainTest");
        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 50);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 16; i++)
        {
            std::map<std::wstring, unsigned int> capacityRatios;
            capacityRatios.insert(std::make_pair(ServiceMetric::PrimaryCountName, i == 0 ? 5 : 1));
            capacityRatios.insert(std::make_pair(ServiceMetric::ReplicaCountName, 1));
            plb.UpdateNode(NodeDescription(CreateNodeInstance(i, 0), true, Reliability::NodeDeactivationIntent::Enum::None, Reliability::NodeDeactivationStatus::Enum::None,
                std::map<std::wstring, std::wstring>(), NodeDescription::DomainId(), std::wstring(), std::move(capacityRatios), std::map<std::wstring, unsigned int>()));
        }

        std::set<NodeId> blockList;
        for (int i = 4; i < 16; i++)
        {
            blockList.insert(CreateNodeId(i));
        }
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::move(blockList)));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        for (int i = 0; i < 8; i++)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        }

        /* Perfect balanced result is like
        0: P0 P1 S0 S1 S2 S3
        1: P2 P3 S0 S1 S2 S3
        2: P4 P5 S4 S5 S6 S7
        3: P6 P7 S4 S5 S6 S7
        */

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(24u == actionList.size()) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"* add primary 0", value))) << fatal;
        expect(4 == CountIf(actionList, ActionMatch(L"* add secondary 0", value))) << fatal;
    }

    void Cases::PlacementWithFailoverUnitVersionChange()
    {
        Trace.WriteInfo("PLBBalancingTestSource", "PlacementWithFailoverUnitVersionChange");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Necessary in order for InterruptSearcherThread to run
        PLBConfigScopeChange(IsTestMode, bool, true);

        // Make sure that this code path is disabled
        PLBConfigScopeChange(InterruptBalancingForAllFailoverUnitUpdates, bool, false);

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));

        plb.InterruptSearcherRunThread = Common::Timer::Create(TimerTagDefault, [&](Common::TimerSPtr const&) mutable
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 1, CreateReplicas(L""), 1));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 1, CreateReplicas(L""), 1));
            plb.ProcessPendingUpdatesPeriodicTask();
            plb.InterruptSearcherRunFinished = true;
        }, true);

        plb.InterruptSearcherRunFinished = false;

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"0 add instance *", value))) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"1 add instance *", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add instance *", value))) << fatal;
    }

    void Cases::PlacementBalancedTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementBalancedTest");
        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 60);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        for (int i = 0; i < 60; i ++)
        {
            if (i < 30)
            {
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
            }
            else if (i < 45)
            {
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 1));
            }
            else
            {
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1"), 1));
            }
        }

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(60u == actionList.size()) << fatal;
        expect(5 == CountIf(actionList, ActionMatch(L"* add primary 0", value))) << fatal;
        expect(5 == CountIf(actionList, ActionMatch(L"* add primary 1", value))) << fatal;
        expect(20 == CountIf(actionList, ActionMatch(L"* add primary 2", value))) << fatal;
        expect(10 == CountIf(actionList, ActionMatch(L"* add secondary 0", value))) << fatal;
        expect(10 == CountIf(actionList, ActionMatch(L"* add secondary 1", value))) << fatal;
        expect(10 == CountIf(actionList, ActionMatch(L"* add secondary 2", value))) << fatal;
    }

    void Cases::PlacementAffinityNoParentPartition()
    {
        std::wstring testName = L"PlacementAffinityNoParentPartition";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(PlaceChildWithoutParent, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"", false));

        std::wstring testType = wformatString("{0}_Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        auto now = Stopwatch::Now();

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", testType, std::wstring(L""), true, CreateMetrics(L"")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", testType, true, L"TestService1", CreateMetrics(L"")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/2"), 0));

        fm_->RefreshPLB(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        //we cannot place the child yet, we are checking that everything works fine when the parent replicas is on a down node
        //as then we do not create the partition entry
        expect(0u == actionList.size()) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");

        fm_->Clear();
        fm_->RefreshPLB(now += PLBConfig::GetConfig().MinPlacementInterval);
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 1, CreateReplicas(L"D/0,D/1"), 0));
        actionList = GetActionListString(fm_->MoveActions);
        //we cannot place the child yet, we are checking that everything works fine when the parent replicas are dropped
        //as then we do not create the partition entry
        expect(0u == actionList.size()) << fatal;

        fm_->Clear();
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 2, CreateReplicas(L"P/0,S/1"), 0));
        fm_->RefreshPLB(now += PLBConfig::GetConfig().MinPlacementInterval);
        actionList = GetActionListString(fm_->MoveActions);
        //now we place the child
        expect(2u == actionList.size()) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"0 add * 0|1", value))) << fatal;
    }

    void Cases::PlacementFaultDomainDeactivationCompleteNodes()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementFaultDomainDeactivatedNodes");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(0, L"dc0/rack0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(1, L"dc0/rack1", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(2, L"dc1/rack0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(3, L"dc1/rack1", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(4, L"dc2/rack0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(5, L"dc2/rack1", L""));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/2"), 0));

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(4, L"dc2/rack0", L"",
            Reliability::NodeDeactivationIntent::Enum::Restart, Reliability::NodeDeactivationStatus::Enum::DeactivationComplete));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(5, L"dc2/rack1", L"",
            Reliability::NodeDeactivationIntent::Enum::Restart, Reliability::NodeDeactivationStatus::Enum::DeactivationComplete));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/2"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 1|3", value))) << fatal;
    }

    void Cases::PlacementFaultDomainSafetyCheckCompleteNodes()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementFaultDomainSafetyCheckCompleteNodes");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(0, L"dc0/rack0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(1, L"dc0/rack1", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(2, L"dc1/rack0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(3, L"dc1/rack1", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(4, L"dc2/rack0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(5, L"dc2/rack1", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(6, L"dc3/rack0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(7, L"dc3/rack1", L""));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));


        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(4, L"dc2/rack0", L"",
            Reliability::NodeDeactivationIntent::Enum::Restart, Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckComplete));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(5, L"dc2/rack1", L"",
            Reliability::NodeDeactivationIntent::Enum::Restart, Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckComplete));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 1, CreateReplicas(L"P/0,S/2,S/4,S/7"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 6", value))) << fatal;
    }

    void Cases::PlacementFaultDomainDeactivatedNodesBlockList()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementFaultDomainDeactivatedNodesBlockList");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(0, L"dc0/rack0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(1, L"dc0/rack1", L""));
        int nodeId = 2;

        for (int status = Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckInProgress;
            status <= Reliability::NodeDeactivationStatus::Enum::None;
            status++)
        {
            for (int intent = Reliability::NodeDeactivationIntent::Enum::None;
                intent <= Reliability::NodeDeactivationIntent::Enum::RemoveNode;
                intent++)
            {
                plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                    nodeId, wformatString("dc{0}/rack0", nodeId), L"",
                    static_cast<Reliability::NodeDeactivationIntent::Enum>(intent),
                    static_cast<Reliability::NodeDeactivationStatus::Enum>(status)));
                ++nodeId;
            }
        }

        //we should not remove these again from FD/UD tree
        std::set<NodeId> blockList;
        for (int i = 2; i < nodeId; ++i)
        {
            blockList.insert(CreateNodeId(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::move(blockList)));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 1, CreateReplicas(L"P/0"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithStandbyTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithStandbyTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        for (int i = 0; i < 10; i++)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService"), 0, CreateReplicas(L"SB/3, SB/7"), 1));
        }

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(10u == actionList.size()) << fatal;
        expect(5u == CountIf(actionList, ActionMatch(L"* add primary 3", value))) << fatal;
        expect(5u == CountIf(actionList, ActionMatch(L"* add primary 7", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeTest1()
    {
        // Scenario for flag SwapPrimary, only certain nodes are valid for swap
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest1");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/20"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"MyMetric/20"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(5, L"MyMetric/2"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"MyMetric/1.0/11/9")));

        // I is the flag used by FM to mark isSwapPrimary
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0/I, S/1, S/2, S/3, S/4"), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // only secondary on node 4 has the capacity
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>4", value))) << fatal;

    }

    void Cases::PlacementWithServiceUpdate()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithServiceUpdate");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/20"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/50")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(0u == actionList.size()) << fatal;

        // Update service
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"MyMetric/1.0/10/10")));

        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinPlacementInterval);

        actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithUpgradeTest2()
    {
        // Scenario for flag IsPrimaryToBePlaced
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest2");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"MyMetric/200"));

        // Node5 has insufficient capacity for any replica
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(5, L"MyMetric/5"));
        // Node5 has insufficient capacity for any primary
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(6, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(7, L"MyMetric/200"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"MyMetric/1.0/11/9")));

        // I is the flag used by FM to mark isSwapPrimary
        // J is the flag used by FM to mark is primary ToBePlaced or moved
        // K is the flag used by FM to mark is secondary to be placed
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"D/0/J, P/1, S/2, S/3, S/4"), 1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1, SB/2/K, S/3, S/4"), 1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1, S/2, S/3, D/4/K"), 1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1, S/2, SB/3/J, S/4"), 1, upgradingFlag_));

        // Primary can only be swapped with 1 due to capacity on 6 and 7
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0/I, S/6, S/7"), 0, upgradingFlag_));
        // Primary CAN'T be placed on node5 because it does not have the capacity although the flag is set
        // A VOID movement should be generated to clear the FM flag
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(5), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1, S/2, S/4, D/5/J"), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Node 0 is the preferred primary location
        expect(1u == CountIf(actionList, ActionMatch(L"0 add primary 0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary 2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add secondary 4", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 add primary 3", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"4 swap primary 0<=>7", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"5 void movement on *", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeTest3()
    {
        // Scenario for flag IsPrimaryToBePlaced
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest3");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"MyMetric/200"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"MyMetric/1.0/1/1")));

        // I is the flag used by FM to mark isSwapPrimary
        // J is the flag used by FM to mark is primary ToBePlaced or moved
        // K is the flag used by FM to mark is secondary to be placed
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0/I, S/1, S/2"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1|2", value))) << fatal;

        fm_->Clear();

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 1, CreateReplicas(L"S/0/J, P/1, S/2"), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);

        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 1<=>0", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeTest4()
    {
        // Scenario for flag IsPrimaryToBePlaced
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest4");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/200"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"MyMetric/1.0/1/1")));

        // I is the flag used by FM to mark isSwapPrimary
        // J is the flag used by FM to mark is primary ToBePlaced or moved
        // K is the flag used by FM to mark is secondary to be placed
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0/I"), 2, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(2u == CountIf(actionList, ActionMatch(L"0 add secondary *", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeTest5()
    {
        // Scenario for flag IsPrimaryToBePlaced
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest5: SwappedIn with primary already swapped back");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        // J: primary is already on target, ignore
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0/J, S/1, S/2"), 0, upgradingFlag_));

        // K: replicaDiff is 0, return void movement for replica on node 1
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, S/1/K, S/2"), 0, upgradingFlag_));

        // J: secondary on target, replicaDiff is 0, promote secondary on target
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, S/1/J, S/2"), 0, upgradingFlag_));

        // J: secondary on target, replicaDiff is 1, promote secondary on target and add secondary on the new node
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, S/1/J, S/2"), 1, upgradingFlag_));

        // J: secondary on target, but no primary. ReplicaDiff is 0, ignore
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1/J, S/2"), 0, upgradingFlag_));

        // K: replicaDiff is 1, return void movement for replica on node 1 and add new replica to the node 3
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(5), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, S/1/K, S/2"), 1, upgradingFlag_));

        // K: replicaDiff is 2, return void movement for replica on node 1 and add new replica only at node 3 - there is not enough space
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(6), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, S/1/K, S/2"), 2, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(7u == actionList.size()) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"2 swap primary 0<=>1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 add secondary 3", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 swap primary 0<=>1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"5 void movement on 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"5 add secondary 3", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"6 void movement on 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"6 add secondary 3", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeWithPreferredLocationConstraintTest()
    {
        PLBConfigScopeChange(RelaxConstraintForPlacement, bool, false);

        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeWithPreferredLocationConstraintTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        // K: replicaDiff is 1, promote stand by replica to secondary
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, SB/1/K, S/2"), 1, upgradingFlag_));

        // K: replicaDiff is 1, promote down replica to secondary
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, D/1/K, S/2"), 1, upgradingFlag_));

        // K: replicaDiff is 2, promote stand by replica to secondary only as
        // that replica will be added according to preferred location constraint,
        // other replica cannot be added according to that constraint
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, SB/1/K, S/2"), 2, upgradingFlag_));

        // K: replicaDiff is 2, promote down replica to secondary only as
        // that replica will be added according to preferred location constraint,
        // other replica cannot be added according to that constraint
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0, D/1/K, S/2"), 2, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(4u == actionList.size()) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 add secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeAndPrimaryToBeSwappedOutAndMissingReplicasTest()
    {
        PLBConfigScopeChange(RelaxConstraintForPlacement, bool, false);

        std::wstring testName = L"PlacementWithUpgradeAndPrimaryToBeSwappedOutAndMissingReplicasTest";
        // flag I with replicaDiff, do AddPrimary instead of MovePrimary
        Trace.WriteInfo("PLBPlacementTestSource", "{0}: I with AddPrimary", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/10"));

        std::wstring testType = wformatString("{0}_Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}_Service", testName);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"MyMetric/1.0/20/20")));

        // I is the flag used by FM to mark isSwapPrimary
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0/I, SB/1"), 2, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L"P/2/I, SB/3"), 2, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 3", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeAndStandByReplicasTest()
    {
        std::wstring testName = L"PlacementWithUpgradeAndStandByReplicasTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PlacementWithUpgradeAndStandByReplicasHelper(testName, plb);
    }

    void Cases::PlacementWithUpgradeAndStandByReplicasWithNoTransientOvercommitTest()
    {
        std::wstring testName = L"PlacementWithUpgradeAndStandByReplicasWithNoTransientOvercommitTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(PreventTransientOvercommit, bool, true);

        PlacementWithUpgradeAndStandByReplicasHelper(testName, plb);
    }

    void Cases::PlacementWithUpgradeTest7()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest7: don't promote secondary in the same UD");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"fd0/r0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd0/r1", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd0/r2", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd1/r0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd1/r1", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd2/r0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(6, L"fd2/r1", L"ud1"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestServicePlacementWithUpgradeTest7", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestServicePlacementWithUpgradeTest7"), 0, CreateReplicas(L"P/0/I, S/1, S/2, S/3, S/4, S/5"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestServicePlacementWithUpgradeTest7"), 0, CreateReplicas(L"P/0/I, S/1, S/2, S/3, S/4, S/5, S/6"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(0 == CountIf(actionList, ActionMatch(L"1 swap primary *", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 swap primary 0<=>6", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeTest8()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest8: SB and J for the same location");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));


        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0/I, SB/1/J"), 1));
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 1", value))) << fatal;

        fm_->Clear();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 1, CreateReplicas(L"P/0/I, S/1/J"), 0));
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"1 swap primary 0<=>1", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeTest9()
    {
        // Scenario for flag IsPrimaryToBePlaced
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest3");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/20"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/30"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/40"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeStateless"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestServiceStatelessPlacementWithUpgradeTest9", L"TestTypeStateless", false, CreateMetrics(L"MyMetric/1.0/10/10")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestServicePlacementWithUpgradeTest9", L"TestType", true, CreateMetrics(L"MyMetric/1.0/19/9")));

        // Initial loads: 38/40, 18/20, 18/30, 18/40
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestServicePlacementWithUpgradeTest9"), 0, CreateReplicas(L"P/0/I, S/1, S/2, S/3"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestServicePlacementWithUpgradeTest9"), 0, CreateReplicas(L"P/0/I, S/1, S/2, S/3"), 0, upgradingFlag_));

        // partition 2 can only be placed on node 2 and 3, the loads would be: 38/40, 18/20, 28/30, 28/40
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestServiceStatelessPlacementWithUpgradeTest9"), 0, CreateReplicas(L""), 2));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Based on the loads, only swap to node 3 is possible, but swap should be generated anyway
        expect(2u == CountIf(actionList, ActionMatch(L"* swap primary 0<=>*", value))) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"* void movement on *", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeTest10()
    {
        // Scenario for flag I and all available nodes are deactivated
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest10");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/10"));

        plb.UpdateNode(NodeDescription(
            CreateNodeInstance(1, 0),
            true,
            Reliability::NodeDeactivationIntent::Enum::Restart,
            Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"MyMetric/10")));

        plb.UpdateNode(NodeDescription(
            CreateNodeInstance(2, 0),
            true,
            Reliability::NodeDeactivationIntent::Enum::Restart,
            Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"MyMetric/10")));

        plb.UpdateNode(NodeDescription(
            CreateNodeInstance(3, 0),
            true,
            Reliability::NodeDeactivationIntent::Enum::Restart,
            Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"MyMetric/10")));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"PlacementWithUpgradeTest10_Service0", L"TestType", true, CreateMetrics(L"MyMetric/1.0/1/1")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"PlacementWithUpgradeTest10_Service0"), 0, CreateReplicas(L"P/0/I, S/1, S/2"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // there should be no action since the nodes are deactivated for Restart intention
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithUpgradeWithDeactivatingNodesTest()
    {
        PLBConfigScopeChange(RelaxConstraintForPlacement, bool, false);

        std::wstring testName = L"PlacementWithUpgradeWithDeactivatingNodesTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Currently we have:
        // Reliability::NodeDeactivationIntent::Enum::{None, Pause, Restart, RemoveData, RemoveNode}
        // Reliability::NodeDeactivationStatus::Enum::{
        //  DeactivationSafetyCheckInProgress, DeactivationSafetyCheckComplete, DeactivationComplete, ActivationInProgress, None}
        int nodeId = 0;
        for (int status = Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckInProgress;
            status <= Reliability::NodeDeactivationStatus::Enum::None;
            status++)
        {
            for (int intent = Reliability::NodeDeactivationIntent::Enum::None;
                intent <= Reliability::NodeDeactivationIntent::Enum::RemoveNode;
                intent++)
            {
                plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                    nodeId++, L"", L"",
                    static_cast<Reliability::NodeDeactivationIntent::Enum>(intent),
                    static_cast<Reliability::NodeDeactivationStatus::Enum>(status)));
            }
        }
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));

        // Partitions with primary that should be swapped out to deactivated node
        for (int i = 0; i < nodeId; i++)
        {
            if (i == 20) { continue; }
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(wformatString(L"P/20/I,S/{0}", i)), 0, upgradingFlag_));
        }

        index = 30;
        // Partitions with primary that should be swapped back to deactivated node
        for (int i = 0; i < nodeId; i++)
        {
            if (i == 20) { continue; }
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(wformatString(L"P/20,S/{0}/J", i)), 0, upgradingFlag_));
        }

        index = 60;
        // Partitions with primary that should be swapped back to deactivated node with standBy replica
        for (int i = 0; i < nodeId; i++)
        {
            if (i == 20) { continue; }
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(wformatString(L"P/20,SB/{0}/K", i)), 1, upgradingFlag_));
        }

        index = 100;
        // Partitions with primary that should be swapped out from deactivated node
        for (int i = 0; i < nodeId; i++)
        {
            if (i == 20) { continue; }
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(wformatString(L"P/{0}/I,S/20", i)), 0, upgradingFlag_));
        }

        index = 130;
        // Partitions with primary that should be swapped back from deactivated node
        for (int i = 0; i < nodeId; i++)
        {
            if (i == 20) { continue; }
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(wformatString(L"P/{0},S/20/J", i)), 0, upgradingFlag_));
        }

        index = 160;
        // Partitions with primary that should be swapped back from deactivated node to the node with standBy replica
        for (int i = 0; i < nodeId; i++)
        {
            if (i == 20) { continue; }
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(wformatString(L"P/{0},SB/20/K", i)), 1, upgradingFlag_));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // Nodes:
        // NodeId  Replicas                                                 Swap/Place        DeactIntent DeactivationStatus
        // 0       S00      S30/J  SB60/K  P100/I    P130       P160        Allow (N/A)       None        DeactivationSafetyCheckInProgress
        // 1       S01      S31/J  SB61/K  P101/I    P131       P161        Allow             Pause       DeactivationSafetyCheckInProgress
        // 2       S02      S32/J  SB62/K  P102/I    P132       P162        Allow             Restart     DeactivationSafetyCheckInProgress
        // 3       S03      S33/J  SB63/K  P103/I    P133       P163        Don't Allow       RemoveData  DeactivationSafetyCheckInProgress
        // 4       S04      S34/J  SB64/K  P104/I    P134       P164        Don't Allow       RemoveNode  DeactivationSafetyCheckInProgress
        // 5       S05      S35/J  SB65/K  P105/I    P135       P165        Allow (N/A)       None        DeactivationSafetyCheckComplete
        // 6       S06      S36/J  SB66/K  P106/I    P136       P166        Don't Allow       Pause       DeactivationSafetyCheckComplete
        // 7       S07      S37/J  SB67/K  P107/I    P137       P167        Don't Allow       Restart     DeactivationSafetyCheckComplete
        // 8       S08      S38/J  SB68/K  P108/I    P138       P168        Don�t Allow       RemoveData  DeactivationSafetyCheckComplete
        // 9       S09      S39/J  SB69/K  P109/I    P139       P169        Don�t Allow       RemoveNode  DeactivationSafetyCheckComplete
        // 10      S10      S40/J  SB70/K  P110/I    P140       P170        Allow (N/A)       None        DeactivationComplete
        // 11      S11      S41/J  SB71/K  P111/I    P141       P171        Don't Allow       Pause       DeactivationComplete
        // 12      S12      S42/J  SB72/K  P112/I    P142       P172        Don't Allow       Restart     DeactivationComplete
        // 13      S13      S43/J  SB73/K  P113/I    P143       P173        Don't Allow       RemoveData  DeactivationComplete
        // 14      S14      S44/J  SB74/K  P114/I    P144       P174        Don't Allow       RemoveNode  DeactivationComplete
        // 15      S15      S45/J  SB75/K  P115/I    P145       P175        Allow             None        ActivationInProgress
        // 16      S16      S46/J  SB76/K  P116/I    P146       P176        Don't Allow (N/A) Pause       ActivationInProgress
        // 17      S17      S47/J  SB77/K  P117/I    P147       P177        Don't Allow (N/A) Restart     ActivationInProgress
        // 18      S18      S48/J  SB78/K  P118/I    P148       P178        Don't Allow (N/A) RemoveData  ActivationInProgress
        // 19      S19      S49/J  SB79/K  P119/I    P149       P179        Don't Allow (N/A) RemoveNode  ActivationInProgress
        // 20      P0-P23/I P30-53 P60-83  S100-S123 S130-153/J SB160-183/K Allow             None        None
        // 21      S20      S50/J  SB80/K  P120/I    P150       P180        Don't Allow (N/A) Pause       None
        // 22      S21      S51/J  SB81/K  P121/I    P151       P181        Don't Allow (N/A) Restart     None
        // 23      S22      S52/J  SB82/K  P122/I    P152       P182        Don't Allow (N/A) RemoveData  None
        // 24      S23      S53/J  SB83/K  P123/I    P153       P183        Don't Allow (N/A) RemoveNode  None
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(124u == actionList.size()) << fatal;

        // only normal nodes (4 from the test) are allowed as target nodes for primary replica swap out.
        // all nodes (24 from the test) are allowed as target nodes for primary replica swap back - TODO bug 6133979.
        // only normal, SCIP/Pause and SCIP/Restart deactivated nodes are allowed for secondary replica placement during upgrade.
        expect(4 == CountIf(actionList, ActionMatch(L"0|5|10|15 swap primary 20<=>0|5|10|15", value))) << fatal;
        expect(4 + 24 == CountIf(actionList, ActionMatch(L"* swap primary 20<=>*", value))) << fatal;
        expect(6 == CountIf(actionList, ActionMatch(L"60|61|62|65|70|75 add secondary 0|1|2|5|10|15", value))) << fatal;
        expect(18 == CountIf(actionList, ActionMatch(
            L"63|64|66|67|68|69|71|72|73|74|76|77|78|79|80|81|82|83 void movement on 3|4|6|7|8|9|11|12|13|14|16|17|18|19|21|22|23|24", value))) << fatal;

        // primary replica swap out to normal node is allowed from any deactivated node
        // primary replica swap back to normal node is allowed from any deactivated node
        // secondary replica placement to normal node is allowed wherever primary replica is
        expect(48 == CountIf(actionList, ActionMatch(L"* swap primary *<=>20", value))) << fatal;
        expect(24 == CountIf(actionList, ActionMatch(L"* add secondary 20", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeWithDeactivatingNodesAndWithSt1Test()
    {
        // stateful target = 1
        std::wstring testName = L"PlacementWithUpgradeWithDeactivatingNodesAndWithSt1Test";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        FailoverConfigScopeChange(IsSingletonReplicaMoveAllowedDuringUpgradeEntry, bool, true);

        int nodeId = 0;

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
            nodeId++, L"", L"",
            Reliability::NodeDeactivationIntent::None,
            Reliability::NodeDeactivationStatus::None));

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
            nodeId++, L"", L"",
            Reliability::NodeDeactivationIntent::Restart,
            Reliability::NodeDeactivationStatus::DeactivationComplete));

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
            nodeId++, L"", L"",
            Reliability::NodeDeactivationIntent::None,
            Reliability::NodeDeactivationStatus::None));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring volatileServiceName = wformatString("{0}{1}", testName, index++);
        std::wstring persistedServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(volatileServiceName, testType, true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 1, false));
        plb.UpdateService(CreateServiceDescription(persistedServiceName, testType, true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 1, true));

        index = 0;
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileServiceName), 0, CreateReplicas(L"P/0/DLI,S/1/B"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileServiceName), 0, CreateReplicas(L"P/0/DLI,S/1"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileServiceName), 0, CreateReplicas(L"P/0,S/1/B"), -1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileServiceName), 0, CreateReplicas(L"P/0,S/1"), -1, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileServiceName), 0, CreateReplicas(L"P/0/DLI,S/2/B"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileServiceName), 0, CreateReplicas(L"P/0/DLI,S/2"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedServiceName), 0, CreateReplicas(L"P/0/DLI,S/1/B"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedServiceName), 0, CreateReplicas(L"P/0/DLI,S/1"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedServiceName), 0, CreateReplicas(L"P/0,S/1/B"), -1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedServiceName), 0, CreateReplicas(L"P/0,S/1"), -1, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedServiceName), 0, CreateReplicas(L"P/0/DLI,S/2/B"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedServiceName), 0, CreateReplicas(L"P/0/DLI,S/2"), 0, upgradingFlag_));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(10u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 void movement on 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 void movement on 0", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"2 drop secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 drop secondary 1", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"5 promote secondary 2", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"6 void movement on 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"7 void movement on 0", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"8 drop secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"9 drop secondary 1", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"11 promote secondary 2", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test1()
    {
        // stateful target = 1
        // parent in upgrade, child not in upgrade, child replacement replicas should be also removed
        std::wstring testName = L"PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test1";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        FailoverConfigScopeChange(IsSingletonReplicaMoveAllowedDuringUpgradeEntry, bool, true);

        std::wstring volatileParentService;
        std::wstring volatileChildService;
        std::wstring persistedParentService;
        std::wstring persistedChildService;
        PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Helper(
            testName, plb, volatileParentService, volatileChildService, persistedParentService, persistedChildService);

        int index = 0;
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileParentService), 0, CreateReplicas(L"P/0/DLI,S/1/B"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileChildService), 0, CreateReplicas(L"P/0/DLI,S/1/B"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedParentService), 0, CreateReplicas(L"P/0/DLI,S/1/B"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedChildService), 0, CreateReplicas(L"P/0/DLI,S/1/B"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 void movement on 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 void movement on 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 void movement on 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 void movement on 0", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test2()
    {
        // stateful target = 1
        // parent in upgrade, child not in upgrade, child replacement replicas should be also removed
        std::wstring testName = L"PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test2";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        FailoverConfigScopeChange(IsSingletonReplicaMoveAllowedDuringUpgradeEntry, bool, true);

        std::wstring volatileParentService;
        std::wstring volatileChildService;
        std::wstring persistedParentService;
        std::wstring persistedChildService;
        PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Helper(
            testName, plb, volatileParentService, volatileChildService, persistedParentService, persistedChildService);

        int index = 0;
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileParentService), 0, CreateReplicas(L"P/0/DLI,S/1"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileChildService), 0, CreateReplicas(L"P/0/DLI,S/1"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedParentService), 0, CreateReplicas(L"P/0/DLI,S/1"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedChildService), 0, CreateReplicas(L"P/0/DLI,S/1"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 void movement on 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 void movement on 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 void movement on 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 void movement on 0", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test3()
    {
        // stateful target = 1
        // parent in upgrade, child not in upgrade, child replacement replicas should be also removed
        std::wstring testName = L"PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test3";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::wstring volatileParentService;
        std::wstring volatileChildService;
        std::wstring persistedParentService;
        std::wstring persistedChildService;
        PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Helper(
            testName, plb, volatileParentService, volatileChildService, persistedParentService, persistedChildService);

        int index = 0;
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileParentService), 0, CreateReplicas(L"P/0/DLI,S/2/B"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileChildService), 0, CreateReplicas(L"P/0/DLI,S/2/B"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedParentService), 0, CreateReplicas(L"P/0/DLI,S/2/B"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedChildService), 0, CreateReplicas(L"P/0/DLI,S/2/B"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test4()
    {
        // stateful target = 1
        // parent in upgrade, child not in upgrade, child replacement replicas should be also removed
        std::wstring testName = L"PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test4";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::wstring volatileParentService;
        std::wstring volatileChildService;
        std::wstring persistedParentService;
        std::wstring persistedChildService;
        PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Helper(
            testName, plb, volatileParentService, volatileChildService, persistedParentService, persistedChildService);

        int index = 0;
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileParentService), 0, CreateReplicas(L"P/0/DLI,S/2"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileChildService), 0, CreateReplicas(L"P/0/DLI,S/2"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedParentService), 0, CreateReplicas(L"P/0/DLI,S/2"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedChildService), 0, CreateReplicas(L"P/0/DLI,S/2"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 promote secondary 2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 promote secondary 2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 promote secondary 2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 promote secondary 2", value))) << fatal;
    }

    void Cases::PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test1()
    {
        // stateful target = 1
        // parent in upgrade, child not in upgrade, child replacement replicas should be also removed
        std::wstring testName = L"PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test1";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::wstring volatileParentService;
        std::wstring volatileChildService;
        std::wstring persistedParentService;
        std::wstring persistedChildService;
        PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Helper(
            testName, plb, volatileParentService, volatileChildService, persistedParentService, persistedChildService);

        int index = 0;
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileParentService), 0, CreateReplicas(L"P/0,S/1/B"), -1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileChildService), 0, CreateReplicas(L"P/0,S/1/B"), -1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedParentService), 0, CreateReplicas(L"P/0,S/1/B"), -1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedChildService), 0, CreateReplicas(L"P/0,S/1/B"), -1));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 drop secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 drop secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test2()
    {
        // stateful target = 1
        // parent in upgrade, child not in upgrade, child replacement replicas should be also removed
        std::wstring testName = L"PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test2";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::wstring volatileParentService;
        std::wstring volatileChildService;
        std::wstring persistedParentService;
        std::wstring persistedChildService;
        PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Helper(
            testName, plb, volatileParentService, volatileChildService, persistedParentService, persistedChildService);

        int index = 0;
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileParentService), 0, CreateReplicas(L"P/0,S/1"), -1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(volatileChildService), 0, CreateReplicas(L"P/0,S/1"), -1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedParentService), 0, CreateReplicas(L"P/0,S/1"), -1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(persistedChildService), 0, CreateReplicas(L"P/0,S/1"), -1));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop secondary 1", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"2 drop secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 drop secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeTest11()
    {
        // Scenario for flag I and all available nodes are deactivated
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeTest11");

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // J is the flag used by FM to mark PrimaryUpgradeLocation
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"S/1"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"S/2/B/J"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        //should be no movements in response to inbuild replica with J flag...
        expect(0u == actionList.size()) << fatal;
        //VERIFY_ARE_EQUAL(1u, CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value)));
    }

    void Cases::PlacementAddPrimaryToNodeWithStandByTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementAddPrimaryToNodeWithStandByTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/80/80")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/80/80")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"SB/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        // Verify that primary replica of second service is NOT created
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementAddSecondaryToNodeWithStandByTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementAddSecondaryToNodeWithStandByTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/80/80")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/80/80")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"SB/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        // Verify that secondary replica of second service is NOT created
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementAddSecondaryBySelectingStandByTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementAddSecondaryBySelectingStandByTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/85"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"PlacementAddSecondaryBySelectingStandByTestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/90/80")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementAddSecondaryBySelectingStandByTestService1"), 0, CreateReplicas(L"SB/1"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementAddSecondaryBySelectingStandByTestService1"), 0, CreateReplicas(L"SB/2"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 1", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"1 add primary *", value))) << fatal;

    }

    void Cases::PlacementWithoutDefaultLoadTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithoutDefaultLoadTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", false, CreateMetrics(L"MyMetric/1.0/0/0")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", false, CreateMetrics(L"MyMetric/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"I/0, I/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"I/0, I/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"I/0, I/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"MyMetric", 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", L"MyMetric", 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService1", L"MyMetric", 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(3u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"* add instance 2", value))) << fatal;
    }

    void Cases::PlacementWithDefaultLoadTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithDefaultLoadTest");
        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(std::wstring(L"MyMetric"), 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);
        PLBConfigScopeChange(UseSeparateSecondaryLoad, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", false, CreateMetrics(L"MyMetric/0.0/0/0")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", false, CreateMetrics(L"MyMetric/0.0/1/1")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"I/0, I/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"I/0, I/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"I/0, I/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"MyMetric", 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", L"MyMetric", 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService1", L"MyMetric", 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(3u == actionList.size()) << fatal;
        expect(3 == CountIf(actionList, ActionMatch(L"* add instance 2", value))) << fatal;
    }

    void Cases::PlacementWithServiceOnEveryNodeDefaultLoadConfig()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithServiceOnEveryNodeDefaultLoadConfig");
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, false);

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"CPU/25"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"CPU/25"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false, CreateMetrics(L"CPU/1.0/15/15"), FABRIC_MOVE_COST_LOW, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), -1));
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(2 == CountIf(actionList, ActionMatch(L"0 add instance 0|1", value))) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 1, CreateReplicas(L"I/0, I/1"), -1));
        plb.ProcessPendingUpdatesPeriodicTask();

        std::map<NodeId, unsigned int> newLoads;
        newLoads.insert(std::make_pair(CreateNodeId(0), 25));
        newLoads.insert(std::make_pair(CreateNodeId(1), 20));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"CPU", 0, newLoads, false));

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"CPU/15"));
        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->Clear();
        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinPlacementInterval);
        VerifyPLBAction(plb, L"NewReplicaPlacement");
        actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        PLBConfigScopeChange(UseDefaultLoadForServiceOnEveryNode, bool, true);
        fm_->Clear();
        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinPlacementInterval + PLBConfig::GetConfig().MinPlacementInterval);
        VerifyPLBAction(plb, L"NewReplicaPlacement");
        actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"0 add instance 2", value))) << fatal;
    }

    void Cases::PlacementFaultDomainWithDeactivation()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementFaultDomainWithDeactivation");
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);
        int index = 0;
        plb.UpdateNode(CreateNodeDescription(index++, L"dc0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(index++, L"dc0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(index++, L"dc0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(index++, L"dc0", L"ud0"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(index++, L"dc1", L"ud1", L"", Reliability::NodeDeactivationIntent::Enum::Restart, Reliability::NodeDeactivationStatus::Enum::DeactivationComplete));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(index++, L"dc1", L"ud1", L"", Reliability::NodeDeactivationIntent::Enum::RemoveData, Reliability::NodeDeactivationStatus::Enum::DeactivationComplete));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(index++, L"dc2", L"ud2", L"", Reliability::NodeDeactivationIntent::Enum::Restart, Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckComplete));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(index++, L"dc2", L"ud2", L"", Reliability::NodeDeactivationIntent::Enum::RemoveData, Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckComplete));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0,S/1,S/3,P/4,S/7"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        auto actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 2", value))) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");
    }

    void Cases::PlacementFaultDomainMultiLevelWithDeactivation()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementFaultDomainMultiLevelWithDeactivation");
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);
        int index = 0;
        plb.UpdateNode(CreateNodeDescription(index++, L"rack0/dc0", L"ud3"));
        plb.UpdateNode(CreateNodeDescription(index++, L"rack0/dc1", L"ud4"));
        plb.UpdateNode(CreateNodeDescription(index++, L"rack1/dc0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(index++, L"rack1/dc1", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(index++, L"rack1/dc2", L"ud2"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(index++, L"rack2/dc0", L"ud5", L"", Reliability::NodeDeactivationIntent::Enum::Restart, Reliability::NodeDeactivationStatus::Enum::DeactivationComplete));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(index++, L"rack2/dc1", L"ud6", L"", Reliability::NodeDeactivationIntent::Enum::RemoveNode, Reliability::NodeDeactivationStatus::Enum::DeactivationComplete));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(index++, L"rack2/dc0", L"ud7", L"", Reliability::NodeDeactivationIntent::Enum::Restart, Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckComplete));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(index++, L"rack2/dc1", L"ud8", L"", Reliability::NodeDeactivationIntent::Enum::RemoveData, Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckComplete));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/2,S/4,S/5,S/6"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        auto actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");
    }

    void Cases::PlacementWithCapacityTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithCapacityTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"Count/25"));
        plb.UpdateNode(CreateNodeDescription(1));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false));

        for (int i = 0; i < 100; i++)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        }

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(100u == actionList.size()) << fatal;
        expect(25 == CountIf(actionList, ActionMatch(L"* add instance 0", value))) << fatal;
    }

    void Cases::PlacementWithCapacityTest2()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithCapacityTest2");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/4000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/6000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/6000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"MyMetric/4000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(5, L"MyMetric/4000"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/5000/5000")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/5000/5000")));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true, CreateMetrics(L"MyMetric/1.0/5000/5000")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        expect(0u == fm_->MoveActions.size()) << fatal;
    }

    void Cases::PlacementWithBlockListTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithBlockListTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(1));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::move(blockList)));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //should have 5 add
        expect(5u == actionList.size()) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"* add * 1", value))) << fatal;

        fm_->Clear();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 2));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 2));
        fm_->RefreshPLB(Stopwatch::Now());

        //should have 10 add
        std::vector<std::wstring> actionList2 = GetActionListString(fm_->MoveActions);

        expect(10u == actionList2.size()) << fatal;
        expect(2 == CountIf(actionList2, ActionMatch(L"* add * 1", value))) << fatal;
    }

    void Cases::PlacementOnAllNodesWithBlockListTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementOnAllNodesWithBlockListTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(1));
        blockList.insert(CreateNodeId(2));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::move(blockList)));
        // Placing the service on every node.
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false, std::vector<ServiceMetric>(), FABRIC_MOVE_COST_LOW, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"I/0,I/1,I/3,I/4"), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"* drop * 1", value))) << fatal;
    }

    void Cases::PlacementWithFaultDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithFaultDomainTest");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack1"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc2/rack0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(6), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(7), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(8), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(9), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(30u == actionList.size()) << fatal;
        expect(5 == CountIf(actionList, ActionMatch(L"* add instance 0", value))) << fatal;
        expect(5 == CountIf(actionList, ActionMatch(L"* add instance 1", value))) << fatal;
        expect(10 == CountIf(actionList, ActionMatch(L"* add instance 2", value))) << fatal;
        expect(10 == CountIf(actionList, ActionMatch(L"* add instance 3", value))) << fatal;
    }

    void Cases::PlacementWithFaultDomainAndUpgradeDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithFaultDomainAndUpgradeDomainTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"fd0", L"ud2"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd0", L"ud2"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd1", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd1", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd1", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd1", L"ud3"));
        plb.UpdateNode(CreateNodeDescription(6, L"fd1", L"ud3"));
        plb.UpdateNode(CreateNodeDescription(7, L"fd1", L"ud3"));
        plb.UpdateNode(CreateNodeDescription(8, L"fd2", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(9, L"fd2", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(10, L"fd2", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(11, L"fd2", L"ud3"));
        plb.UpdateNode(CreateNodeDescription(12, L"fd3", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(13, L"fd3", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(14, L"fd3", L"ud2"));
        plb.UpdateNode(CreateNodeDescription(15, L"fd3", L"ud2"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/13"), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(8u == actionList.size()) << fatal;
        // TODO: more verifications to verify the target node are in different domains
    }

    void Cases::PlacementWithUpgradeDomainAndPlacementConstraints()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeDomainAndPlacementConstraints");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> goodProperties;
        goodProperties.insert(std::make_pair(L"NodeType", L"OK"));
        std::map<std::wstring, std::wstring> badProperties;
        badProperties.insert(std::make_pair(L"NodeType", L"NotOK"));

        // Entire UD0 not OK for placement
        plb.UpdateNode(CreateNodeDescription(0, L"fd0", L"ud0", std::map<std::wstring, std::wstring> (badProperties)));
        plb.UpdateNode(CreateNodeDescription(1, L"fd1", L"ud0", std::map<std::wstring, std::wstring>(badProperties)));
        plb.UpdateNode(CreateNodeDescription(2, L"fd2", L"ud1", std::map<std::wstring, std::wstring>(goodProperties)));
        plb.UpdateNode(CreateNodeDescription(3, L"fd3", L"ud1", std::map<std::wstring, std::wstring>(goodProperties)));
        plb.UpdateNode(CreateNodeDescription(4, L"fd4", L"ud2", std::map<std::wstring, std::wstring>(goodProperties)));
        plb.UpdateNode(CreateNodeDescription(5, L"fd5", L"ud2", std::map<std::wstring, std::wstring>(goodProperties)));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        plb.UpdateService(ServiceDescription(
            std::wstring(L"TestService"),      //std::wstring && serviceName,
            std::wstring(L"TestType"),   //std::wstring && servicTypeName,
            std::wstring(L""),                       //std::wstring && applicationName,
            true,                               //bool isStateful,
            std::wstring(L"NodeType==OK"),                       //std::wstring && placementConstraints,
            std::wstring(L""),                       //std::wstring && affinitizedService,
            true,                               //bool alignedAffinity,
            std::vector<ServiceMetric>(),       //std::vector<ServiceMetric> && metrics,
            FABRIC_MOVE_COST_LOW,               //uint defaultMoveCost,
            false,                              //bool onEveryNode,
            1,                                  //int partitionCount = 0,
            4,                                  //int targetReplicaSetSize = 0,
            false));                            // bool hasPersistedState = true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/2,S/4"), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithSkewFaultDomainAndUpgradeDomainTest()
    {
        std::wstring testName = L"PlacementWithSkewFaultDomainAndUpgradeDomainTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow, and tests an edge case - execute only in test mode (functional)
            Trace.WriteInfo("PLBPlacementTestSource", "Skipping {0} (IsTestMode == false).", testName);
            return;
        }

        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 50);
        PLBConfigScopeChange(SimulatedAnnealingIterationsPerRound, int, 1000);

        plb.UpdateNode(CreateNodeDescription(0, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd1", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd2", L"ud2"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd3", L"ud3"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd4", L"ud4"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd0", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(6, L"fd1", L"ud2"));
        plb.UpdateNode(CreateNodeDescription(7, L"fd2", L"ud3"));
        plb.UpdateNode(CreateNodeDescription(8, L"fd3", L"ud4"));
        plb.UpdateNode(CreateNodeDescription(9, L"fd4", L"ud0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        for (int i = 0; i < 5; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService"), 0, CreateReplicas(L""), 5));
        }

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(25u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithFaultDomainAndBlockListTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithFaultDomainAndBlockListTest: service type disabled in one fd, we should still place in the other fd");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc1"));

        std::set<Federation::NodeId> blockList;
        blockList.insert(CreateNodeId(2));
        blockList.insert(CreateNodeId(3));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::move(blockList)));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add * 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add * 1", value))) << fatal;
    }

    void Cases::PlacementWithAffinityTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest");
        PLBConfigScopeChange(PlaceChildWithoutParent, bool, false);
        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(ServiceMetric::PrimaryCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::ReplicaCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::CountName, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        wchar_t metricStr[] = L"PrimaryCount/0.0/0/0,ReplicaCount/0.0/0/0,Count/0.0/0/0";
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest1_TestService0", L"TestType", true, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest1_TestService1", L"TestType", true, L"PlacementWithAffinityTest1_TestService0", CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest1_TestService2", L"TestType", true, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest1_TestService3", L"TestType", true, L"PlacementWithAffinityTest1_TestService2", CreateMetrics(metricStr)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityTest1_TestService0"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest1_TestService1"), 0, CreateReplicas(L""), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"PlacementWithAffinityTest1_TestService2"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"PlacementWithAffinityTest1_TestService3"), 0, CreateReplicas(L""), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(6u == actionList.size()) << fatal;

        // TODO: more verification
    }

    void Cases::PlacementWithAffinityTest2()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest2");
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, false);
        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(ServiceMetric::PrimaryCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::ReplicaCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::CountName, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        wchar_t metricStr[] = L"PrimaryCount/0.0/0/0,ReplicaCount/0.0/0/0,Count/0.0/0/0";
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest2_TestService0", L"TestType", true, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest2_TestService1", L"TestType", true, L"PlacementWithAffinityTest2_TestService0", CreateMetrics(metricStr)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityTest2_TestService0"), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest2_TestService1"), 0, CreateReplicas(L"P/1"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        if (!PLBConfig::GetConfig().MoveExistingReplicaForPlacement)
        {
            expect(0u == actionList.size()) << fatal;
        }
        else
        {
            expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary *", value))) << fatal;
        }
    }

    void Cases::PlacementWithAffinityTest3()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest3");
        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(ServiceMetric::PrimaryCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::ReplicaCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::CountName, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        wchar_t metricStr[] = L"PrimaryCount/0.0/0/0,ReplicaCount/0.0/0/0,Count/0.0/0/0";
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest3_TestService0", L"TestType", true, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest3_TestService1", L"TestType", true, L"PlacementWithAffinityTest3_TestService0", CreateMetrics(metricStr)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityTest3_TestService0"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest3_TestService1"), 0, CreateReplicas(L"P/1, S/2, S/3"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        // No need to verify any thing here. If we changed the behavior for parent service placement, we can add verification.
    }

    void Cases::PlacementWithAffinityTest4()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest4");
        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(ServiceMetric::PrimaryCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::ReplicaCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::CountName, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        wchar_t metricStr[] = L"PrimaryCount/0.0/0/0,ReplicaCount/0.0/0/0,Count/0.0/0/0";
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest4_TestService0", L"TestType", true, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest4_TestService1", L"TestType", true, L"PlacementWithAffinityTest4_TestService0", CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest4_TestService2", L"TestType", true, L"PlacementWithAffinityTest4_TestService0", CreateMetrics(metricStr)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityTest4_TestService0"), 0, CreateReplicas(L""), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest4_TestService1"), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest4_TestService1"), 0, CreateReplicas(L"P/2, S/3"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;

        // No need to verify any thing here. If we changed the behavior for parent service placement, we can add verification.
    }

    void Cases::PlacementWithAffinityTest5()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest5");
        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(ServiceMetric::PrimaryCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::ReplicaCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::CountName, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        wchar_t metricStr[] = L"PrimaryCount/0.0/0/0,ReplicaCount/0.0/0/0,Count/0.0/0/0";

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest5_TestService0", L"TestType", false, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest5_TestService1", L"TestType", false, L"PlacementWithAffinityTest5_TestService0", CreateMetrics(metricStr)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityTest5_TestService0"), 0, CreateReplicas(L"I/0, I/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest5_TestService1"), 0, CreateReplicas(L"I/1"), 2));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeStateful"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest5_TestService2", L"TestTypeStateful", true, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest5_TestService3", L"TestTypeStateful", true, L"PlacementWithAffinityTest5_TestService2", CreateMetrics(metricStr)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"PlacementWithAffinityTest5_TestService2"), 0, CreateReplicas(L"P/2, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"PlacementWithAffinityTest5_TestService3"), 0, CreateReplicas(L"P/2"), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        // Extra instances/replicas of child service should not get placed; replicaDifference is 2, but only 1 is placed
        expect(1 == CountIf(actionList, ActionMatch(L"1 add instance *", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 add secondary *", value))) << fatal;

    }

    void Cases::PlacementWithAffinityTest6()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest6");
        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(ServiceMetric::PrimaryCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::ReplicaCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::CountName, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeStateful"), std::set<NodeId>()));
        wchar_t metricStr[] = L"PrimaryCount/0.0/0/0,ReplicaCount/0.0/0/0,Count/0.0/0/0";
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest6_TestService0", L"TestTypeStateful", true, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest6_TestService1", L"TestTypeStateful", true, L"PlacementWithAffinityTest6_TestService0", CreateMetrics(metricStr)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityTest6_TestService0"), 0, CreateReplicas(L"P/2, S/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest6_TestService1"), 0, CreateReplicas(L"P/2"), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"PlacementWithAffinityTest6_TestService1"), 0, CreateReplicas(L"P/2"), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;

        expect(2 == CountIf(actionList, ActionMatch(L"1 add secondary 3|4", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"2 add secondary 3|4", value))) << fatal;

    }

    void Cases::PlacementWithAffinityTest7()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest7: parent and child should be together even if child FT id is less than parent FT id");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 20; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::set<NodeId> blockList;
        for (int i = 0; i < 15; ++i)
        {
            blockList.insert(CreateNodeId(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeParent"), std::move(blockList)));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeChild"), std::set<NodeId>()));
        wchar_t metricStr[] = L"PrimaryCount/0.0/0/0,ReplicaCount/0.0/0/0,Count/0.0/0/0";

        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest7_TestService0", L"TestTypeParent", true, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest7_TestService1", L"TestTypeChild", true, L"PlacementWithAffinityTest7_TestService0", CreateMetrics(metricStr)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityTest7_TestService1"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest7_TestService0"), 0, CreateReplicas(L""), 3));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(6u == actionList.size()) << fatal;

        // TODO: verify colocation
        expect(0 == CountIf(actionList, ActionMatch(L"0 add * 0|1|2|3|4|5|6|7|8|9|10|11|12|13|14", value))) << fatal;
    }

    void Cases::PlacementWithAffinityTest8()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest8");
        PLBConfigScopeChange(PlaceChildWithoutParent, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeStateful"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest8_TestService0", L"TestTypeStateful", true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest8_TestService1", L"TestTypeStateful", true, L"PlacementWithAffinityTest8_TestService0"));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest8_TestService1"), 0, CreateReplicas(L"P/2"), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithAffinityTest9()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest9");
        PLBConfigScopeChange(PlaceChildWithoutParent, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeStateful"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest9_TestService0", L"TestTypeStateful", true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest9_TestService1", L"TestTypeStateful", true, L"PlacementWithAffinityTest9_TestService0"));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest9_TestService1"), 0, CreateReplicas(L"P/2"), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithAffinityTest10()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityTest10");
        PLBConfigScopeChange(PlaceChildWithoutParent, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeStateful"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"PlacementWithAffinityTest10_TestService0", L"TestTypeStateful", true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"PlacementWithAffinityTest10_TestService1", L"TestTypeStateful", true, L"PlacementWithAffinityTest10_TestService0"));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityTest10_TestService0"), 0, CreateReplicas(L"P/0/B, SB/1, SB/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest10_TestService1"), 0, CreateReplicas(L""), 3));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;

        fm_->Clear();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest10_TestService1"), 0, CreateReplicas(L""), 3));
        fm_->RefreshPLB(Stopwatch::Now());

        actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;

        fm_->Clear();
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityTest10_TestService0"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityTest10_TestService1"), 0, CreateReplicas(L""), 3));
        fm_->RefreshPLB(Stopwatch::Now());

        actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithAffinityNonPrimaryAlignmentTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityNonPrimaryAlignmentTest");
        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(ServiceMetric::PrimaryCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::ReplicaCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::CountName, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeStateful"), std::set<NodeId>()));
        wchar_t metricStr[] = L"PrimaryCount/0.0/0/0,ReplicaCount/0.0/0/0,Count/0.0/0/0";
        plb.UpdateService(ServiceDescription(std::wstring(L"PlacementWithAffinityNonPrimaryAlignmentTest_TestService0"), std::wstring(L"TestTypeStateful"), std::wstring(L""), true, std::wstring(L""),
            std::wstring(L""), true, CreateMetrics(metricStr), FABRIC_MOVE_COST_LOW, false));
        plb.UpdateService(ServiceDescription(std::wstring(L"PlacementWithAffinityNonPrimaryAlignmentTest_TestService1"), std::wstring(L"TestTypeStateful"), std::wstring(L""), true, std::wstring(L""),
            std::wstring(L"PlacementWithAffinityNonPrimaryAlignmentTest_TestService0"), false, CreateMetrics(metricStr), FABRIC_MOVE_COST_LOW, false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithAffinityNonPrimaryAlignmentTest_TestService0"), 0, CreateReplicas(L"P/2, S/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithAffinityNonPrimaryAlignmentTest_TestService1"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"PlacementWithAffinityNonPrimaryAlignmentTest_TestService1"), 0, CreateReplicas(L""), 3));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(6u == actionList.size()) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"1 add primary 3|4", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add primary 3|4", value))) << fatal;

    }

    void Cases::PlacementWithAffinityAndBlockList()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityAndBlockList");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 6; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, wformatString("faultdomain_{0}", i % 3)));
        }

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(2));

        std::wstring parentService = L"PlacementWithAffinityAndBlockList_TestService1";
        std::wstring childService = L"PlacementWithAffinityAndBlockList_TestService2";

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ParentType"), std::set<NodeId>(blockList)));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ChildType"), std::set<NodeId>(blockList)));
        plb.UpdateService(CreateServiceDescription(parentService, L"ParentType", true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(
            childService, L"ChildType", true, parentService, std::vector<ServiceMetric>()));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(parentService), 0, CreateReplicas(L"P/0, S/1, S/2/B"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(childService), 0, CreateReplicas(L"P/0, S/1"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        expect(0u == fm_->MoveActions.size()) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerDropParentReplica()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerDropParentReplica");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 4));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 5));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), -1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3, S/4"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Parent should be allowed to drop one of its colocated replicas because it would not violate affinity constraint
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 1|2|3", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerDropChildReplicas()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerDropChildReplicas");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 4));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3, S/4"), -1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3, S/4"), -1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // PLB should drop one of the non-colocated replicas for each child
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop secondary 3|4", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 drop secondary 3|4", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerDropParentReplicaBelowTarget()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerDropParentReplicaBelowTarget");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 4));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/2"), -1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // PLB should drop parent secondary
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 1|2", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerDropChildAndParentReplicas()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerDropChildAndParentReplicas");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 4));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), -1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3, S/4"), -1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // PLB should drop non-colocated child and any of the parent secondaries
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 1|2|3", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop secondary 4", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerDropChildToBeDropped()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerDropChildToBeDropped");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 2));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 3));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1"), 0));
        // One secondary replica of the child partition is ToBeDropped
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2/R"), -1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // PLB should drop the only valid child secondary
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerMissingChildReplicas()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerMissingChildReplicas");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 4));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 5));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/2, S/3"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Affinity constraint should allow creation of an additional, non-colocated, child replica for TestService2 because target replica counts allow it
        // TestService1 should have its replica created on node 1 per affinity constraint
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add secondary 4", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTarget()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTarget");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 5));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        // Allow placing additional child if all existing parents are collocated, even though parent has not reached target count
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 4", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTargetAndNotColocated()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTargetAndNotColocated");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 5));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/2, S/3, S/4"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        // While in affinity violation, allow the child replica to be created only on a node where parent replica exists
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerMissingParentReplica()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerMissingParentReplica");
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 4));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Parent is allowed to be placed anywhere, in this case on the last node because dummy PLB is enabled
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 3", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerMissingParentAndChildReplica()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerMissingParentAndChildReplica");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 5));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // We process parents first, so PLB will first add missing replica for parent, which will fix the affinity constraint violation
        // and allow the creation of an additional child replica - all in the same run
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary *", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary *", value))) << fatal;
    }

    void Cases::PlacementWithAffinityChildTargetLargerMissingChildReplicaPlacementWithMove()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityChildTargetLargerMissingChildReplicaPlacementWithMove");
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 0.1);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);
        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType0"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType0", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 3));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType1", true, L"TestService0", CreateMetrics(L""), false, 4));

        // TestService1 (child) has blocklisted Node 1, therefore TestService0 (parent) will be moved to fix the affinity
        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(1));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::move(blockList)));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/2, S/3"), 1));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        // Refresh again and the scheduler action should be CreationWithMove
        fm_->RefreshPLB(Stopwatch::Now());

        actionList = GetActionListString(fm_->MoveActions);

        // CreationWithMove will move parent from a node where child cannot be placed
        // in order to fix the affinity and allow additional child replica creation
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 move secondary 1=>2|3|4", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 4", value))) << fatal;
    }

    void Cases::PlacementWithAffinityParentTargetLargerDropParentReplica()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityParentTargetLargerDropParentReplica");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 4));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 3));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3, S/4"), -1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Parent should drop a non-colocated replica
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 3|4", value))) << fatal;
    }

    void Cases::PlacementWithAffinityParentTargetLargerDropChildReplica()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityParentTargetLargerDropChildReplica");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 4));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 3));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/4"), -1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Child can drop any replica
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop secondary *", value))) << fatal;
    }

    void Cases::PlacementWithAffinityParentTargetLargerMissingParentReplica()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityParentTargetLargerMissingParentReplica");
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 4));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 3));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/3"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Parent is allowed to be placed anywhere, in this case on the last node because dummy PLB is enabled
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 4", value))) << fatal;
    }

    void Cases::PlacementWithAffinityParentTargetLargerMissingChildReplica()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityParentTargetLargerMissingChildReplica");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 4));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L""), false, 3));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/4"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Child should be placed with the parent
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 1|3", value))) << fatal;
    }

    void Cases::PlacementWithInitialViolationsTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithInitialViolationsTest");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(4, L"dc1"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/3"), 2)); // 2 or 4
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 1)); // 2 or 4
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 2)); // 2 or 4 should has one, 1/2/3/4 has another
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 1)); // 2 or 4
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/3, S/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/4, S/3, S/2"), 1)); // 0 or 1

        fm_->RefreshPLB(Stopwatch::Now());

        // TODO: more strict check. should place on the domain with least number replicas
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2 == CountIf(actionList, ActionMatch(L"0 add secondary 1|2|4", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 2|4", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"2 add secondary 1|2|3|4", value))) << fatal;
        expect(2 != CountIf(actionList, ActionMatch(L"2 add secondary 1|3", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"3 add secondary 2|4", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"5 add secondary 0|1", value))) << fatal;
    }

    void Cases::PlacementWithMissingNodePropertiesTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithMissingNodePropertiesTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::wstring properties = L"abcdefghij";
        int missingPropertyNodes = 10;
        for (int i = 0; i < missingPropertyNodes; i++)
        {
            std::map<std::wstring, std::wstring> nodeProperties;
            std::wstring nodeProperty;
            nodeProperty.push_back(properties[i]);
            nodeProperties.insert(std::make_pair(nodeProperty, L"1"));
            plb.UpdateNode(CreateNodeDescription(i, L"", L"", std::move(nodeProperties)));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService", L"TestType", true, L"z == 1"));


        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        fm_->Clear();

        for (int i = 0; i < 3; i++)
        {
            std::map<std::wstring, std::wstring> nodeProperties;
            nodeProperties.insert(std::make_pair(L"z", L"1"));
            plb.UpdateNode(CreateNodeDescription(i + missingPropertyNodes, L"", L"", std::move(nodeProperties)));
        }

        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }


    /*BOOST_AUTO_TEST_CASE(PlacementWithInBuildThrottlingTest)
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithInBuildThrottlingTest");
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(InBuildThrottlingEnabled, bool, true);
        PLBConfigScopeChange(InBuildThrottlingAssociatedMetric, wstring, L"Metric1");
        PLBConfigScopeChange(InBuildThrottlingGlobalMaxValue, int, 10);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(wstring(L"TestType"), set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService1", L"TestType", true, CreateMetrics(L"Metric1/1.0/1/1,Metric2/1.0/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService2", L"TestType", true, CreateMetrics(L"Metric2/1.0/1/1,Metric3/1.0/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService3", L"TestType", true, CreateMetrics(L"Metric4/1.0/1/1,Metric5/1.0/1/1")));

        for (int i = 0; i < 5; ++i)
        {
            // inbuild replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1/B"), 0));
        }
        for (int i = 5; i < 50; ++i)
        {
            // to be created replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 1));
        }

        for (int i = 50; i < 75; ++i)
        {
            // to be created replicas with different metrics
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 1));
        }
        for (int i = 75; i < 100; ++i)
        {
            // to be created replicas in different service domains
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService3"), 0, CreateReplicas(L"P/0"), 1));
        }

        StopwatchTime now = Stopwatch::Now();

        // 0~49 are throttled, 50~99 is not throttled
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(55u, fm_->MoveActions.size());

        fm_->Clear();
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(0u, fm_->MoveActions.size());

        for (int i = 0; i < 5; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1"), 0));
        }
        for (int i = 5; i < 10; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1/B"), 0));
        }
        for (int i = 50; i < 100; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1/B"), 0));
        }
        fm_->Clear();
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(5u, fm_->MoveActions.size());

        for (int i = 5; i < 10; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 2, CreateReplicas(L"P/0, S/1"), 0));
        }
        for (int i = 10; i < 15; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 2, CreateReplicas(L"P/0, S/1"), 0));
        }
        fm_->Clear();
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(10u, fm_->MoveActions.size());

        fm_->Clear();
        now += PLBConfig::GetConfig().MaxMovementExecutionTime;
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(10u, fm_->MoveActions.size());
    }


    BOOST_AUTO_TEST_CASE(PlacementWithSwapPrimaryThrottlingTest)
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithSwapPrimaryThrottlingTest");
        PLBConfigScopeChange(SwapPrimaryThrottlingEnabled, bool, true);
        PLBConfigScopeChange(SwapPrimaryThrottlingAssociatedMetric, wstring, L"Metric1");
        PLBConfigScopeChange(SwapPrimaryThrottlingGlobalMaxValue, int, 10);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(wstring(L"TestType"), set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService1", L"TestType", true, CreateMetrics(L"Metric1/1.0/1/1,Metric2/1.0/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService2", L"TestType", true, CreateMetrics(L"Metric2/1.0/1/1,Metric3/1.0/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService3", L"TestType", true, CreateMetrics(L"Metric4/1.0/1/1,Metric5/1.0/1/1")));

        for (int i = 0; i < 5; ++i)
        {
            // inbuild replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i), wstring(L"TestService1"), 0, CreateReplicas(L"P/0/B"), 0, swappingPrimaryFlag_));
        }
        for (int i = 5; i < 50; ++i)
        {
            // to be created replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 0, CreateReplicas(L""), 1));
        }

        for (int i = 50; i < 70; ++i)
        {
            // to be created secondary replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 1));
        }
        for (int i = 70; i < 90; ++i)
        {
            // to be created replicas with different metrics
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        }
        for (int i = 90; i < 100; ++i)
        {
            // to be created replicas in different service domains
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService3"), 0, CreateReplicas(L""), 1));
        }

        StopwatchTime now = Stopwatch::Now();

        // 0~49 are throttled, 50~99 is not throttled
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(55u, fm_->MoveActions.size());

        fm_->Clear();
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(0u, fm_->MoveActions.size());

        for (int i = 0; i < 5; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 1, CreateReplicas(L"P/0"), 0));
        }
        for (int i = 5; i < 10; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i), wstring(L"TestService1"), 1, CreateReplicas(L"P/0/B"), 0, swappingPrimaryFlag_));
        }
        for (int i = 50; i < 70; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 1, CreateReplicas(L"P/0, S/1/B"), 0));
        }
        for (int i = 70; i < 100; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i), wstring(L"TestService2"), 1, CreateReplicas(L"P/0/B"), 0, swappingPrimaryFlag_));
        }
        fm_->Clear();
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(5u, fm_->MoveActions.size());

        for (int i = 5; i < 10; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 2, CreateReplicas(L"P/0"), 0));
        }
        for (int i = 10; i < 15; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 2, CreateReplicas(L"P/0"), 0));
        }
        fm_->Clear();
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(10u, fm_->MoveActions.size());

        fm_->Clear();
        now += PLBConfig::GetConfig().MaxMovementExecutionTime;
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(10u, fm_->MoveActions.size());
    }

    BOOST_AUTO_TEST_CASE(PlacementWithInBuildSwapPrimaryThrottlingTest)
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithInBuildSwapPrimaryThrottlingTest");
        PLBConfigScopeChange(InBuildThrottlingEnabled, bool, true);
        PLBConfigScopeChange(InBuildThrottlingAssociatedMetric, wstring, L"Metric1");
        PLBConfigScopeChange(InBuildThrottlingGlobalMaxValue, int, 10);
        PLBConfigScopeChange(SwapPrimaryThrottlingEnabled, bool, true);
        PLBConfigScopeChange(SwapPrimaryThrottlingAssociatedMetric, wstring, L"Metric2");
        PLBConfigScopeChange(SwapPrimaryThrottlingGlobalMaxValue, int, 10);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(wstring(L"TestType"), set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService1", L"TestType", true, CreateMetrics(L"Metric1/1.0/1/1,Metric2/1.0/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService2", L"TestType", true, CreateMetrics(L"Metric2/1.0/1/1,Metric3/1.0/1/1")));
        plb.UpdateService(CreateServiceDescriptionWithEmptyApplication(
            L"TestService3", L"TestType", true, CreateMetrics(L"Metric4/1.0/1/1,Metric5/1.0/1/1")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), wstring(L"TestService1"), 0, CreateReplicas(L"P/0/B"), 0, swappingPrimaryFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1/B"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), wstring(L"TestService2"), 0, CreateReplicas(L"P/0/B"), 0, swappingPrimaryFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1/B"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), wstring(L"TestService3"), 0, CreateReplicas(L"P/0/B"), 0, swappingPrimaryFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), wstring(L"TestService3"), 0, CreateReplicas(L"P/0, S/1/B"), 0));

        for (int i = 10; i < 15; ++i)
        {
            // to be created replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 0, CreateReplicas(L""), 1));
        }
        for (int i = 15; i < 20; ++i)
        {
            // to be created replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 1));
        }
        for (int i = 20; i < 25; ++i)
        {
            // to be created replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        }
        for (int i = 25; i < 30; ++i)
        {
            // to be created replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 1));
        }

        for (int i = 50; i < 100; ++i)
        {
            // to be created secondary replicas
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), wstring(L"TestService3"), 0, CreateReplicas(L"P/0"), 1));
        }

        StopwatchTime now = Stopwatch::Now();

        // 0~49 are throttled, 50~99 is not throttled
        fm_->RefreshPLB(now);
        VERIFY_ARE_EQUAL(66u, fm_->MoveActions.size());
    }
    */

    void Cases::PromoteSecondaryTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PromoteSecondaryTest");
        PLBConfigScopeChange(PlacementSearchTimeout, TimeSpan, TimeSpan::Zero);
        PLBConfigScopeChange(FastBalancingSearchTimeout, TimeSpan, TimeSpan::Zero);
        PLBConfigScopeChange(SlowBalancingSearchTimeout, TimeSpan, TimeSpan::Zero);
        PLBConfigScopeChange(UseSeparateSecondaryLoad, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/55"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/55"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/55"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/60"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"MyMetric/60"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", false, CreateMetrics(L"MyMetric/1.0/0/0")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"I/0, I/1, I/2, I/3"), 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"MyMetric", 50));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/1, S/2, S/3, S/4"), 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService2", L"MyMetric", 10, 5));

        fm_->RefreshPLB(Stopwatch::Now());

        expect(0 == plb.CompareNodeForPromotion(L"TestService2", CreateGuid(1), CreateNodeId(1), CreateNodeId(2))) << fatal;
        expect(0 < plb.CompareNodeForPromotion(L"TestService2", CreateGuid(1), CreateNodeId(2), CreateNodeId(3))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(L"TestService2", CreateGuid(1), CreateNodeId(3), CreateNodeId(4))) << fatal;
    }

    void Cases::PromoteSecondaryWithAffinityTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PromoteSecondaryWithAffinityTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService1"));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/1, S/2, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3, S/4"), 0));

        // To be able to compare nodes
        plb.ProcessPendingUpdatesPeriodicTask();

        expect(0 < plb.CompareNodeForPromotion(L"TestService2", CreateGuid(1), CreateNodeId(2), CreateNodeId(3))) << fatal;
        expect(0 < plb.CompareNodeForPromotion(L"TestService2", CreateGuid(1), CreateNodeId(4), CreateNodeId(3))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(L"TestService2", CreateGuid(1), CreateNodeId(2), CreateNodeId(4))) << fatal;
    }

    void Cases::PromoteSecondaryWithAffinityTest2()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PromoteSecondaryWithAffinityTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/55"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/5"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/5"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"MyMetric/80"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/0/0")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestType", true, L"TestService1", CreateMetrics(L"MyMetric/1.0/2/1")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService3", L"TestType", true, L"TestService1", CreateMetrics(L"MyMetric/1.0/30/1")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService4", L"TestType", true, L"TestService1", CreateMetrics(L"MyMetric/1.0/30/1")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService4"), 0, CreateReplicas(L"P/0, S/1"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"MyMetric", 5, 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService2", L"MyMetric", 5, 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService3", L"MyMetric", 20, 5));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(3, L"TestService4", L"MyMetric", 20, 5));

        plb.ProcessPendingUpdatesPeriodicTask();

        // both 2,3 has enough capacity for the primary but 2 does not have enough for affinitized services
        expect(0 < plb.CompareNodeForPromotion(L"TestService1", CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;
        expect(0 < plb.CompareNodeForPromotion(L"TestService1", CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(L"TestService2", CreateGuid(0), CreateNodeId(2), CreateNodeId(1))) << fatal;
    }

    void Cases::PromoteSecondaryWithApplicationCapacity()
    {
        std::wstring testName = L"PromoteSecondaryWithApplicationCapacity";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/20"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/30"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/40"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"MyMetric/30"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            std::wstring(applicationName),
            10,
            CreateApplicationCapacities(L"MyMetric/300/30/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring statefulServiceName = wformatString("{0}/StatefulService", applicationName);
        std::wstring statelessServiceName = wformatString("{0}/StatelessService", applicationName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(statefulServiceName),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/20/10")));

        // Stateless service is here just to provide load
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(statelessServiceName),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            false,
            CreateMetrics(L"MyMetric/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(statefulServiceName),
            0,
            CreateReplicas(L"S/0, S/1, S/2, S/3, S/4"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(statelessServiceName),
            0,
            CreateReplicas(L"I/0, I/1, I/2, I/3, I/4"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(statelessServiceName),
            0,
            CreateReplicas(L"I/0, I/2, I/3"),
            0));

        // There is a secondary on every node using load of 10. Primary load is 20.
        // Node:                   0    1    2    3    4
        // Node Capacity:          -    20   30   40   30
        // App Capacity :          30   30   30   30   30
        // Application Load:       30   20   30   30   20
        // Can swap here?          N    N    N    N    Y
        // Reason (App,Node,Both): A    N    B    A    -

        // We need to prefer node 4 to any other node
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(0), CreateNodeId(4))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(1), CreateNodeId(4))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(2), CreateNodeId(4))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(3), CreateNodeId(4))) << fatal;

        // All other combinations should return 0 when comparing because both will be in violation
        for (int node1 = 0; node1 < 4; ++node1)
        {
            for (int node2 = node1 + 1; node2 < 4; ++node2)
            {
                expect(0 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(node1), CreateNodeId(node2))) << fatal;
            }
        }
    }

    void Cases::PromoteSecondaryWithApplicationCapacityAndOutsideService()
    {
        std::wstring testName = L"PromoteSecondaryWithApplicationCapacityAndOutsideService";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(CreateNodeDescription(3));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            std::wstring(applicationName),
            10,
            CreateApplicationCapacities(L"MyMetric/300/30/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring statefulServiceName = wformatString("{0}/StatefulService", applicationName);
        std::wstring statelessServiceName = wformatString("{0}/StatelessService", applicationName);
        std::wstring outsideServiceName = L"fabric:/NoApplication/OutsideService";

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(statefulServiceName),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/20/10")));

        // Stateless service is here just to provide load (within application)
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(statelessServiceName),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            false,
            CreateMetrics(L"MyMetric/1.0/20/20")));

        // Outside service that will have instance on every node (load is over application capacity).
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(outsideServiceName),
            std::wstring(serviceTypeName),
            std::wstring(L""),
            false,
            CreateMetrics(L"MyMetric/1.0/50/50")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(statefulServiceName),
            0,
            CreateReplicas(L"S/0,S/1,S/2,S/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(statelessServiceName),
            0,
            CreateReplicas(L"I/2,I/3"),
            0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            std::wstring(outsideServiceName),
            0,
            CreateReplicas(L"I/0,I/1,I/2,I/3"),
            0));

        // There is a secondary on every node using load of 10. Primary load is 20.
        // Node:                   0    1    2    3
        // App Capacity:           30   30   30   30
        // Application Load:       10   10   30   30
        // Total Load:             60   60   80   80
        // Can swap here?          Y    Y    N    N

        // Nodes 2 and 3 should always be prefered to nodes 0 and 1 (violation).
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(0), CreateNodeId(2))) << fatal;
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(0), CreateNodeId(3))) << fatal;
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(1), CreateNodeId(2))) << fatal;
        expect(-1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;

        // Nodes 0 and 1 are equal (same as nodes 2 and 3)
        expect(0 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(0), CreateNodeId(1))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;

        // Just to check symmetry: let's revert the nodes in  the first comparison.
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(2), CreateNodeId(0))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(3), CreateNodeId(0))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(2), CreateNodeId(1))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(3), CreateNodeId(1))) << fatal;
    }

    void Cases::PromoteSecondaryWithApplicationCapacityMultiMetrics()
    {
        // There are 3 metrics in this test:
        //      AppOnlyMetric   - capacity is defined only in application.
        //      CommonMetric    - capacity is defined both for node and application (but application will be more than enough).
        //      NodeOnlyMetric  - capacity is defined only one nodes.
        std::wstring testName = L"PromoteSecondaryWithApplicationCapacityMultiMetrics";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // This node will be limited only by application capacity.
        plb.UpdateNode(CreateNodeDescription(0));
        // This node will be limited by node capacity (load from FU0 will reach the limit for NodeOnlyMetric).
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"NodeOnlyMetric/10,CommonMetric/500"));
        // This node will be limited by application capacity only (node capacity is there, but can hold 5 replicas).
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"NodeOnlyMetric/50,CommonMetric/500"));
        // This node will be OK for swaps both in terms of application capacity and node capacity.
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"NodeOnlyMetric/50,CommonMetric/500"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);

        // CommonMetric - capacity is more than enough!
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            std::wstring(applicationName),
            10,
            CreateApplicationCapacities(L"CommonMetric/2000/500/0,ApplicationOnlyMetric/8000/2000/0")));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        std::wstring statefulServiceName = wformatString("{0}/StatefulService", applicationName);
        std::wstring statelessServiceName = wformatString("{0}/StatelessService", applicationName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(statefulServiceName),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            true,
            CreateMetrics(L"NodeOnlyMetric/1.0/20/10,CommonMetric/1.0/200/100,ApplicationOnlyMetric/1.0/2000/1000")));

        // Stateless service is here just to provide load
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            std::wstring(statelessServiceName),
            std::wstring(serviceTypeName),
            std::wstring(applicationName),
            false,
            CreateMetrics(L"NodeOnlyMetric/1.0/20/10,CommonMetric/1.0/200/100,ApplicationOnlyMetric/1.0/2000/1000")));

        // With this update, each node has this load:
        //  NodeOnlyMetric          - 10 (node 1 is at capacity)
        //  Common metric           - 100
        //  ApplicationOnlyMetric   - 1000
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(statefulServiceName),
            0,
            CreateReplicas(L"S/0, S/1, S/2, S/3"),
            0));

        // With this update, each node will have
        //  NodeOnlyMetric          - 20   on nodes: 0, 2 (OK),
        //  CommonMetric            - 200  on nodes: 0, 2 (OK)
        //  ApplicationOnlyMetric   - 2000 on nodes: 0, 2 (NOT OK for application).
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            std::wstring(statelessServiceName),
            0,
            CreateReplicas(L"I/0,I/2"),
            0));

        // We need to prefer node 3 to any other node
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(0), CreateNodeId(3))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(1), CreateNodeId(3))) << fatal;
        expect(1 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(2), CreateNodeId(3))) << fatal;

        // All other node combinations should be equal
        expect(0 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(0), CreateNodeId(1))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(0), CreateNodeId(2))) << fatal;
        expect(0 == plb.CompareNodeForPromotion(std::wstring(statefulServiceName), CreateGuid(0), CreateNodeId(1), CreateNodeId(2))) << fatal;
    }
    void Cases::NoServicesTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NoServicesTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        fm_->RefreshPLB(Stopwatch::Now());
        expect(0u == fm_->MoveActions.size()) << fatal;
    }

    void Cases::NoPartitionsTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NoPartitionsTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true));

        fm_->RefreshPLB(Stopwatch::Now());
        expect(0u == fm_->MoveActions.size()) << fatal;
    }

    void Cases::NoReplicasTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NoReplicasTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        expect(0u == fm_->MoveActions.size()) << fatal;
    }

    void Cases::NoMatchingReplicasTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NoMatchingReplicasTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(NodeDescription(CreateNodeInstance(3, 0), false, Reliability::NodeDeactivationIntent::Enum::None, Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(), NodeDescription::DomainId(), std::wstring(), std::map<std::wstring, unsigned int>(), std::map<std::wstring, unsigned int>()));
        plb.UpdateNode(NodeDescription(CreateNodeInstance(4, 0), false, Reliability::NodeDeactivationIntent::Enum::None, Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(), NodeDescription::DomainId(), std::wstring(), std::map<std::wstring, unsigned int>(), std::map<std::wstring, unsigned int>()));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true));
        plb.UpdateService(CreateServiceDescription(L"Parent", L"TestType", true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"Child", L"TestType", true, L"Parent"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/4, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/4, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/4, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(6), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(7), std::wstring(L"Parent"), 0, CreateReplicas(L"P/4, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(8), std::wstring(L"Child"), 0, CreateReplicas(L"P/4, S/3"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        expect(0u == fm_->MoveActions.size()) << fatal;
    }

    void Cases::PlacementManyServicesTest()
    {
        std::wstring testName = L"PlacementManyServicesTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow - execute only in test mode (functional)
            Trace.WriteInfo("PLBPlacementTestSource", "Skipping {0} (IsTestMode == false).", testName);
            return;
        }

        // Even if we are running functional test - in test mode this test lasts much longer - 415 instead of 17 seconds
        // Only engine part of the run is x80 slower
        PLBConfigScopeChange(IsTestMode, bool, false);

        int nodeCount = 100;
        for (int i = 0; i < nodeCount; i++)
        {
            std::map<std::wstring, std::wstring> nodeProperties;
            nodeProperties.insert(std::make_pair(L"A", L"0"));
            plb.UpdateNode(NodeDescription(CreateNodeInstance(i, 0),
                true,
                Reliability::NodeDeactivationIntent::Enum::None,
                Reliability::NodeDeactivationStatus::Enum::None,
                std::move(nodeProperties),
                std::move(NodeDescription::DomainId()),
                std::wstring(L""),
                std::map<std::wstring, unsigned int>(),
                CreateCapacities(L"MyMetric/1000000")));
        }

        std::set<NodeId> serviceTypeBlockList;
        serviceTypeBlockList.insert(CreateNodeId(0));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::move(serviceTypeBlockList)));

        plb.ProcessPendingUpdatesPeriodicTask();

        int fuId = 0;
        for (int i = 0; i < 5000; i++)
        {
            std::wstring serviceName = wformatString("TestService{0}", i);
            plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, L"TestType", true, L"A==0", CreateMetrics(L"MyMetric/1.0/1/1")));
            for (int j = 0; j < 10; j++)
            {
                plb.UpdateFailoverUnit(FailoverUnitDescription(
                    CreateGuid(fuId++), std::wstring(serviceName), 0,
                    CreateReplicas(wformatString("P/{0},S/{1},S/{2}", fuId % nodeCount, (fuId + 1) % nodeCount, (fuId + 2) % nodeCount)),
                    i >= 4980 ? 2 : 0));
            }
        }

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(400u == actionList.size()) << fatal;
    }

    void Cases::PlacementOnEveryNodeWithFaultDomain()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementOnEveryNodeWithFaultDomain");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(4, L"dc1"));
        plb.UpdateNode(CreateNodeDescription(5, L"dc2"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(ServiceDescription(std::wstring(L"TestService1"), std::wstring(L"TestType"), std::wstring(L""), false, std::wstring(L""), std::wstring(L""), true, std::vector<ServiceMetric>(), FABRIC_MOVE_COST_LOW, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L""), INT_MAX));

        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(6 == CountIf(actionList, ActionMatch(L"1 add instance *", value))) << fatal;
        expect(4 == CountIf(actionList, ActionMatch(L"2 add instance *", value))) << fatal;

    }

    void Cases::PlacementOnEveryNodeWithCapacity()
    {
       Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithCapacityTest2");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, unsigned int> capacities;
        capacities.insert(std::make_pair(L"MyMetric", 50));

        int nodeCount = 4;
        for (int i = 0; i < nodeCount; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/50"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", false, CreateMetrics(L"MyMetric/1.0/40/40")));
        plb.UpdateService(ServiceDescription(std::wstring(L"TestService2"), std::wstring(L"TestType"), std::wstring(L""), false, std::wstring(L""), std::wstring(L""), true, CreateMetrics(L"MyMetric/1.0/40/40"), FABRIC_MOVE_COST_LOW, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"I/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(nodeCount - 1 == CountIf(actionList, ActionMatch(L"2 add instance *", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"2 add instance 0", value))) << fatal;

    }

    void Cases::PlacementOnEveryNodeWithAddAndDrop()
    {
        std::wstring testName = L"PlacementOnEveryNodeWithAddAndDrop";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);

        plb.UpdateNode(CreateNodeDescription(0, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc1"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc2"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc3"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        std::wstring serviceName = wformatString("{0}_Service", testName);

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        // Create service on every node with constraints that prevent it from placement on node 0, and place instance on first 3 nodes
        plb.UpdateService(ServiceDescription(
            std::wstring(serviceName),
            std::wstring(serviceTypeName),
            std::wstring(L""),
            false, std::wstring(L"FaultDomain != fd:/dc0"),
            std::wstring(L""), true, std::vector<ServiceMetric>(),
            FABRIC_MOVE_COST_LOW,
            true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(serviceName),
            0,
            CreateReplicas(L"I/0,I/1,I/2"),
            INT_MAX));

        plb.ProcessPendingUpdatesPeriodicTask();

        // We have total of 4 nodes, 1 node in blocklist and 3 replicas.
        // We should first add one instance, and then drop the one that is violating
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1 == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add instance 3", value))) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");

        // Then, update the FM and failover unit
        fm_->Clear();
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 1, CreateReplicas(L"I/0,I/1,I/2,I/3"), INT_MAX));

        // In the second run we should drop an instance from node 0 (placement constraint)
        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinPlacementInterval);

        actionList = GetActionListString(fm_->MoveActions);
        expect(1 == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 0", value))) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");
    }

    void Cases::PlacementOnEveryNodeNotNeededWithPausedNode()
    {
        std::wstring testName = L"PlacementOnEveryNodeNotNeededWithPausedNode";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);

        plb.UpdateNode(CreateNodeDescription(0, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc1"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(2, L"dc2", L"", L"", Reliability::NodeDeactivationIntent::Enum::Pause));
        plb.UpdateNode(CreateNodeDescription(3, L"dc3"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        std::wstring serviceName = wformatString("{0}_Service", testName);

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        // Create service on every node, and place instance on first 3 nodes
        plb.UpdateService(ServiceDescription(std::wstring(serviceName), std::wstring(serviceTypeName), std::wstring(L""), false, std::wstring(L"FaultDomain != fd:/dc0"), std::wstring(L""), true, std::vector<ServiceMetric>(), FABRIC_MOVE_COST_LOW, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"I/0,I/1,I/2"), INT_MAX));

        plb.ProcessPendingUpdatesPeriodicTask();

        // We have total of 4 nodes, 2 nodes in blocklist and 3 replicas.
        // Node 3 is paused, and we cannot do anything with replica that is on it
        // In the first run we should add one instance on node 3
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1 == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add instance 3", value))) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");

        // Then, we update the new FailoverUnit
        fm_->Clear();
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 1, CreateReplicas(L"I/0,I/1,I/2,I/3"), INT_MAX));

        // In the second run we should drop an instance from node 0 (placement constraint)
        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinPlacementInterval);

        actionList = GetActionListString(fm_->MoveActions);
        expect(1 == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 0", value))) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");
    }

    void Cases::ServiceOnEveryNodeReplicaDrop()
    {
        std::wstring testName = L"ServiceOnEveryNodeReplicaDrop";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc1"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc2"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc3"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        std::wstring serviceName = wformatString("{0}_Service", testName);

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        // Create service on every node, and place instance on every node
        plb.UpdateService(ServiceDescription(std::wstring(serviceName), std::wstring(serviceTypeName), std::wstring(L""), false, std::wstring(L""), std::wstring(L""), true, std::vector<ServiceMetric>(), FABRIC_MOVE_COST_LOW, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"I/0,I/1,I/2,I/3"), INT_MAX));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Update service so that it can go only to dc0
        plb.UpdateService(ServiceDescription(std::wstring(serviceName), std::wstring(serviceTypeName), std::wstring(L""), false, std::wstring(L"FaultDomain ^ fd:/dc0"), std::wstring(L""), true, std::vector<ServiceMetric>(), FABRIC_MOVE_COST_LOW, true));

        // We expect PLB to drop one replica
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3 == actionList.size()) << fatal;
        expect(3 == CountIf(actionList, ActionMatch(L"0 drop instance *", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"0 drop instance 0", value))) << fatal;
    }

    void Cases::PlacementOnEveryNodeWithDeactivatedNodes()
    {
        std::wstring testName = L"PlacementOnEveryNodeWithDeactivatedNodes";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));

        plb.UpdateNode(NodeDescription(
            CreateNodeInstance(3, 0),
            true,
            Reliability::NodeDeactivationIntent::Enum::Pause,
            Reliability::NodeDeactivationStatus::Enum::DeactivationComplete,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"")));

        plb.UpdateNode(NodeDescription(
            CreateNodeInstance(4, 0),
            true,
            Reliability::NodeDeactivationIntent::Enum::Pause,
            Reliability::NodeDeactivationStatus::Enum::DeactivationComplete,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"")));

        std::wstring testType0 = wformatString("{0}{1}Type", testName, 0);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType0), std::set<NodeId>()));

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(3));
        std::wstring testType1 = wformatString("{0}{1}Type", testName, 1);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType1), std::move(blockList)));

        for (int i = 0; i < 5; ++i)
        {
            blockList.insert(CreateNodeId(i));
        }
        std::wstring testType2 = wformatString("{0}{1}Type", testName, 2);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType2), std::move(blockList)));

        std::wstring serviceName0 = wformatString("{0}{1}", testName, 0);
        plb.UpdateService(CreateServiceDescription(serviceName0, testType0, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName0), 0, CreateReplicas(L"I/0,I/1,I/2"), INT_MAX));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName0), 0, CreateReplicas(L"I/0,I/1,I/3"), INT_MAX));

        // Service 1 has replica on deactivated nodes and block list
        std::wstring serviceName1 = wformatString("{0}{1}", testName, 1);
        plb.UpdateService(CreateServiceDescription(serviceName1, testType1, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(serviceName1), 0, CreateReplicas(L"I/0,I/2,I/3,I/4"), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Verify in the trace that there is no replica placement attempted.
        expect(2u == actionList.size()) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"1 add instance 2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add instance 1", value))) << fatal;

    }

    void Cases::PlacementOnEveryNodeWithDeactivatedNodes2()
    {
        std::wstring testName = L"PlacementOnEveryNodeWithDeactivatedNodes2";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(NodeDescription(
            CreateNodeInstance(0, 0),
            true,
            Reliability::NodeDeactivationIntent::Enum::Pause,
            Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckComplete,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"")));

        plb.UpdateNode(NodeDescription(
            CreateNodeInstance(1, 0),
            true,
            Reliability::NodeDeactivationIntent::Enum::Pause,
            Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckComplete,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"")));

        for (int i = 2; i < 50; ++i)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::set<NodeId> blockList;

        // ServiceType1 has 50 nodes in block list
        for (int i = 1; i < 25; ++i)
        {
            blockList.insert(CreateNodeId(i));
        }
        std::wstring testType1 = wformatString("{0}{1}Type", testName, 1);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType1), std::move(blockList)));

        // ServiceType1 has 99 nodes in block list
        for (int i = 1; i < 50; ++i)
        {
            blockList.insert(CreateNodeId(i));
        }
        std::wstring testType2 = wformatString("{0}{1}Type", testName, 2);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType2), std::move(blockList)));

        std::wstring serviceName1 = wformatString("{0}{1}", testName, 1);
        plb.UpdateService(CreateServiceDescription(serviceName1, testType1, false));
        // Valid nodes are [25~49] minus N40 = 49
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName1), 0, CreateReplicas(L"I/0,I/2,I/3,I/40"), INT_MAX));

        std::wstring serviceName2 = wformatString("{0}{1}", testName, 2);
        plb.UpdateService(CreateServiceDescription(serviceName2, testType2, false));
        // No valid nodes
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName2), 0, CreateReplicas(L""), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(24u == actionList.size()) << fatal;
        expect(24 == CountIf(actionList, ActionMatch(L"0 add instance *", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"1 add instance *", value))) << fatal;

    }

    void Cases::PlacementWithRelaxConstraintsTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithRelaxConstraintsTest");
        PLBConfigScopeChange(AffinityConstraintPriority, int, 1);
        PLBConfigScopeChange(CapacityConstraintPriority, int, 1);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/10"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"MyMetric/1.0/8/8")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"MyMetric", 5, 5));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/2"), 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService", L"MyMetric", 3, 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/2"), 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService", L"MyMetric", 2, 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        expect(1u == fm_->MoveActions.size()) << fatal;

        fm_->Clear();

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 1, CreateReplicas(L"P/2"), 0));
        fm_->RefreshPLB(Stopwatch::Now());
    }

    void Cases::PlacementWithPrimaryReplicaFaultDomainConstraintsTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithPrimaryReplicaFaultDomainConstraintsTest");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc2/rack0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        // Test service try to place primary replica in dc0
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService", L"TestType", true, L"FaultDomain ^P fd:/dc0"));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(6), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(7), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(8), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(9), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(30u == actionList.size()) << fatal;
        expect(10 == CountIf(actionList, ActionMatch(L"* add primary 0", value))) << fatal;

    }

    void Cases::PlacementWithPrimaryReplicaFaultDomainConstraintsTest2()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithPrimaryReplicaFaultDomainConstraintsTest2");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc2/rack0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        // Test service try to place primary replica in dc0
        plb.ProcessPendingUpdatesPeriodicTask();
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService", L"TestType", true, L"FaultDomain ^P fd:/dc0"));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));

        plb.ProcessPendingUpdatesPeriodicTask();
        // Conflicts of service FD constraint and primary replica FD constraint
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService2", L"TestType", true, L"(FaultDomain ^ fd:/dc2) && (FaultDomain ^P fd:/dc0)"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 2));

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(0));
        blockList.insert(CreateNodeId(2));
        blockList.insert(CreateNodeId(3));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType2"), std::move(blockList)));
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService3", L"TestType2", true, L"FaultDomain ^P fd:/dc0"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(14u == actionList.size()) << fatal;
        expect(4 == CountIf(actionList, ActionMatch(L"* add primary 0", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"4 add primary *", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"5 add primary *", value))) << fatal;

    }

    void Cases::PlacementWithLimitedTimeTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithLimitedTimeTest");
        PLBConfigScopeChange(PlacementSearchTimeout, TimeSpan, TimeSpan::Zero);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd0", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd0", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd1", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd1", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(6, L"fd1", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(7, L"fd1", L"ud1"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        for (int i = 0; i < 500; ++i)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        }

        fm_->RefreshPLB(Stopwatch::Now());
    }

   void Cases::PlacementWithFaultDomainNonpackDistributionTest()
    {
        // Nonpacking means one replica per sub-domain of root
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithFaultDomainNonpackDistributionTest");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc2/rack0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.ProcessPendingUpdatesPeriodicTask();
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService1", L"TestType", true, L"FDPolicy ~ Nonpacking"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 4));

        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService2", L"TestType", true, L"FDPolicy ~ Nonpacking"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 4));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(6u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add * 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add * 3", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add * 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add * 3", value))) << fatal;
    }

   void Cases::PlacementWithFaultDomainNonpackDistributionTest2()
    {
        // Nonpacking means one replica per sub-domain of root
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithFaultDomainNonpackDistributionTest2");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc2/rack0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        // Test service try to place primary replica in dc0 and have to following the nonpacking policy
        plb.ProcessPendingUpdatesPeriodicTask();
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService", L"TestType", true, L"FaultDomain ^P fd:/dc0 && FDPolicy ~ Nonpacking"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 4));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(3u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 3", value))) << fatal;

    }

    void Cases::PlacementWithFaultDomainViolationTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithFaultDomainViolationTest");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack1"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc0/rack2"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0/rack2"));
        plb.UpdateNode(CreateNodeDescription(4, L"dc0/rack2"));
        plb.UpdateNode(CreateNodeDescription(5, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(6, L"dc2/rack0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"I/1, I/3, I/5, I/6"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
    }

    void Cases::PlacementMissingReplicasWithDeactivatedNodesQuorumBasedDomainTest()
    {
        Trace.WriteInfo("PLBConstraintCheckTestSource", "PlacementMissingReplicasWithDeactivatedNodesQuorumBasedDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerUpgradeDomains, bool, true);
        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(10, L"dc1/r0", L"1"));
        plb.UpdateNode(CreateNodeDescription(40, L"dc1/r1", L"4"));

        plb.UpdateNode(CreateNodeDescription(50, L"dc2/r0", L"5"));
        plb.UpdateNode(CreateNodeDescription(20, L"dc2/r1", L"2"));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(30, L"dc3/r0", L"3",
            L"", Reliability::NodeDeactivationIntent::RemoveData, Reliability::NodeDeactivationStatus::DeactivationComplete));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"Service0", serviceType, true, L"", CreateMetrics(L""), false, 3));
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"Service1", serviceType, true, L"", CreateMetrics(L""), false, 3));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"Service0"), 0, CreateReplicas(L"P/10, S/20"), 1));
        std::vector<bool> isUp = { true, false, false };
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"Service1"), 0, CreateReplicas(L"P/40, SB/20/D, S/50/D", isUp), 2));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(3u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 40|50", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"1 add secondary 10|20|50", value))) << fatal;
    }

    void Cases::PlacementMissingReplicasWithEmptyDomainsQuorumBasedDomainTest()
    {
        Trace.WriteInfo("PLBConstraintCheckTestSource", "PlacementMissingReplicasWithEmptyDomainsQuorumBasedDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerUpgradeDomains, bool, true);
        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> nodeProperties1;
        nodeProperties1.insert(std::make_pair(L"A", L"0"));
        plb.UpdateNode(CreateNodeDescription(10, L"dc1/r0", L"1", std::move(nodeProperties1)));
        std::map<std::wstring, std::wstring> nodeProperties2;
        nodeProperties2.insert(std::make_pair(L"A", L"0"));
        plb.UpdateNode(CreateNodeDescription(20, L"dc1/r1", L"1", std::move(nodeProperties2)));

        std::map<std::wstring, std::wstring> nodeProperties3;
        nodeProperties3.insert(std::make_pair(L"A", L"0"));
        plb.UpdateNode(CreateNodeDescription(30, L"dc2/r0", L"2", std::move(nodeProperties3)));
        std::map<std::wstring, std::wstring> nodeProperties4;
        nodeProperties4.insert(std::make_pair(L"A", L"0"));
        plb.UpdateNode(CreateNodeDescription(40, L"dc2/r1", L"2", std::move(nodeProperties4)));

        std::map<std::wstring, std::wstring> nodeProperties5;
        nodeProperties5.insert(std::make_pair(L"A", L"1"));
        NodeDescription::DomainId fdId70 = Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", L"dc4/r0").Segments;
        plb.UpdateNode(NodeDescription(
            CreateNodeInstance(70, 0),
            true,
            Reliability::NodeDeactivationIntent::RemoveData,
            Reliability::NodeDeactivationStatus::DeactivationComplete,
            std::move(nodeProperties5),
            std::move(fdId70),
            L"4",
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"")));

        std::map<std::wstring, std::wstring> nodeProperties6;
        nodeProperties6.insert(std::make_pair(L"A", L"1"));
        NodeDescription::DomainId fdId80 = Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", L"dc4/r1").Segments;
        plb.UpdateNode(NodeDescription(
            CreateNodeInstance(80, 0),
            true,
            Reliability::NodeDeactivationIntent::RemoveData,
            Reliability::NodeDeactivationStatus::DeactivationComplete,
            std::move(nodeProperties6),
            std::move(fdId80),
            L"4",
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"")));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"Service0", serviceType, true, L"A==0", CreateMetrics(L""), false, 3));
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"Service1", serviceType, true, L"A==1", CreateMetrics(L""), false, 2));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"Service0"), 0, CreateReplicas(L"P/10, S/30"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"Service1"), 0, CreateReplicas(L"P/70"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 20|40", value))) << fatal;
    }

    void Cases::PlacementMissingReplicasWithQuorumBasedFaultDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithQuorumBasedFaultDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PLBConfigScopeChange(UpgradeDomainConstraintPriority, int, 0);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc0/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0/rack1"));

        plb.UpdateNode(CreateNodeDescription(4, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(5, L"dc1/rack0"));

        plb.UpdateNode(CreateNodeDescription(6, L"dc2/rack0"));

        PlacementMissingReplicasWithQuorumBasedDomainHelper(plb, true);
    }

    void Cases::PlacementUpgradeReplicasWithaultDomainViolationTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementUpgradeReplicasWithaultDomainViolationTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc0/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0/rack1"));

        plb.UpdateNode(CreateNodeDescription(4, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(5, L"dc1/rack0"));

        plb.UpdateNode(CreateNodeDescription(6, L"dc2/rack0"));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring serviceNameTarget3 = L"StatefulPackingService3";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceNameTarget3, serviceType, true, L"", CreateMetrics(L""), false, 3));

        // J: add primary on node 6 expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, S/4, SB/6/J"), 1, upgradingFlag_));

        // J: promote secondary on the node 4 add secondary on the node 6 expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(5), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, D/1/J, S/4"), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(3u == actionList.size()) << fatal;

        // we should actually have "add primary 6" - opened bug 8863707
        expect(1 == CountIf(actionList, ActionMatch(L"4 add secondary 6", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"4 void movement on 6", value))) << fatal;

        // we should actually send "void movement on 1" and "add secondary on 6" - opened bug 8863707
        expect(1 == CountIf(actionList, ActionMatch(L"5 add primary 1", value))) << fatal;
    }

    void Cases::PlacementMissingReplicasWithQuorumBasedUpgradeDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementMissingReplicasWithQuorumBasedUpgradeDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerUpgradeDomains, bool, true);
        PLBConfigScopeChange(RelaxConstraintForPlacement, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(2, L"", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(3, L"", L"ud0"));

        plb.UpdateNode(CreateNodeDescription(4, L"", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(5, L"", L"ud1"));

        plb.UpdateNode(CreateNodeDescription(6, L"", L"ud2"));

        PlacementMissingReplicasWithQuorumBasedDomainHelper(plb, false);
    }

    void Cases::PlacementMissingReplicasWithQuorumBasedUpgradeAndFaultDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementMissingReplicasWithQuorumBasedUpgradeAndFaultDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerUpgradeDomains, bool, true);
        PLBConfigScopeChange(RelaxConstraintForPlacement, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc0/rack1", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0/rack1", L"ud0"));

        plb.UpdateNode(CreateNodeDescription(4, L"dc1/rack0", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(5, L"dc1/rack0", L"ud1"));

        plb.UpdateNode(CreateNodeDescription(6, L"dc2/rack0", L"ud2"));

        PlacementMissingReplicasWithQuorumBasedDomainHelper(plb, true);
    }

    void Cases::PlacementMissingReplicasWithQuorumBasedMultiLevelFaultDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementMissingReplicasWithQuorumBasedMultiLevelFaultDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"l0/l1/dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"l0/l1/dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"l0/l1/dc0/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"l0/l1/dc0/rack1"));

        plb.UpdateNode(CreateNodeDescription(4, L"l0/l1/dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(5, L"l0/l1/dc1/rack0"));

        plb.UpdateNode(CreateNodeDescription(6, L"l0/l1/dc2/rack0"));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        // stateFull service
        std::wstring serviceName = L"StatefulPackingService";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceType, true, L"", CreateMetrics(L""), false, 7));
        // replica difference is 3 - we expect to add 2 secondary replicas in the first domain
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0, S/4,S/5, S/6"), 3));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(2u == actionList.size()) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"0 add secondary 1|2|3", value))) << fatal;
    }

    void Cases::PlacementMissingReplicasWithTwoQuorumBasedFaultDomainsTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementMissingReplicasWithTwoQuorumBasedFaultDomainsTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"l0/l1/dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"l0/l1/dc0/rack0"));

        plb.UpdateNode(CreateNodeDescription(2, L"l0/l1/dc1/rack0"));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring serviceName = L"StatefulPackingService";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceType, true, L"", CreateMetrics(L""), false, 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 2));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 2", value))) << fatal;
    }

    void Cases::PlacementUpgradeReplicasWithQuorumBasedFaultDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementUpgradeReplicasWithQuorumBasedFaultDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerUpgradeDomains, bool, true);
        PLBConfigScopeChange(RelaxConstraintForPlacement, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0", L"0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack0", L"0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc0/rack1", L"0"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0/rack1", L"0"));

        plb.UpdateNode(CreateNodeDescription(4, L"dc1/rack0", L"1"));
        plb.UpdateNode(CreateNodeDescription(5, L"dc1/rack0", L"1"));

        plb.UpdateNode(CreateNodeDescription(6, L"dc2/rack0", L"2"));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring serviceNameTarget3 = L"StatefulPackingService3";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceNameTarget3, serviceType, true, L"", CreateMetrics(L""), false, 3));

        // I: add 2 secondary replicas (not in the dc0) expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0/I"), 2, upgradingFlag_));

        // I: add 2 secondary replicas (not in the dc0) expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0/I, D/4"), 2, upgradingFlag_));

        // I: add 2 secondary replicas (not in the dc0) expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0/I, SB/1"), 2, upgradingFlag_));

        // I: swap primary expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0/I, S/4, S/6"), 0, upgradingFlag_));

        // J: add primary on node 6 expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, S/4, SB/6/J"), 1, upgradingFlag_));

        // J: add secondary on the node 6 expected, without promoting to primary
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(5), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, D/1/J, S/4"), 1, upgradingFlag_));

        // J: secondary on target, replicaDiff is 0, promote secondary on target, although it will remain in violation
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(6), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, S/4/J, S/5"), 0, upgradingFlag_));

        // J: secondary on target, replicaDiff is 1, promote secondary on target and add secondary on the node 6 expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(7), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, S/4/J"), 1, upgradingFlag_));

        // K: replicaDiff is 1, promote stand by replica to secondary
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(8), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, SB/4/K, S/6"), 1, upgradingFlag_));

        // K: replicaDiff is 1, don't promote down replica to secondary as it is in dc0, add secondary to the node 6 expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(9), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, D/1/K, S/4"), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(12u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 4|5", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 6", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 4|5", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 6", value))) << fatal;

        // no actions for FT 2 as there is no available solution respecting optimization constraints

        expect(1 == CountIf(actionList, ActionMatch(L"3 swap primary 0 <=> 4|6", value))) << fatal;

        // we should actually have "add primary 6" - opened bug 8863707
        expect(1 == CountIf(actionList, ActionMatch(L"4 add secondary 6", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"4 void movement on 6", value))) << fatal;

        // we should actually send "void movement on 1" and "add secondary on 6" - opened bug 8863707
        expect(1 == CountIf(actionList, ActionMatch(L"5 add primary 1", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"6 swap primary 0 <=> 4", value))) << fatal;

        // no adding replica for FT 7 as there is no available solution respecting optimization constraints
        expect(1 == CountIf(actionList, ActionMatch(L"7 swap primary 0 <=> 4", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"8 add secondary 4", value))) << fatal;

        // no adding replica for FT 9 as there is no available solution respecting optimization constraints
        expect(1 == CountIf(actionList, ActionMatch(L"9 void movement on 1", value))) << fatal;
    }

    void Cases::PlacementUpgradeSingletonWithQuorumBasedFaultDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementUpgradeSingletonWithQuorumBasedFaultDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerUpgradeDomains, bool, true);
        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0", L"0"));

        plb.UpdateNode(CreateNodeDescription(1, L"dc1/rack0", L"1"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack1", L"1"));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring serviceNameTarget1 = L"StatefulPackingService1";
        plb.UpdateService(CreateServiceDescription(serviceNameTarget1, serviceType, true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 1, false));

        // I: add replacement secondary replicas (not in the dc1 and not in ud1) expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceNameTarget1), 0, CreateReplicas(L"P/2/DLI"), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 0", value))) << fatal;
    }

    void Cases::PlacementUpgradeSingletonWithQuorumBasedFaultDomainWithSATest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementUpgradeSingletonWithQuorumBasedFaultDomainWithSATest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerUpgradeDomains, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0", L"0"));

        plb.UpdateNode(CreateNodeDescription(1, L"dc1/rack0", L"1"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack1", L"1"));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring serviceNameTarget1 = L"StatefulPackingService1";
        plb.UpdateService(CreateServiceDescription(serviceNameTarget1, serviceType, true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 1, false));

        // I: add replacement secondary replicas (not in the dc1 and not in ud1) expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceNameTarget1), 0, CreateReplicas(L"P/2/DLI"), 1, upgradingFlag_));

        // adding regular replicas on the node 0 in order to make unbalanced cluster state
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceNameTarget1), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(serviceNameTarget1), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(serviceNameTarget1), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(serviceNameTarget1), 0, CreateReplicas(L"P/0"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 0", value))) << fatal;
    }

    void Cases::PlacementUpgradeReplicasWithQuorumBasedFaultDomainNoOptimizationTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementUpgradeReplicasWithQuorumBasedFaultDomainNoOptimizationTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc0/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0/rack1"));

        plb.UpdateNode(CreateNodeDescription(4, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(5, L"dc1/rack0"));

        plb.UpdateNode(CreateNodeDescription(6, L"dc2/rack0"));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring serviceNameTarget3 = L"StatefulPackingService3";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceNameTarget3, serviceType, true, L"", CreateMetrics(L""), false, 3));

        // I: add 2 secondary replicas (not in the dc0) expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0/I, SB/1"), 2, upgradingFlag_));

        // J: secondary on target, replicaDiff is 1, promote secondary on target and add secondary on the node 6 expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(7), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, S/4/J"), 1, upgradingFlag_));

        // K: replicaDiff is 1, don't promote down replica to secondary as it is in dc0, add secondary to the node 6 expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(9), std::wstring(serviceNameTarget3), 0, CreateReplicas(L"P/0, D/1/K, S/4"), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(6u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add secondary 4|5", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add secondary 6", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"7 add secondary 6", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"7 swap primary 0 <=> 4", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"9 add secondary 6", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"9 void movement on 1", value))) << fatal;
    }

    void Cases::PlacementDropExtraReplicasWithQuorumBasedFaultDomainNoTreesTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementDropExtraReplicasWithQuorumBasedFaultDomainNoTreesTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerUpgradeDomains, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Every node in its own upgrade and fault domain
        for (int nodeId = 0; nodeId < 4; ++nodeId)
        {
            plb.UpdateNode(CreateNodeDescription(nodeId));
        }

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring serviceName = L"StatefulService";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceType, true, L"", CreateMetrics(L""), false, 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3"), -1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 1|2|3", value))) << fatal;
    }

    void Cases::PlacementDropExtraReplicasWithQuorumBasedFaultDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementDropExtraReplicasWithQuorumBasedFaultDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc0/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0/rack1"));

        plb.UpdateNode(CreateNodeDescription(4, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(5, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(6, L"dc1/rack0"));

        plb.UpdateNode(CreateNodeDescription(7, L"dc2/rack0"));
        plb.UpdateNode(CreateNodeDescription(8, L"dc2/rack0"));

        plb.UpdateNode(CreateNodeDescription(9, L"dc3/rack0"));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring serviceName6_5 = L"StatefulPackingService6_5";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName6_5, serviceType, true, L"", CreateMetrics(L""), false, 5));
        // Reducing the target replica count from 6 to 5 - quorum goes from 4 to 3
        // dropping extra replica from the overloaded domain is expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceName6_5), 0, CreateReplicas(L"P/0,S/1,S/2, S/4,S/5, S/7"), -1));

        std::wstring serviceName7_5 = L"StatefulPackingService7_5";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName7_5, serviceType, true, L"", CreateMetrics(L""), false, 5));
        // Reducing the target replica count from 7 to 5 - quorum goes from 4 to 3
        // dropping extra replica from the overloaded domain is expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(serviceName7_5), 0, CreateReplicas(L"P/0,S/1,S/2, S/4,S/5,S/6, S/7"), -2));

        std::wstring serviceName4 = L"StatefulPackingService4";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName4, serviceType, true, L"", CreateMetrics(L""), false, 4));
        // Dropping extra replica should prioritize dropping shouldDisappear replicas even if they are from the underloaded domain
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(serviceName4), 0, CreateReplicas(L"P/0,S/1, S/4,S/5, S/7/V"), -1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(4u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 1|2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop secondary 1|2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop secondary 4|5|6", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 drop secondary 7", value))) << fatal;
    }

    void Cases::PlacementDropExtraReplicasOfServiceOnEveryNodeWithQuorumBasedFaultDomainTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementDropExtraReplicasOfServiceOnEveryNodeWithQuorumBasedFaultDomainTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        // domains: 0, 1, 2
        // nodes:   4, 1, 1
        int nodeId = 0;
        for (; nodeId < 4; ++nodeId)
        {
            std::map<std::wstring, std::wstring> nodeProperties0;
            nodeProperties0.insert(std::make_pair(L"A", L"0"));
            plb.UpdateNode(CreateNodeDescription(nodeId, L"dc0/rack0", L"0", std::move(nodeProperties0)));
        }

        std::map<std::wstring, std::wstring> nodeProperties0;
        nodeProperties0.insert(std::make_pair(L"A", L"0"));
        plb.UpdateNode(CreateNodeDescription(nodeId++, L"dc1/rack0", L"1", std::move(nodeProperties0)));

        std::map<std::wstring, std::wstring> nodeProperties1;
        nodeProperties1.insert(std::make_pair(L"A", L"1"));
        plb.UpdateNode(CreateNodeDescription(nodeId++, L"dc2/rack0", L"2", std::move(nodeProperties1)));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        // stateless on every node, no placement constraints
        std::wstring serviceNameNoPlacementConstraint = L"StatelessNoPlacementConstraint";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(
            serviceNameNoPlacementConstraint, serviceType, false, L"", CreateMetrics(L""), true, INT_MAX));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceNameNoPlacementConstraint), 0, CreateReplicas(L"I/0,I/1,I/2,I/3, I/4, I/5"), INT_MAX));

        // stateless on every node, one node block-listed by placement constraints
        std::wstring serviceNamePlacementConstraint = L"StatelessPlacementConstraint";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(
            serviceNamePlacementConstraint, serviceType, false, L"A==0", CreateMetrics(L""), true, INT_MAX));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(serviceNamePlacementConstraint), 0, CreateReplicas(L"I/0,I/1,I/2,I/3, I/4, I/5"), INT_MAX));

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(3));
        std::wstring serviceTypeBlocklisted = L"TestTypeBlocklisted";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeBlocklisted), std::set<NodeId>(blockList)));

        // stateless on every node, one node block-listed by service type
        std::wstring serviceNameServiceType = L"StatelessServiceType";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(
            serviceNameServiceType, serviceTypeBlocklisted, false, L"", CreateMetrics(L""), true, INT_MAX));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(serviceNameServiceType), 0, CreateReplicas(L"I/0,I/1,I/2,I/3, I/4, I/5"), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop instance 5", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 drop instance 3", value))) << fatal;
    }

    void Cases::PlacementSmallServicesWithQuorumBasedFaultDomainsTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementSmallServicesWithQuorumBasedFaultDomainsTest");
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"l0/l1/dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"l0/l1/dc0/rack0"));

        plb.UpdateNode(CreateNodeDescription(2, L"l0/l1/dc1/rack0"));

        plb.UpdateNode(CreateNodeDescription(3, L"l0/l1/dc2/rack0"));

        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring statefulServiceName1 = L"Stateful1";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(statefulServiceName1, serviceType, true, L"", CreateMetrics(L""), false, 1));
        // replica difference is 1 - we expect to add 1 primary replica anywhere
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(statefulServiceName1), 0, CreateReplicas(L""), 1));

        std::wstring statefulServiceName2 = L"Stateful2";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(statefulServiceName2, serviceType, true, L"", CreateMetrics(L""), false, 2));
        // replica difference is 2 - we expect to add 1 primary and 1 secondary replica anywhere
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(statefulServiceName2), 0, CreateReplicas(L""), 2));
        // replica difference is 1 - we expect to add 1 secondary replica into the domain 1 or 2
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(statefulServiceName2), 0, CreateReplicas(L"P/0"), 1));

        std::wstring statelessServiceName1 = L"Stateless1";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(statelessServiceName1, serviceType, false, L"", CreateMetrics(L""), false, 1));
        // replica difference is 1 - we expect to add 1 secondary replica anywhere
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(statelessServiceName1), 0, CreateReplicas(L""), 1));

        std::wstring statelessServiceName2 = L"Stateless2";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(statelessServiceName2, serviceType, false, L"", CreateMetrics(L""), false, 2));
        // replica difference is 2 - we expect to add 2 secondary replica anywhere
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(statelessServiceName2), 0, CreateReplicas(L""), 2));
        // replica difference is 1 - we expect to add 1 secondary replica into the domain 1 or 2
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(statelessServiceName2), 0, CreateReplicas(L"I/0"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary *", value))) << fatal;

        expect(2 == CountIf(actionList, ActionMatch(L"1 add * *", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add secondary 2|3", value))) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"3 add instance *", value))) << fatal;

        expect(2 == CountIf(actionList, ActionMatch(L"4 add instance *", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"5 add instance 2|3", value))) << fatal;
    }

    void Cases::PlacementWithAffinityViolationTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithAffinityViolationTest");
        PLBConfigScopeChange(AffinityConstraintPriority, int, 1);

        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(ServiceMetric::PrimaryCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::ReplicaCountName, 1.0));
        globalWeights.insert(std::make_pair(ServiceMetric::CountName, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>(blockList)));
        wchar_t metricStr[] = L"PrimaryCount/0.0/0/0,ReplicaCount/0.0/0/0,Count/0.0/0/0";
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(metricStr)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(metricStr)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;

    }

    void Cases::PlacementWithCapacityViolationTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithCapacityViolationTest");
        PLBConfigScopeChange(CapacityConstraintPriority, int, 1);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/4000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/6000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/6000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"MyMetric/4000"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(5, L"MyMetric/4000"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/5000/5000")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/5000/5000")));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true, CreateMetrics(L"MyMetric/1.0/5000/5000")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithCapacityViolationNewPartitionTest()
    {
        std::wstring testName = L"PlacementWithCapacityViolationNewPartitionTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(CapacityConstraintPriority, int, 1);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/10"));

        std::wstring testType = wformatString("{0}Type", testName);
        std::wstring service1Name = wformatString("{0}_Service1", testName);
        std::wstring service2Name = wformatString("{0}_Service2", testName);

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(service1Name, testType, true, CreateMetrics(L"MyMetric/1.0/20/20")));
        plb.UpdateService(CreateServiceDescription(service2Name, testType, true, CreateMetrics(L"MyMetric/1.0/5/5")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(service1Name), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(service2Name), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(service2Name), 0, CreateReplicas(L"S/0"), -1));

        fm_->RefreshPLB(Stopwatch::Now());

        // Node 0 is already over capacity, but that should not stop us from adding to Node1.
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add primary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 drop secondary 0", value))) << fatal;
    }


    void Cases::PlacementWithDirectionalAffinityAndBlockList()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithDirectionalAffinityAndBlockList");
        // Relax affinity so that FailoverUnit(1) secondary can be placed
        PLBConfigScopeChange(AffinityConstraintPriority, int, 1);
        // Enable moving parent replicas so that parent FailoverUnit(0) can move secondary replica with child
        PLBConfigScopeChange(MoveParentToFixAffinityViolation, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(2));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ParentType"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ChildType"), std::set<NodeId>(blockList)));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"ParentType", true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"ChildType", true, L"TestService1", std::vector<ServiceMetric>()));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 3", value))) << fatal;

        // Do refresh a second time to trigger constraint check
        fm_->Clear();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 1, CreateReplicas(L"P/0, S/1, S/3"), 0));
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"0 move secondary 2=>3", value))) << fatal;
    }

    void Cases::PlacementWithExistingReplicaMoveTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMoveTest: move existing replica for placement");
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 0.5);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Create 5 nodes with capaticy 10
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/10"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/2/2")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/9/9")));

        // Each node has two replica and load of 4, both replica need to be moved out to place the big replica of load 9
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1, S/0, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/4, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0 == actionList.size()) << fatal;

        // Refresh again and the scheduler action should be CreationWithMove
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"4 add primary *", value))) << fatal;

    }

    void Cases::PlacementWithExistingReplicaMovementWithLimitedMaxPercentageToMoveTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMovementWithLimitedMaxPercentageToMoveTest");
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 0.1);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Create 5 nodes with capaticy 10
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/10"));
        }
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/2/2")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/9/9")));

        // Each node has two replica and load of 4, both replica need to be moved out to place the big replica of load 9
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1, S/0, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/4, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"NewReplicaPlacement");
        expect(0 == actionList.size()) << fatal;

        // Refresh again and the scheduler action should be CreationWithMove....
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"NewReplicaPlacementWithMove");
        expect(0 == actionList.size()) << fatal;


        PLBConfigScopeModify(MaxPercentageToMoveForPlacement, 1.0);
        fm_->RefreshPLB(Stopwatch::Now());
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"NewReplicaPlacementWithMove");
        expect(0 != actionList.size()) << fatal;

    }

    void Cases::PlacementWithExistingReplicaMoveThrottleTestNegative()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMoveThrottleTestNegative");
        // Throttle on 1 action based on absolute placement movement throttle threshold.
        PLBConfigScopeChange(GlobalMovementThrottleThresholdForPlacement, unsigned int, 1);
        PLBConfigScopeChange(GlobalMovementThrottleThresholdPercentageForPlacement, double , 0.0);

        PlacementWithExistingReplicaMoveThrottleTestHelper(false);
    }

    void Cases::PlacementWithExistingReplicaMoveThrottleTestPositive()
    {
        // Test case: Placement with move cannot be execute because of absolute threshold
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMoveThrottleTestPositive");
        // 2 replicas can be moved - enough for placement
        PLBConfigScopeChange(GlobalMovementThrottleThresholdForPlacement, unsigned int, 2);
        PLBConfigScopeChange(GlobalMovementThrottleThresholdPercentageForPlacement, double, 0.0);

        PlacementWithExistingReplicaMoveThrottleTestHelper(true);
    }


    void Cases::PlacementWithExistingReplicaMovePercentageThrottleTestNegative()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMovePercentageThrottleTest");
        // Throttle on 1 action based on global movement percentage throttle threshold (10% of 10 replicas).
        PLBConfigScopeChange(GlobalMovementThrottleThresholdForPlacement, unsigned int, 0);
        PLBConfigScopeChange(GlobalMovementThrottleThresholdPercentageForPlacement, double, 0.1);

        PlacementWithExistingReplicaMoveThrottleTestHelper(false);
    }

    void Cases::PlacementWithExistingReplicaMovePercentageThrottleTestPositive()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMovePercentageThrottleTest");
        // 20% of replicas (2) can be moved - enough to execute placement with move
        PLBConfigScopeChange(GlobalMovementThrottleThresholdForPlacement, unsigned int, 0);
        PLBConfigScopeChange(GlobalMovementThrottleThresholdPercentageForPlacement, double, 0.2);

        PlacementWithExistingReplicaMoveThrottleTestHelper(true);
    }

    void Cases::PlacementWithExistingReplicaMoveGlobalThrottleTestNegative()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMoveGlobalThrottleTestNegative");
        // Throttle on 1 action based on absolute placement movement throttle threshold.
        PLBConfigScopeChange(GlobalMovementThrottleThreshold, unsigned int, 1);
        PLBConfigScopeChange(GlobalMovementThrottleThresholdPercentage, double, 0.0);

        PlacementWithExistingReplicaMoveThrottleTestHelper(false);
    }

    void Cases::PlacementWithExistingReplicaMoveGlobalThrottleTestPositive()
    {
        // Test case: Placement with move cannot be execute because of absolute threshold
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMoveGlobalThrottleTestPositive");
        // 2 replicas can be moved - enough for placement
        PLBConfigScopeChange(GlobalMovementThrottleThreshold, unsigned int, 2);
        PLBConfigScopeChange(GlobalMovementThrottleThresholdPercentage, double, 0.0);

        PlacementWithExistingReplicaMoveThrottleTestHelper(true);
    }


    void Cases::PlacementWithExistingReplicaMovePercentageGlobalThrottleTestNegative()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMovePercentageGlobalThrottleTestNegative");
        // Throttle on 1 action based on global movement percentage throttle threshold (10% of 10 replicas).
        PLBConfigScopeChange(GlobalMovementThrottleThreshold, unsigned int, 0);
        PLBConfigScopeChange(GlobalMovementThrottleThresholdPercentage, double, 0.1);

        PlacementWithExistingReplicaMoveThrottleTestHelper(false);
    }

    void Cases::PlacementWithExistingReplicaMovePercentageGlobalThrottleTestPositive()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMovePercentageGlobalThrottleTestPositive");
        // 20% of replicas (2) can be moved - enough to execute placement with move
        PLBConfigScopeChange(GlobalMovementThrottleThreshold, unsigned int, 0);
        PLBConfigScopeChange(GlobalMovementThrottleThresholdPercentage, double, 0.2);

        PlacementWithExistingReplicaMoveThrottleTestHelper(true);
    }
    void Cases::PlacementAndBalancingWithExistingReplicaMoveThrottleTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementAndBalancingWithExistingReplicaMoveThrottleTest");
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 0.5);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);
        PLBConfigScopeChange(GlobalMovementThrottleThreshold, unsigned int, 1);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Create 7 nodes with capaticy 10
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/10"));
        }

        std::wstring appName1 = L"SampleApplication";
        plb.UpdateApplication(ApplicationDescription(std::wstring(appName1),
            std::map<std::wstring,
            ApplicationCapacitiesDescription>(),
            10));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType2"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/2/2")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/9/9")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestType2", appName1, true, CreateMetrics(L"MyMetric2/1.0/9/9")));

        // Each node has two replica and load of 4, both replica need to be moved out to place the big replica of load 9
        fm_->FuMap.insert(std::make_pair(CreateGuid(0),
            FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(1),
            FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/4"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(2),
            FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1, S/0, S/2, S/3"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(3),
            FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/4, S/3"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(4),
            FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(5),
            FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0,S/1,S/2"), 0)));
        fm_->FuMap.insert(std::make_pair(CreateGuid(6),
            FailoverUnitDescription(CreateGuid(6), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/0,S/1,S/2"), 0)));

        fm_->UpdatePlb();
        StopwatchTime now = Stopwatch::Now();
        now += PLBConfig::GetConfig().MinLoadBalancingInterval + PLBConfig::GetConfig().BalancingDelayAfterNewNode;
        fm_->RefreshPLB(now);
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() > 0) << fatal;

        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Refresh again and the scheduler action should be Creation, since CWM is throttled....
        now += PLBConfig::GetConfig().MinPlacementInterval;
        now = std::max(now, Stopwatch::Now());
        fm_->RefreshPLB(now);
        actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"NewReplicaPlacement");
        expect(0 == actionList.size()) << fatal;
    }

    void Cases::PlacementWithExistingReplicaMoveMultiNewReplicasTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMoveMultiNewReplicasTest: move existing replica for placement");
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 0.5);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Create 5 nodes with capaticy 10
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/20"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/1/1")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/19/19")));

        // Each node has two replica and load of 4, both replica need to be moved out to place the big replica of load 9
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1, S/0, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/4, S/3"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0 == actionList.size()) << fatal;

        // Refresh again and the scheduler action should be CreationWithMove
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"4 add primary *", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"5 add primary *", value))) << fatal;

    }

    void Cases::PlacementWithExistingReplicaMoveNonSolutionTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithExistingReplicaMoveNonSolutionTest: TargetReplicaSet size greater than the number of nodes");
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 0.5);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Create 5 nodes with capaticy 10
        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/100"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/1/1")));

        for (int i = 0; i < 20; i++)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 1));
        }

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0 == actionList.size()) << fatal;

        // Refresh again and the scheduler action should be CreationWithMove
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(0 == actionList.size()) << fatal;

    }

    void Cases::PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationTest()
    {
        std::wstring testName = L"PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);

        std::wstring defragMetric = L"MyMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);
        PLBConfig::KeyDoubleValueMap balancingThresholds;
        balancingThresholds.insert(std::make_pair(defragMetric, 1));
        PLBConfigScopeChange(MetricBalancingThresholds, PLBConfig::KeyDoubleValueMap, balancingThresholds);

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(i, L"dc0/r0", wformatString("{0}/100", defragMetric)));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName;
        for (int i = 0; i < 5; i++)
        {
            serviceName = wformatString("{0}{1}", testName, index);
            plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/10/10", defragMetric))));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
        }

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/60/60", defragMetric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));

        for (int i = 1; i < 5; i++)
        {
            serviceName = wformatString("{0}{1}", testName, index);
            plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/10/10", defragMetric))));
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
        }

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/95/95", defragMetric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L""), 1));

        // Node0 is over capacity - 5 replicas with load 10 and 1 replica with load 60
        // Other 4 nodes contain 1 replica each, load 10.
        // New service with load 95 should be successfully created on one of the last 4 nodes.
        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        fm_->Clear();
        fm_->RefreshPLB(now);
        actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"10 add primary *", value))) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"10 add primary 0", value))) << fatal;
    }

    void Cases::PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationAndNoChainViolationsTest()
    {
        std::wstring testName = L"PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationAndNoChainViolationsTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(PreventTransientOvercommit, bool, true);

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);

        std::wstring defragMetric = L"MyMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);
        PLBConfig::KeyDoubleValueMap balancingThresholds;
        balancingThresholds.insert(std::make_pair(defragMetric, 1));
        PLBConfigScopeChange(MetricBalancingThresholds, PLBConfig::KeyDoubleValueMap, balancingThresholds);

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(i, L"dc0/r0", wformatString("{0}/100", defragMetric)));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName;
        for (int i = 0; i < 5; i++)
        {
            serviceName = wformatString("{0}{1}", testName, index);
            plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/10/10", defragMetric))));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
        }

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/60/60", defragMetric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));

        for (int i = 1; i < 5; i++)
        {
            serviceName = wformatString("{0}{1}", testName, index);
            plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/10/10", defragMetric))));
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
        }

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/95/95", defragMetric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L""), 1));

        // Node0 is over capacity - 5 replicas with load 10 and 1 replica with load 60
        // Other 4 nodes contain 1 replica each, load 10.
        // New service with load 95 should NOT be successfully created as we prevented intemediate overcommits.
        // As constraint check is disabled, although node 0 is over capacity it should not be fixed in this phase.
        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        fm_->Clear();
        fm_->RefreshPLB(now);
        actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithNoneRoleReplicasTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithNoneRoleReplicasTest: there is down but not dropped replica");

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/r0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/r0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc0/r1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc0/r1"));
        plb.UpdateNode(CreateNodeDescription(4, L"dc0/r2"));
        plb.UpdateNode(CreateNodeDescription(5, L"dc0/r2"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"N/0, P/2, S/4"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;

    }

    void Cases::PlacementWithDynamicPlacementConstraintTest1()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithDynamicPlacementConstraintTest1");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack1"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc2/rack0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        // Start with a impossible placement constraint
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService", L"TestType", true, L"FaultDomain ^ fd:/dc1000"));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // check if any is placed for an impossible placement constraint
        expect(0u == actionList.size()) << fatal;

        // Update to DC0
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService", L"TestType", true, L"FaultDomain ^ fd:/dc0"));

        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        // 4 primary should be placed on node 0 (DC0)
        expect(4u == actionList.size()) << fatal;
        expect(4 == CountIf(actionList, ActionMatch(L"* add primary 0", value))) << fatal;

        fm_->Clear();
        // Update it back to impossible placement constraint
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService", L"TestType", true, L"FaultDomain ^ fd:/dc1000"));
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        // Update to DC1, both primary and secondary can be placed
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService", L"TestType", true, L"FaultDomain ^ fd:/dc1"));
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithDynamicNodePropertyTest1()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithDynamicNodePropertyTest1");
        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 50);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        std::map<std::wstring, std::wstring> nodeProperties;
        nodeProperties[L"foo"] = L"a";
        nodeProperties[L"bar"] = L"b";
        // intial node has property foo == a
        plb.UpdateNode(NodeDescription(CreateNodeInstance(0, 0), true, Reliability::NodeDeactivationIntent::Enum::None, Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(nodeProperties), NodeDescription::DomainId(), std::wstring(), std::map<std::wstring, unsigned int>(), std::map<std::wstring, unsigned int>()));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        fm_->RefreshPLB(Stopwatch::Now());
        // service require foo == c
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService", L"TestType", true, L"foo ^ c"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // no replica can be placed because foo == c is not satisfied
        expect(0u == actionList.size()) << fatal;

        // change node property to foo == c
        nodeProperties[L"foo"] = L"c";
        plb.UpdateNode(NodeDescription(CreateNodeInstance(0, 1), true, Reliability::NodeDeactivationIntent::Enum::None, Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(nodeProperties), NodeDescription::DomainId(), std::wstring(), std::map<std::wstring, unsigned int>(), std::map<std::wstring, unsigned int>()));
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        // one replica is placed
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 0", value))) << fatal;
    }

    void Cases::PlacementWithDynamicBlockListTest1()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithDynamicBlockListTest1");
        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0));


        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(0));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::move(blockList)));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        //replica cannot be placed because of block list
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        // clearn block list dynanmically
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        fm_->RefreshPLB(Stopwatch::Now());

        // replica now can be placed
        std::vector<std::wstring> actionList2 = GetActionListString(fm_->MoveActions);
        expect(2u == actionList2.size()) << fatal;
        expect(2 == CountIf(actionList2, ActionMatch(L"* add * 0", value))) << fatal;
    }

    void Cases::DroppingWithFaultDomainConstraint()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "DroppingWithFaultDomainConstraint");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack1"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack0"));
        plb.UpdateNode(CreateNodeDescription(3, L"dc2/rack0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0,S/0,S/1,S/2,S/3"), -1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // There has to be exactly one drop from node 0
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"* drop instance 0", value))) << fatal;
    }

    void Cases::DroppingWithFaultAndUpgradeDomainConstraint()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "DroppingWithFaultDomainConstraint");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"rack0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"rack1", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(2, L"rack2", L"ud2"));
        plb.UpdateNode(CreateNodeDescription(3, L"rack3", L"ud0"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0,S/1,S/2,S/3"), -1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // There must be exactly one drop from node 0 or node 3
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 0|3", value))) << fatal;
    }

    void Cases::DroppingWithMultipleConstraints()
    {
        std::wstring testName = L"DroppingWithFaultDomainAndAffinityConstraints";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        // FaultDomain is soft constraint, while affinity is hard
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 1);
        PLBConfigScopeChange(AffinityConstraintPriority, int, 0);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"fd:/dc0"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd:/dc0"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd:/dc1"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd:/dc1"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd:/dc2"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd:/dc2"));

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(wformatString("{0}_ParentService", testName), std::wstring(serviceTypeName), true));

        // There are 5 replicas, and one extra replica. FD constraint will not allow us to drop from node 4.
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), wformatString("{0}_ParentService", testName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3,S/4"), -1));

        plb.UpdateService(CreateServiceDescriptionWithAffinity(
            wformatString("{0}_ChildService", testName), std::wstring(serviceTypeName), true, wformatString("{0}_ParentService", testName)));

        // Child service has 4 replicas, nothing to drop. The only non-affinitized replica of the parent is on node 4
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), wformatString("{0}_ChildService", testName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // FD constraint will allow drops only from nodes 0 - 3. Affinity constraint will allow only from node 4.
        // After failure, searcher should attempt only with hard constraints (affinity) and drop from node 4.
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 4", value))) << fatal;
    }

    void Cases::DroppingWithMultiPartitionedAffinity()
    {
        std::wstring testName = L"DroppingWithMultiPartitionedAffinity";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(AffinityConstraintPriority, int, 0);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(wformatString("{0}_ParentService", testName), std::wstring(serviceTypeName), true));

        // There are 3 replicas, and one extra replica.
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), wformatString("{0}_ParentService", testName), 0, CreateReplicas(L"P/0,S/1,S/2"), -1));

        plb.UpdateService(CreateServiceDescriptionWithAffinity(
            wformatString("{0}_ChildService", testName), std::wstring(serviceTypeName), true, wformatString("{0}_ParentService", testName)));

        // Child partitions have 1 replica each. Only parent replica that can be dropped is from node 2.
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), wformatString("{0}_ChildService", testName), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), wformatString("{0}_ChildService", testName), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), wformatString("{0}_ChildService", testName), 0, CreateReplicas(L"P/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 2", value))) << fatal;
    }

    void Cases::DroppingWithMoveInProgressAndNodeBlocklistConstraint()
    {
        std::wstring testName = L"DroppingWithMoveInProgressAndNodeBlocklistConstraint";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::set<NodeId> blockList;
        for (int i = 0; i < 9; i++)
        {
            if (i % 3 == 0)
            {
                blockList.insert(CreateNodeId(i));
            }
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::move(blockList)));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0/V,S/1,S/2"), -1));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/3,S/4/V,S/5"), -1));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/6/V,S/7/V,S/8"), -1));

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        // Replicas from blocklisted nodes could be chosen for drop
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop instance 4", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 drop instance 6", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 0", value))) << fatal;
    }

    void Cases::DroppingWithMoveInProgressAndPlacementConstraint()
    {
        std::wstring testName = L"DroppingWithMoveInProgressAndPlacementConstraint";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 9; i++)
        {
            std::map<std::wstring, std::wstring> nodeProperties;
            if (i % 3 == 0)
            {
                nodeProperties.insert(std::make_pair(L"A", L"0"));
                plb.UpdateNode(CreateNodeDescription(i, L"", L"", std::move(nodeProperties)));
            }
            else
            {
                nodeProperties.insert(std::make_pair(L"B", L"0"));
                plb.UpdateNode(CreateNodeDescription(i, L"", L"", std::move(nodeProperties)));
            }
        }

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        plb.ProcessPendingUpdatesPeriodicTask();

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceTypeName, false, L"B==0"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0/V,S/1,S/2"), -1));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceTypeName, false, L"B==0"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/3,S/4/V,S/5"), -1));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceTypeName, false, L"B==0"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/6/V,S/7/V,S/8"), -1));

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        // PLB should drop replicas without creating new violations
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop instance 4", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 drop instance 6", value))) << fatal;
    }

    void Cases::MultipleDropsWithMoveInProgressAndPlacementConstraint()
    {
        std::wstring testName = L"MultipleDropsWithMoveInProgressAndPlacementConstraint";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Nodes 0, 1 and 2 have placement property A == 0
        // Nodes 3 and 4 have property A == 1
        for (int i = 0; i < 5; i++)
        {
            std::map<std::wstring, std::wstring> nodeProperties;
            if (i <= 2)
            {
                nodeProperties.insert(std::make_pair(L"A", L"0"));
                plb.UpdateNode(CreateNodeDescription(i, L"", L"", std::move(nodeProperties)));
            }
            else
            {
                nodeProperties.insert(std::make_pair(L"A", L"1"));
                plb.UpdateNode(CreateNodeDescription(i, L"", L"", std::move(nodeProperties)));
            }
        }

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Service will have placement constraint set to "A==1"
        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceTypeName, false, L"A==1"));

        // Instances on nodes 0, 1 and 2 are violating placement constraints.
        // Instance on node 2 is MoveInProgress at the same time
        // Replica diff is -2: We should drop from node 2 (V flag and placement constraint), and one from nodes 0 or 1
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0,S/1,S/2/V,S/3,S/4"), -2));

        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 0|1", value))) << fatal;
    }

    void Cases::MultipleDropsWithMoveInProgressAndPlacementConstraintWithDomains()
    {
        std::wstring testName = L"MultipleDropsWithMoveInProgressAndPlacementConstraintWithDomains";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Nodes 0, 1 and 2 have placement property A == 0
        // Nodes 3 and 4 have property A == 1
        for (int i = 0; i < 5; i++)
        {
            std::map<std::wstring, std::wstring> nodeProperties;
            if (i <= 2)
            {
                nodeProperties.insert(std::make_pair(L"A", L"0"));
            }
            else
            {
                nodeProperties.insert(std::make_pair(L"A", L"1"));
            }

            plb.UpdateNode(CreateNodeDescription(i, wformatString("dc0/r{0}", i), wformatString("dc0/r{0}", i % 2), std::move(nodeProperties)));
        }

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Service will have placement constraint set to "A==1"
        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceTypeName, false, L"A==1"));

        // Instances on nodes 0, 1 and 2 are violating placement constraints.
        // Instance on node 2 is MoveInProgress at the same time
        // Replica diff is -2: We should drop from node 2 (V flag and placement constraint), and one from nodes 0 or 1
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0,S/1,S/2/V,S/3,S/4"), -2));

        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 0|1", value))) << fatal;
    }

    void Cases::DroppingWithMoveInProgressAndFaultDomainAndReplicaExclusionConstraint()
    {
        std::wstring testName = L"DroppingWithMoveInProgressAndFaultDomainAndReplicaExclusionConstraint";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"dc0/rack0"));
        plb.UpdateNode(CreateNodeDescription(1, L"dc0/rack1"));
        plb.UpdateNode(CreateNodeDescription(2, L"dc1/rack0"));

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0,S/0/V,S/1,S/2"), -1));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0,S/0,S/1/V,S/2"), -1));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0,S/0/V,S/1/V,S/2"), -1));

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        // As by design dropping replicas should aim not to create new violations, partition 1 can drop replica on node 1
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"0|2 drop instance 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop instance 1", value))) << fatal;
    }

    void Cases::DroppingWithMoveInProgressAndFaultAndUpgradeDomainConstraint()
    {
        std::wstring testName = L"DroppingWithMoveInProgressAndFaultAndUpgradeDomainConstraint";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"rack0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"rack1", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(2, L"rack2", L"ud2"));
        plb.UpdateNode(CreateNodeDescription(3, L"rack3", L"ud0"));

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0,S/1,S/2,S/3/V"), -1));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0/V,S/1,S/2,S/3"), -1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 3", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop instance 0", value))) << fatal;
    }

    void Cases::DroppingWithMoveInProgressReplicaInParentServiceAndAffinityConstraints()
    {
        std::wstring testName = L"DroppingWithMoveInProgressReplicaInParentServiceAndAffinityConstraints";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        // FaultDomain is soft constraint, while affinity is hard
        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(CreateNodeDescription(3));
        plb.UpdateNode(CreateNodeDescription(4));

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        int index = 0;
        std::wstring parentServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(parentServiceName, std::wstring(serviceTypeName), true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(parentServiceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3/V"), -1));
        std::wstring childServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithAffinity(childServiceName, std::wstring(serviceTypeName), true, parentServiceName));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), wformatString(childServiceName), 0, CreateReplicas(L"P/0,S/2"), 0));

        // PLB should prefer to drop MoveInProgress parent replica on node 3, rather than secondary parent replica on node 1
        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 3", value))) << fatal;
    }

    void Cases::DroppingWithMoveInProgressReplicaInChildServiceAndAffinityConstraints()
    {
        std::wstring testName = L"DroppingWithMoveInProgressReplicaInChildServiceAndAffinityConstraints";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        // FaultDomain is soft constraint, while affinity is hard
        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(CreateNodeDescription(3));
        plb.UpdateNode(CreateNodeDescription(4));

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        int index = 0;
        std::wstring parentServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(parentServiceName, std::wstring(serviceTypeName), true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(parentServiceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3,S/4"), -1));
        std::wstring childServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithAffinity(childServiceName, std::wstring(serviceTypeName), true, parentServiceName));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), wformatString(childServiceName), 0, CreateReplicas(L"P/0,S/1,S/2/V,S/4/B"), 0));

        // PLB should prefer to drop replica on node 3.
        // It should not drop parent service replica where child service replica is in MoveInProgress or InBuild.
        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop secondary 3", value))) << fatal;
    }

    void Cases::DroppingWithMoveInProgressAndUpgradeAndFaultDomainAndAffinityTest()
    {
        std::wstring testName = L"DroppingWithMoveInProgressAndUpgradeAndFaultDomainAndAffinityTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(0, L"fd/0", L"0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(1, L"fd/1", L"1", L""));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(2, L"fd/0", L"2", L""));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(3, L"fd/1", L"3", L""));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(4, L"fd/0", L"4", L""));

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(5, L"fd/1", L"0", L""));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(6, L"fd/0", L"1", L""));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(7, L"fd/1", L"2", L""));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(8, L"fd/0", L"3", L""));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(9, L"fd/1", L"4", L""));

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(10, L"fd/1", L"1", L""));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(10));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::move(blockList)));

        int index = 0;
        std::wstring parentServiceName;
        parentServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(parentServiceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(parentServiceName), 0, CreateReplicas(L"S/0,P/1,S/2,S/4,S/5,S/7,S/8"), 0));

        std::wstring childServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithAffinity(childServiceName, testType, true, parentServiceName));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(childServiceName), 0, CreateReplicas(L"S/0,P/1,S/4/B,S/7,S/8,S/10/V"), -1));

        // PLB should drop child service's replica from node 10
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop secondary 10", value))) << fatal;
    }

    void Cases::DroppingWithMoveInProgressAndFaultDomainAndAffinityConstraints()
    {
        std::wstring testName = L"DroppingWithMoveInProgressAndFaultDomainAndAffinityConstraints";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        // FaultDomain is soft constraint, while affinity is hard
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 1);
        PLBConfigScopeChange(AffinityConstraintPriority, int, 0);
        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"fd:/dc0"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd:/dc0"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd:/dc1"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd:/dc1"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd:/dc2"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd:/dc2"));

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        int index = 0;
        // Parent service: There are 5 replicas, and one extra replica.
        //                 Although FD constraint should not drop replica on node it should be dropped according to affinity.
        //                 Replica on node 4 is marked with MoveInProgress.
        // Child service:  There are 4 replicas, nothing to drop. The only non-affinitized replica of the parent is on node 4
        std::wstring parentServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(parentServiceName, std::wstring(serviceTypeName), true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(parentServiceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3,S/4/V"), -1));
        std::wstring childServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithAffinity(childServiceName, std::wstring(serviceTypeName), true, parentServiceName));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), wformatString(childServiceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3"), 0));

        // The same pair of services only parent's replica on node 3 is marked with MoveInProgress
        parentServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(parentServiceName, std::wstring(serviceTypeName), true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(parentServiceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3/V,S/4"), -1));
        childServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithAffinity(childServiceName, std::wstring(serviceTypeName), true, parentServiceName));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), wformatString(childServiceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3"), 0));

        // The same pair of services only parent's replica on both nodes 3 and 4 are marked with MoveInProgress.
        parentServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(parentServiceName, std::wstring(serviceTypeName), true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(parentServiceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3/V,S/4/V"), -1));
        childServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescriptionWithAffinity(childServiceName, std::wstring(serviceTypeName), true, parentServiceName));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), wformatString(childServiceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3"), 0));

        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        // FD constraint will allow drops only from nodes 0 - 3. Affinity constraint will allow only from node 4.
        // After failure, searcher should attempt only with hard constraints (affinity) and drop from node 4 - in all three cases.
        // First PLB run cannot resolve partition 2 as we have some operations for 1 and 4 partitions with contratint check priority 2.
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"0|4 drop secondary 4", value))) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(wformatString("{0}{1}", testName, 0)), 1, CreateReplicas(L"P/0,S/1,S/2,S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(wformatString("{0}{1}", testName, 4)), 1, CreateReplicas(L"P/0,S/1,S/2,S/3"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->Clear();
        now += PLBConfig::GetConfig().MaxMovementExecutionTime + PLBConfig::GetConfig().MinPlacementInterval;
        fm_->RefreshPLB(now);
        actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 drop secondary 4", value))) << fatal;
    }

    void Cases::DropOneInstanceFromEachDomain()
    {
        std::wstring testName = L"DropOneInstanceFromEachDomain";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        // FaultDomain is soft constraint, while affinity is hard
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);
        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"fd:/dc0"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd:/dc0"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd:/dc1"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd:/dc1"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd:/dc2"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd:/dc2"));

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        plb.ProcessPendingUpdatesPeriodicTask();

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));

        // FailoverUnit will have 6 instance on 6 nodes. We want to drop 3 of them.
        // We need to make sure that we will not drop more than 1 replica from each FD, otherwise we will create FD violation.
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/0,S/1,S/2,S/3,S/4,S/5"), -3));

        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 0|1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 2|3", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 4|5", value))) << fatal;
    }

    void Cases::DroppingWithFailoverUnitInUpgradeTest()
    {
        std::wstring testName = L"DroppingWithFailoverUnitInUpgradeTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"rack0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"rack1", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(2, L"rack2", L"ud2"));
        plb.UpdateNode(CreateNodeDescription(3, L"rack3", L"ud3"));

        std::wstring serviceTypeName = wformatString("{0}_ServiceType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceTypeName), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,S/2/V,S/3/D"), -1, upgradingFlag_));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, serviceTypeName, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/1,S/2/V,S/3/D"), -1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 drop instance 2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 drop instance 2", value))) << fatal;
    }

    void Cases::DroppingWithDeactivatingNodesTest()
    {
        std::wstring testName = L"DroppingWithDeactivatingNodesTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Currently we have:
        // Reliability::NodeDeactivationIntent::Enum::{None, Pause, Restart, RemoveData, RemoveNode}
        // Reliability::NodeDeactivationStatus::Enum::{
        //  DeactivationSafetyCheckInProgress, DeactivationSafetyCheckComplete, DeactivationComplete, ActivationInProgress, None}
        int nodeId = 0;
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(nodeId++, L"", L""));
        for (int status = Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckInProgress;
            status <= Reliability::NodeDeactivationStatus::Enum::None;
            status++)
        {
            for (int intent = Reliability::NodeDeactivationIntent::Enum::None;
                intent <= Reliability::NodeDeactivationIntent::Enum::RemoveNode;
                intent++)
            {
                plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                    nodeId++, L"", L"",
                    static_cast<Reliability::NodeDeactivationIntent::Enum>(intent),
                    static_cast<Reliability::NodeDeactivationStatus::Enum>(status)));
            }
        }
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring replicas = L"P/0";
        for (int i = 1; i < nodeId; ++i)
        {
            replicas.append(wformatString(",S/{0}", i));
        }

        int index = 0;
        // Statefull service
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(replicas), -nodeId));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Nodes:
        // NodeId   Dropping      DeactivationIntent  DeactivationStatus
        // 0        Primary       None                None
        // 1        Allow         None                DeactivationSafetyCheckInProgress
        // 2        Don�t Allow   Pause               DeactivationSafetyCheckInProgress
        // 3        Allow         Restart             DeactivationSafetyCheckInProgress
        // 4        Allow         RemoveData          DeactivationSafetyCheckInProgress
        // 5        Allow         RemoveNode          DeactivationSafetyCheckInProgress
        // 6        Allow         None                DeactivationSafetyCheckComplete
        // 7        Don�t Allow   Pause               DeactivationSafetyCheckComplete
        // 8        Allow         Restart             DeactivationSafetyCheckComplete
        // 9        Allow         RemoveData          DeactivationSafetyCheckComplete
        // 10       Allow         RemoveNode          DeactivationSafetyCheckComplete
        // 11       Allow         None                DeactivationComplete
        // 12       Don't Allow   Pause               DeactivationComplete
        // 13       Allow         Restart             DeactivationComplete
        // 14       Allow         RemoveData          DeactivationComplete
        // 15       Allow         RemoveNode          DeactivationComplete
        // 16       Allow         None                ActivationInProgress
        // 17       Don�t Allow   Pause               ActivationInProgress
        // 18       Allow         Restart             ActivationInProgress
        // 19       Allow         RemoveData          ActivationInProgress
        // 20       Allow         RemoveNode          ActivationInProgress
        // 21       Allow         None                None
        // 22       Don�t Allow   Pause               None
        // 23       Allow         Restart             None
        // 24       Allow         RemoveData          None
        // 25       Allow         RemoveNode          None
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Only secondary replicas from Paused nodes should not be dropped
        expect(20u == actionList.size()) << fatal;
        expect(20 == CountIf(actionList, ActionMatch(L"0 drop secondary 1|3|4|5|6|8|9|10|11|13|14|15|16|18|19|20|21|23|24|25", value))) << fatal;
    }

    void Cases::PlacementWithSeparateSecondaryLoadTest1()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithSeparateSecondaryLoadTest1");
        PLBConfigScopeChange(UseSeparateSecondaryLoad, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"PlacementWithSeparateSecondaryLoadTest1ServiceType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescription(L"PlacementWithSeparateSecondaryLoadTest1Service0",
            L"PlacementWithSeparateSecondaryLoadTest1ServiceType", true, CreateMetrics(L"MyMetric/1.0/20/1")));
        plb.UpdateService(CreateServiceDescription(L"PlacementWithSeparateSecondaryLoadTest1Service1",
            L"PlacementWithSeparateSecondaryLoadTest1ServiceType", true, CreateMetrics(L"MyMetric/1.0/10/1")));
        plb.UpdateService(CreateServiceDescription(L"PlacementWithSeparateSecondaryLoadTest1Service2",
            L"PlacementWithSeparateSecondaryLoadTest1ServiceType", true, CreateMetrics(L"MyMetric/1.0/10/1")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"PlacementWithSeparateSecondaryLoadTest1Service0"),
            0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"PlacementWithSeparateSecondaryLoadTest1Service1"),
            0, CreateReplicas(L"P/1, S/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"PlacementWithSeparateSecondaryLoadTest1Service2"),
            0, CreateReplicas(L""), 1));

        // Loads initially is
        // 20, 1, 1
        // 1, 10
        std::map<NodeId, unsigned int> loads;
        loads.insert(std::make_pair(CreateNodeId(2), 21));
        // Loads after upddate is:
        // 20, 1, 21
        // 1, 10
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"PlacementWithSeparateSecondaryLoadTest1Service0", L"MyMetric", 20, loads));
        // After refresh, new replica should be placed on node 1 to make the load balance

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList, ActionMatch(L"2 add primary 1", value))) << fatal;
    }

    void Cases::PlacementWithDefragTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithDefragTest");
        std::wstring defragMetric = L"DefragMetric";

        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);
        PLBConfig::KeyDoubleValueMap balancingThresholds;
        balancingThresholds.insert(std::make_pair(defragMetric, 1));
        PLBConfigScopeChange(MetricBalancingThresholds, PLBConfig::KeyDoubleValueMap, balancingThresholds);
        PLBConfigScopeChange(BalancingDelayAfterNodeDown, TimeSpan, TimeSpan::Zero);
        PLBConfigScopeChange(BalancingDelayAfterNewNode, TimeSpan, TimeSpan::Zero);
        PLBConfigScopeChange(PlacementSearchIterationsPerRound, int, 300);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 9; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                i, wformatString("dc0/r{0}", i % 3), wformatString("{0}/100", defragMetric)));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        int index = 0;
        std::wstring servicName = wformatString("TestService{0}", index);
        plb.UpdateService(CreateServiceDescription(servicName, L"TestType", true, CreateMetrics(wformatString("{0}/1.0/10/10", defragMetric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(servicName), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));

        servicName = wformatString("TestService{0}", index);
        plb.UpdateService(CreateServiceDescription(servicName, L"TestType", true, CreateMetrics(wformatString("{0}/1.0/10/10", defragMetric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(servicName), 0, CreateReplicas(L""), 3));

        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(3u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add * 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add * 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add * 2", value))) << fatal;
    }

    void Cases::PlacementWithDefragWithCapacityViolationTest()
    {
        std::wstring testName = L"PlacementWithDefragWithCapacityViolationTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);

        std::wstring defragMetric = L"MyMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);
        PLBConfig::KeyDoubleValueMap balancingThresholds;
        balancingThresholds.insert(std::make_pair(defragMetric, 1));
        PLBConfigScopeChange(MetricBalancingThresholds, PLBConfig::KeyDoubleValueMap, balancingThresholds);

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(i, L"dc0/r0", wformatString("{0}/100", defragMetric)));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName;
        for (int i = 0; i < 5; i++)
        {
            serviceName = wformatString("{0}{1}", testName, index);
            plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/10/10", defragMetric))));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
        }

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/60/60", defragMetric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));

        for (int i = 1; i < 5; i++)
        {
            serviceName = wformatString("{0}{1}", testName, index);
            plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/10/10", defragMetric))));
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
        }

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/10/10", defragMetric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L""), 1));

        // Node0 is over capacity - 5 replicas with load 10 and 1 replica with load 60
        // Other 4 nodes contain 1 replica each, load 10.
        // New service with load 10 should be successfully created on one of the last 4 nodes.
        // As constraint check is disabled, although node 0 is over capacity it should not be fixed in this phase.
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"10 add primary *", value))) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"10 add primary 0", value))) << fatal;
    }

    void Cases::NodeBufferPercentageWithPrimaryToBeSwappedTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NodeBufferPercentageWithPrimaryToBeSwappedTest");
        PLBConfig::KeyDoubleValueMap nodeBufferPercentageMap;
        nodeBufferPercentageMap.insert(std::make_pair(L"MyMetric", 0.2));
        PLBConfigScopeChange(NodeBufferPercentage, PLBConfig::KeyDoubleValueMap , nodeBufferPercentageMap);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // I is the flag used by FM to mark isSwapPrimary
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0/I, S/1"), 0, upgradingFlag_));

        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, P/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Primary should be swapped although two primary replicas on node 1 will violate NodeBufferPercentage
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
    }

    void Cases::NodeBufferPercentageWithPrimaryToBePlacedTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NodeBufferPercentageWithPrimaryToBePlacedTest");
        PLBConfig::KeyDoubleValueMap nodeBufferPercentageMap;
        nodeBufferPercentageMap.insert(std::make_pair(L"MyMetric", 0.2));
        PLBConfigScopeChange(NodeBufferPercentage, PLBConfig::KeyDoubleValueMap, nodeBufferPercentageMap);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        // J is the flag used by FM to mark PrimaryUpgradeLocation
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1/J"), 0, upgradingFlag_));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, P/1"), 0, upgradingFlag_));
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Secondary replica on node 1 should be upgraded to primary although it will violate NodeBufferPercentage
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
    }

    void Cases::NodeBufferPercentageWithStandByReplicaToBePlacedTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NodeBufferPercentageWithStandByReplicaToBePlacedTest");
        PLBConfig::KeyDoubleValueMap nodeBufferPercentageMap;
        nodeBufferPercentageMap.insert(std::make_pair(L"MyMetric", 0.2));
        PLBConfigScopeChange(NodeBufferPercentage, PLBConfig::KeyDoubleValueMap, nodeBufferPercentageMap);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // K is the flag used by FM to mark SecondaryUpgradeLocation
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/40")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, SB/1/K"), 1, upgradingFlag_));

        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, P/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Secondary should be created on a node 1 although it will violate NodeBufferPercentage as replica diff is 1
        // Fleg K is ignored if replica diff is 0
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
    }

    void Cases::NodeBufferPercentageWithDroppedReplicaToBePlacedTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NodeBufferPercentageWithDroppedReplicaToBePlacedTest");
        PLBConfig::KeyDoubleValueMap nodeBufferPercentageMap;
        nodeBufferPercentageMap.insert(std::make_pair(L"MyMetric", 0.2));
        PLBConfigScopeChange(NodeBufferPercentage, PLBConfig::KeyDoubleValueMap, nodeBufferPercentageMap);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // K is the flag used by FM to mark SecondaryUpgradeLocation
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/40")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, D/1/K"), 1, upgradingFlag_));

        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, P/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Secondary should be created on a node 1 although it will violate NodeBufferPercentage as replica diff is 1
        // Fleg K is ignored if replica diff is 0
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
    }

    void Cases::NodeBufferPercentageWithMissingReplicaTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NodeBufferPercentageWithMissingReplicaTest");
        PLBConfig::KeyDoubleValueMap nodeBufferPercentageMap;
        nodeBufferPercentageMap.insert(std::make_pair(L"MyMetric", 0.2));
        PLBConfigScopeChange(NodeBufferPercentage, PLBConfig::KeyDoubleValueMap, nodeBufferPercentageMap);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // K is the flag used by FM to mark SecondaryUpgradeLocation
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/20")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 1, upgradingFlag_));

        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/80/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, P/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Secondary should be created on a node 1 even if it will violate NodeBufferPercentage
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithDeactivatingNodesTest()
    {
        std::wstring testName = L"PlacementWithDeactivatingNodesTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Currently we have:
        // Reliability::NodeDeactivationIntent::Enum::{None, Pause, Restart, RemoveData, RemoveNode}
        // Reliability::NodeDeactivationStatus::Enum::{
        //  DeactivationSafetyCheckInProgress, DeactivationSafetyCheckComplete, DeactivationComplete, ActivationInProgress, None}
        int nodeId = 0;
        for (int status = Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckInProgress;
            status <= Reliability::NodeDeactivationStatus::Enum::None;
            status++)
        {
            for (int intent = Reliability::NodeDeactivationIntent::Enum::None;
                intent <= Reliability::NodeDeactivationIntent::Enum::RemoveNode;
                intent++)
            {
                plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                    nodeId++, L"", L"",
                    static_cast<Reliability::NodeDeactivationIntent::Enum>(intent),
                    static_cast<Reliability::NodeDeactivationStatus::Enum>(status)));
            }
        }
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        // Statefull service
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/20"), nodeId - 1));

        // Stateless service, not with replica on every node
        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"S/20"), nodeId - 1));

        // Statelless service with replica on every node
        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, false, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"I/20"), INT_MAX));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Nodes:
        // NodeId   Replicas   Placement           DeactivationIntent  DeactivationStatus
        // 0                   Allow (N/A)         None                DeactivationSafetyCheckInProgress
        // 1                   Allow               Pause               DeactivationSafetyCheckInProgress
        // 2                   Allow               Restart             DeactivationSafetyCheckInProgress
        // 3                   Don't Allow         RemoveData          DeactivationSafetyCheckInProgress
        // 4                   Don't Allow         RemoveNode          DeactivationSafetyCheckInProgress
        // 5                   Allow (N/A)         None                DeactivationSafetyCheckComplete
        // 6                   Allow (-1)          Pause               DeactivationSafetyCheckComplete
        // 7                   Allow (-1)          Restart             DeactivationSafetyCheckComplete
        // 8                   Don�t Allow         RemoveData          DeactivationSafetyCheckComplete
        // 9                   Don�t Allow         RemoveNode          DeactivationSafetyCheckComplete
        // 10                  Allow (N/A)         None                DeactivationComplete
        // 11                  Don't Allow         Pause               DeactivationComplete
        // 12                  Don't Allow         Restart             DeactivationComplete
        // 13                  Don't Allow         RemoveData          DeactivationComplete
        // 14                  Don't Allow         RemoveNode          DeactivationComplete
        // 15                  Allow               None                ActivationInProgress
        // 16                  Don't Allow (N/A)   Pause               ActivationInProgress
        // 17                  Don't Allow (N/A)   Restart             ActivationInProgress
        // 18                  Don't Allow (N/A)   RemoveData          ActivationInProgress
        // 19                  Don't Allow (N/A)   RemoveNode          ActivationInProgress
        // 20       P/S/I      Allow               None                None
        // 21                  Don't Allow (N/A)   Pause               None
        // 22                  Don't Allow (N/A)   Restart             None
        // 23                  Don't Allow (N/A)   RemoveData          None
        // 24                  Don't Allow (N/A)   RemoveNode          None
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(20u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 5", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 10", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 15", value))) << fatal;

        expect(2 == CountIf(actionList, ActionMatch(L"1|2 add instance 0", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"1|2 add instance 1", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"1|2 add instance 2", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"1|2 add instance 5", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add instance 6", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add instance 7", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"1|2 add instance 10", value))) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"1|2 add instance 15", value))) << fatal;
    }

    void Cases::PlacementStatefullVolatileTarget1WithDeactivatingNodesTest()
    {
        std::wstring testName = L"PlacementStatefullVolatileTarget1WithDeactivatingNodesTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        FailoverConfigScopeChange(IsSingletonReplicaMoveAllowedDuringUpgradeEntry, bool, true);
        plb.SetMovementEnabled(true, true);

        // Currently we have:
        // Reliability::NodeDeactivationIntent::Enum::{None, Pause, Restart, RemoveData, RemoveNode}
        // Reliability::NodeDeactivationStatus::Enum::{
        //  DeactivationSafetyCheckInProgress, DeactivationSafetyCheckComplete, DeactivationComplete, ActivationInProgress, None}
        int nodeId = 0;
        for (int status = Reliability::NodeDeactivationStatus::Enum::DeactivationSafetyCheckInProgress;
            status <= Reliability::NodeDeactivationStatus::Enum::None;
            status++)
        {
            for (int intent = Reliability::NodeDeactivationIntent::Enum::None;
                intent <= Reliability::NodeDeactivationIntent::Enum::RemoveNode;
                intent++)
            {
                plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                    nodeId++, L"", L"",
                    static_cast<Reliability::NodeDeactivationIntent::Enum>(intent),
                    static_cast<Reliability::NodeDeactivationStatus::Enum>(status)));
            }
        }
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(0));
        blockList.insert(CreateNodeId(5));
        blockList.insert(CreateNodeId(10));
        blockList.insert(CreateNodeId(15));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::move(blockList)));

        int index = 0;
        // Statefull volatile service with target = 1
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 1, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/20"), 1, upgradingFlag_));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Nodes:
        // NodeId   Replicas   Placement           DeactivationIntent  DeactivationStatus
        // 0                   Allow (N/A)         None                DeactivationSafetyCheckInProgress
        // 1                   Don't Allow         Pause               DeactivationSafetyCheckInProgress
        // 2                   Don't Allow         Restart             DeactivationSafetyCheckInProgress
        // 3                   Don't Allow         RemoveData          DeactivationSafetyCheckInProgress
        // 4                   Don't Allow         RemoveNode          DeactivationSafetyCheckInProgress
        // 5                   Allow (N/A)         None                DeactivationSafetyCheckComplete
        // 6                   Don't Allow         Pause               DeactivationSafetyCheckComplete
        // 7                   Don't Allow         Restart             DeactivationSafetyCheckComplete
        // 8                   Don�t Allow         RemoveData          DeactivationSafetyCheckComplete
        // 9                   Don�t Allow         RemoveNode          DeactivationSafetyCheckComplete
        // 10                  Allow (N/A)         None                DeactivationComplete
        // 11                  Don't Allow         Pause               DeactivationComplete
        // 12                  Don't Allow         Restart             DeactivationComplete
        // 13                  Don't Allow         RemoveData          DeactivationComplete
        // 14                  Don't Allow         RemoveNode          DeactivationComplete
        // 15                  Allow               None                ActivationInProgress
        // 16                  Don't Allow (N/A)   Pause               ActivationInProgress
        // 17                  Don't Allow (N/A)   Restart             ActivationInProgress
        // 18                  Don't Allow (N/A)   RemoveData          ActivationInProgress
        // 19                  Don't Allow (N/A)   RemoveNode          ActivationInProgress
        // 20       P/S/I      Allow               None                None
        // 21                  Don't Allow (N/A)   Pause               None
        // 22                  Don't Allow (N/A)   Restart             None
        // 23                  Don't Allow (N/A)   RemoveData          None
        // 24                  Don't Allow (N/A)   RemoveNode          None
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithNodeDeactivationTest2()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithNodeDeactivationTest2");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> nodeProperties;
        nodeProperties.insert(std::make_pair(L"a", L"0"));

        int i = 0;
        for (; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                i, wformatString("dc{0}/r{1}", i%2, i/2), L"MyMetric/100"));
        }

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
            i, wformatString("dc{0}/r{1}", i % 2, i / 2), L"MyMetric/100", Reliability::NodeDeactivationIntent::Enum::Pause));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.ProcessPendingUpdatesPeriodicTask();
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService0", L"TestType", true, L"FDPolicy ~ Nonpacking"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/2, S/5"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithNodeDeactivationTest3()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithNodeDeactivationTest3");
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        int i = 0;
        for (; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                i, L"", L""));
        }
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
            i, L"", L"", Reliability::NodeDeactivationIntent::Enum::Pause));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1, S/3"), INT_MAX));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        for (std::wstring action : actionList)
        {
            std::wcout << action << std::endl;
        }
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add instance 2", value))) << fatal;
    }

    void Cases::PlacementWithClusterUpgradeRelaxAffinity()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithClusterUpgradeRelaxAffinity");

        PlacementAndLoadBalancing & plb = fm_->PLB;
        // Called during cluster upgrade
        plb.SetMovementEnabled(false, false);

        for (int i = 0; i < 3; ++i)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric2/20"));
        }

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric2/10"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"MyMetric1/1.0/0/0")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestType", true, L"TestService0", CreateMetrics(L"MyMetric2/1.0/10/15")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/2, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/2"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithShouldDisappearReplicasTest()
    {
        std::wstring testName = L"PlacementWithShouldDisappearReplicasTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);
        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);

        std::wstring metric = L"MyMetric";

        for (int i = 0; i < 8; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(i, L"dc0/r0", wformatString("{0}/100", metric)));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName;

        // Service with one standBy replica ToBeDroppedByFM and one MoveInProgress replica
        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1/20/20", metric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,SB/2/D,S/6/V"), 0));

        // Service with secondary replica ToBeDroppedByPLB and InBuild replica and one MoveInProgress replica
        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1/20/20", metric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/3,S/4/R,I/5/B,S/7/V"), 0));

        // Service that should be created
        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1/90/90", metric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L""), 1));

        // Regular placement should not create missing replicas
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        // Refresh again and the scheduler action should be CreationWithMove
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;

        // PLB should not move ToBeDropped/MoveInProgress or InBuild replica
        expect(0u == CountIf(actionList, ActionMatch(L"0 move * 2=>*", value))) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"1 move * 4=>*", value))) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"1 move * 4=>*", value))) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"0 move * 6=>*", value))) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"1 move * 7=>*", value))) << fatal;

        expect(1u == CountIf(actionList, ActionMatch(L"2 add primary *", value))) << fatal;
    }

    void Cases::PlacementWithShouldDisappearPrimaryTest()
    {
        std::wstring testName = L"PlacementWithShouldDisappearPrimaryTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/200"));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        // Service with primary ToBeDroppedByPLB = R flag
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/R,S/1"), 1));

        // Service with primary MoveInTransition flag
        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/V,S/1"), 1));

        // Regular placement should create new primary as current one is marked with ToBeDropped/MoveInProgress
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add primary 2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary 2", value))) << fatal;
    }

    void Cases::PlacementWithShouldDisappearPrimaryAndSwappedOutTest()
    {
        std::wstring testName = L"PlacementWithShouldDisappearPrimaryAndSwappedOutTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/200"));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"MyMetric/1.0/1/1")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/D/I,S/1"), 1, upgradingFlag_));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"MyMetric/1.0/1/1")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/V/I,S/1"), 1, upgradingFlag_));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 promote secondary 1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary 2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 promote secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithShouldDisappearPrimaryAndSwappedOutToLowCapacityNodeTest()
    {
        std::wstring testName = L"PlacementWithShouldDisappearPrimaryAndSwappedOutToLowCapacityNodeTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/200"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/100"));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"MyMetric/1.0/150/50")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/D/I,S/1"), 0, upgradingFlag_));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"MyMetric/1.0/150/50")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/2/V/I,S/3"), 0, upgradingFlag_));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());

        // We expect promote operations to make node capacity violation
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 promote secondary 1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 promote secondary 3", value))) << fatal;
    }

    void Cases::PlacementWithShouldDisappearPrimaryAndSwappedOutButNoSecondaryTest()
    {
        std::wstring testName = L"PlacementWithShouldDisappearPrimaryAndSwappedOutButNoSecondaryTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 2; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/D/I"), 1, upgradingFlag_));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/V/I"), 1, upgradingFlag_));

        plb.ProcessPendingUpdatesPeriodicTask();
        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary 1", value))) << fatal;

        fm_->Clear();

        index = 0;
        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 1, CreateReplicas(L"P/0/D/I,S/1"), 0, upgradingFlag_));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 1, CreateReplicas(L"P/0/V/I,S/1"), 0, upgradingFlag_));

        plb.ProcessPendingUpdatesPeriodicTask();
        now += PLBConfig::GetConfig().MaxMovementExecutionTime + PLBConfig::GetConfig().MinPlacementInterval;
        fm_->RefreshPLB(now);

        actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 promote secondary 1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 promote secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithToBeDroppedAndOneExtraReplicaTest()
    {
        std::wstring testName = L"PlacementWithToBeDroppedAndOneExtraReplicaTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);

        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,S/2/D,S/3/T"), -1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/3,S/4/D"), -1));
        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());

        // ToBeDropped replicas should not be chosen for dropping extra replicas
        // FailoverUnit 0 contains 1 extra secondary replica that should be dropped
        // FailoverUnit 1 doesn't have secondary replica to be dropped
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 drop secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithShouldDisappearAndPrimaryToBeSwappedOutTest()
    {
        std::wstring testName = L"PlacementWithShouldDisappearAndPrimaryToBeSwappedOutTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::wstring metric = L"MyMetric";
        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, wformatString("{0}/100", metric)));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/I,S/1"), 0));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/I,S/1/D,S/2/T"), 0));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0/I,S/1/V"), 0));

        // PLB should not swap primary to ToBeDropped/MoveInProgress secondary
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
    }

    void Cases::PlacementWithShouldDisappearAndPrimaryToBePlacedTest()
    {
        std::wstring testName = L"PlacementWithShouldDisappearAndPrimaryToBePlacedTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1/J"), 0));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1/D/J"), 0));

        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1/V/J"), 0));

        // PLB should not place primary on a ToBeDropped/MoveInProgress secondary although it is marked with IsPrimaryToBePlaced (J fleg)
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
    }

    void Cases::PlacementWithExtraReplicaTest()
    {
        std::wstring testName = L"PlacementWithExtraReplicaTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd1", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd1", L"ud0"));
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring parentService = wformatString("{0}__Parent", testName);
        std::wstring childService = wformatString("{0}__Child", testName);

        std::wstring dummyService = wformatString("{0}__Dummy", testName);

        plb.UpdateService(CreateServiceDescription(parentService, testType, true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(childService, testType, true, parentService));

        plb.UpdateService(CreateServiceDescription(dummyService, testType, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(parentService), 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(childService), 0, CreateReplicas(L"P/0"), 1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(dummyService), 0, CreateReplicas(L"P/0,S/2,S/3"), -1));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithPrimaryToBeSwappedOutAndOneExtraReplicaTest()
    {
        std::wstring testName = L"PlacementWithPrimaryToBeSwappedOutAndOneExtraReplicaTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);

        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));

        // Primary should be swapped out
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index), std::wstring(serviceName), 0, CreateReplicas(L"P/0/L/I,S/1,N/2,S/3"), -1));
        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0=>*", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 drop secondary *", value))) << fatal;
    }

    void Cases::PlacementWithOneParititionInUpgradeAndAnotherPartitionWithTwoExtraReplicasTest()
    {
        std::wstring testName = L"PlacementWithOneParititionInUpgradeAndAnotherPartitionWithTwoExtraReplicasTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        // Primary should be swapped out
        std::wstring inUpgradeServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(inUpgradeServiceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(inUpgradeServiceName), 0, CreateReplicas(L"P/0/L/I,S/1"), 0, upgradingFlag_));

        // Two secondary replicas should be dropped
        std::wstring extraReplicasServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(extraReplicasServiceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(extraReplicasServiceName), 0, CreateReplicas(L"S/0,S/1,P/2"), -2));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 drop secondary 0", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 drop secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeAndPreferLocationTest()
    {
        std::wstring testName = L"PlacementWithUpgradeAndPreferLocationTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        // Primary should be swapped out
        std::wstring inUpgradeServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(inUpgradeServiceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(inUpgradeServiceName), 0, CreateReplicas(L"P/0, D/1/K, S/2"), 1, upgradingFlag_));

        // Two secondary replicas should be added
        std::wstring ToBePlacedService = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(ToBePlacedService, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(ToBePlacedService), 0, CreateReplicas(L"S/0,P/1"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(ToBePlacedService), 0, CreateReplicas(L""), 2));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add secondary *", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add secondary *", value))) << fatal;
    }

    void Cases::PlacementWithOneParititionInUpgradeAndAnotherToBeCreatedTest()
    {
        std::wstring testName = L"PlacementWithOneParititionInUpgradeAndAnotherToBeCreatedTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring inUpgradeServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(inUpgradeServiceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(inUpgradeServiceName), 0, CreateReplicas(L"P/0,D/1/J"), 1, upgradingFlag_));

        std::wstring newServiceServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(newServiceServiceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(newServiceServiceName), 0, CreateReplicas(L""), 2));

        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        for (std::wstring action : actionList)
        {
            std::wcout << action << std::endl;
        }
        expect(3u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithParititionInUpgradeAndOnePrimaryToBeSwappedOut()
    {
        std::wstring testName = L"PlacementWithParititionInUpgradeAndOnePrimaryToBeSwappedOut";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd0", L"ud1"));
        plb.UpdateNode(CreateNodeDescription(6, L"fd0", L"ud0"));
        plb.UpdateNode(CreateNodeDescription(7, L"fd0", L"ud0"));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index(0);
        std::wstring inUpgradeServiceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(inUpgradeServiceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index), std::wstring(inUpgradeServiceName), 0, CreateReplicas(L"P/0/R/I"), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        for (std::wstring action : actionList)
        {
            std::wcout << action << std::endl;
        }
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 5", value))) << fatal;
    }

    void Cases::PlacementWithUpgradePlaceReplicaBackAndFaultDomainTest()
    {
        // Specific production case that was a repro from FD violation problem that PLB was not able to fix.
        std::wstring testName = L"PlacementWithUpgradePlaceReplicaBackAndFaultDomainTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0,  L"fd:/0", L"0"));
        plb.UpdateNode(CreateNodeDescription(1,  L"fd:/4", L"0"));
        plb.UpdateNode(CreateNodeDescription(2,  L"fd:/5", L"0"));
        plb.UpdateNode(CreateNodeDescription(3,  L"fd:/6", L"0"));
        plb.UpdateNode(CreateNodeDescription(4,  L"fd:/7", L"0"));
        plb.UpdateNode(CreateNodeDescription(5,  L"fd:/8", L"0"));
        plb.UpdateNode(CreateNodeDescription(6,  L"fd:/9", L"0"));
        plb.UpdateNode(CreateNodeDescription(7,  L"fd:/0", L"1"));
        plb.UpdateNode(CreateNodeDescription(8,  L"fd:/1", L"1"));
        plb.UpdateNode(CreateNodeDescription(9,  L"fd:/5", L"1"));
        plb.UpdateNode(CreateNodeDescription(10, L"fd:/6", L"1"));
        plb.UpdateNode(CreateNodeDescription(11, L"fd:/7", L"1"));
        plb.UpdateNode(CreateNodeDescription(12, L"fd:/8", L"1"));
        plb.UpdateNode(CreateNodeDescription(13, L"fd:/9", L"1"));
        plb.UpdateNode(CreateNodeDescription(14, L"fd:/0", L"2"));
        plb.UpdateNode(CreateNodeDescription(15, L"fd:/1", L"2"));
        plb.UpdateNode(CreateNodeDescription(16, L"fd:/2", L"2"));
        plb.UpdateNode(CreateNodeDescription(17, L"fd:/7", L"2"));
        plb.UpdateNode(CreateNodeDescription(18, L"fd:/8", L"2"));
        plb.UpdateNode(CreateNodeDescription(19, L"fd:/9", L"2"));
        plb.UpdateNode(CreateNodeDescription(20, L"fd:/0", L"3"));
        plb.UpdateNode(CreateNodeDescription(21, L"fd:/1", L"3"));
        plb.UpdateNode(CreateNodeDescription(22, L"fd:/2", L"3"));
        plb.UpdateNode(CreateNodeDescription(23, L"fd:/3", L"3"));
        plb.UpdateNode(CreateNodeDescription(24, L"fd:/8", L"3"));
        plb.UpdateNode(CreateNodeDescription(25, L"fd:/9", L"3"));
        plb.UpdateNode(CreateNodeDescription(26, L"fd:/0", L"4"));
        plb.UpdateNode(CreateNodeDescription(27, L"fd:/1", L"4"));
        plb.UpdateNode(CreateNodeDescription(28, L"fd:/2", L"4"));
        plb.UpdateNode(CreateNodeDescription(29, L"fd:/3", L"4"));
        plb.UpdateNode(CreateNodeDescription(30, L"fd:/4", L"4"));
        plb.UpdateNode(CreateNodeDescription(31, L"fd:/9", L"4"));
        plb.UpdateNode(CreateNodeDescription(32, L"fd:/0", L"5"));
        plb.UpdateNode(CreateNodeDescription(33, L"fd:/1", L"5"));
        plb.UpdateNode(CreateNodeDescription(34, L"fd:/2", L"5"));
        plb.UpdateNode(CreateNodeDescription(35, L"fd:/3", L"5"));
        plb.UpdateNode(CreateNodeDescription(36, L"fd:/4", L"5"));
        plb.UpdateNode(CreateNodeDescription(37, L"fd:/5", L"5"));
        plb.UpdateNode(CreateNodeDescription(38, L"fd:/0", L"6"));
        plb.UpdateNode(CreateNodeDescription(39, L"fd:/1", L"6"));
        plb.UpdateNode(CreateNodeDescription(40, L"fd:/2", L"6"));
        plb.UpdateNode(CreateNodeDescription(41, L"fd:/3", L"6"));
        plb.UpdateNode(CreateNodeDescription(42, L"fd:/4", L"6"));
        plb.UpdateNode(CreateNodeDescription(43, L"fd:/5", L"6"));
        plb.UpdateNode(CreateNodeDescription(44, L"fd:/6", L"6"));
        plb.UpdateNode(CreateNodeDescription(45, L"fd:/1", L"7"));
        plb.UpdateNode(CreateNodeDescription(46, L"fd:/2", L"7"));
        plb.UpdateNode(CreateNodeDescription(47, L"fd:/3", L"7"));
        plb.UpdateNode(CreateNodeDescription(48, L"fd:/4", L"7"));
        plb.UpdateNode(CreateNodeDescription(49, L"fd:/5", L"7"));
        plb.UpdateNode(CreateNodeDescription(50, L"fd:/6", L"7"));
        plb.UpdateNode(CreateNodeDescription(51, L"fd:/7", L"7"));
        plb.UpdateNode(CreateNodeDescription(52, L"fd:/2", L"8"));
        plb.UpdateNode(CreateNodeDescription(53, L"fd:/3", L"8"));
        plb.UpdateNode(CreateNodeDescription(54, L"fd:/4", L"8"));
        plb.UpdateNode(CreateNodeDescription(55, L"fd:/5", L"8"));
        plb.UpdateNode(CreateNodeDescription(56, L"fd:/6", L"8"));
        plb.UpdateNode(CreateNodeDescription(57, L"fd:/7", L"8"));
        plb.UpdateNode(CreateNodeDescription(58, L"fd:/8", L"8"));
        plb.UpdateNode(CreateNodeDescription(59, L"fd:/3", L"9"));
        plb.UpdateNode(CreateNodeDescription(60, L"fd:/4", L"9"));
        plb.UpdateNode(CreateNodeDescription(61, L"fd:/5", L"9"));
        plb.UpdateNode(CreateNodeDescription(62, L"fd:/6", L"9"));
        plb.UpdateNode(CreateNodeDescription(63, L"fd:/7", L"9"));
        plb.UpdateNode(CreateNodeDescription(64, L"fd:/8", L"9"));
        plb.UpdateNode(CreateNodeDescription(65, L"fd:/9", L"9"));
        std::wstring testType = wformatString("{0}{1}Type", testName, 0);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));
        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0,
            CreateReplicas(L"P/42,S/20,S/25,S/34,S/47,S/35,SB/12/K,S/37,S/0,S/30,S/55,S/16,S/17,S/15,S/63,S/27,S/56,S/1,S/62,S/51,S/50,S/58,S/24,S/65,S/53,S/26,S/40,S/44,S/21,S/2,SB/13/K,SB/11/K"),
            3, upgradingFlag_));
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 11", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 12", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 add secondary 13", value))) << fatal;
    }

    void Cases::PlacementWithNewReplicaToUnderloadedDomainTest()
    {
        std::wstring testName = L"PlacementWithNewReplicaToUnderloadedDomainTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);

        std::wstring myMetric = L"myMetric";
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(0, L"fd:/0", wformatString("{0}/100", myMetric)));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(1, L"fd:/0", wformatString("{0}/100", myMetric)));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(2, L"fd:/1", wformatString("{0}/100", myMetric)));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(3, L"fd:/1", wformatString("{0}/100", myMetric)));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(4, L"fd:/2", wformatString("{0}/50", myMetric)));
        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(5, L"fd:/2", wformatString("{0}/50", myMetric)));

        std::wstring testType = wformatString("{0}{1}Type", testName, 0);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(wformatString("{0}/1.0/60/60", myMetric))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,S/2"), 1));

        // New replica shouldn't be added to the domain 1 (with 1 replica) when we already have domain violation (domain 0 has 2 replicas)
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithApplicationScaleoutCountTest1()
    {
        std::wstring testName = L"PlacementWithApplicationScaleoutCountTest1";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        int appScaleoutCount = 3;
        plb.UpdateApplication(ApplicationDescription(std::wstring(appName1),
            std::map<std::wstring,
            ApplicationCapacitiesDescription>(),
            appScaleoutCount));


        std::wstring serviceWithScaleoutCount1 = wformatString("{0}{1}ScaleoutCount", testName, L"1");
        std::wstring serviceWithScaleoutCount2 = wformatString("{0}{1}ScaleoutCount", testName, L"2");

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount1, testType, appName1, true));
        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount2, testType, appName1, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L"P/1"), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L""), 2));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(serviceWithScaleoutCount2), 0, CreateReplicas(L"P/0"), 2));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(serviceWithScaleoutCount2), 0, CreateReplicas(L"P/2, S/0"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(serviceWithScaleoutCount2), 0, CreateReplicas(L""), 3));


        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(10u == actionList.size()) << fatal;

        expect(0 == CountIf(actionList, ActionMatch(L"* add * 3", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"* add * 4", value))) << fatal;

    }

    void Cases::PlacementWithApplicationScaleoutCountTest2()
    {
        // Testing when add new service and partition for a existing application, the placement can follow the scaleout rule
        // Two services has different metrics and they would be in the same SD
        std::wstring testName = L"PlacementWithApplicationScaleoutCountTest2";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        int appScaleoutCount = 3;
        for (int i = 0; i < appScaleoutCount; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        for (int i = appScaleoutCount; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/1"));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        plb.UpdateApplication(ApplicationDescription(std::wstring(appName1),
            std::map<std::wstring,
            ApplicationCapacitiesDescription>(),
            appScaleoutCount));

        std::wstring serviceWithScaleoutCount1 = wformatString("{0}_Service{1}", testName, L"1");
        // service1 can only be placed on node 0, 1 and 2 because of the node capacities
        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount1, testType, appName1, true, CreateMetrics(L"MyMetric/1.0/9/9")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L""), 3));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(3 == CountIf(actionList, ActionMatch(L"0 add * 0|1|2", value))) << fatal;

        fm_->Clear();

        std::wstring serviceWithScaleoutCount2 = wformatString("{0}_Service{1}", testName, L"2");
        // service1 can be placed on any node because no capacity defined
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceWithScaleoutCount1), 1, CreateReplicas(L"P/0, S/1, S/2"), 0));

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount2, testType, appName1, true, CreateMetrics(L"DummyMetric/1.0/1/1")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceWithScaleoutCount2), 0, CreateReplicas(L""), 3));

        fm_->RefreshPLB(Stopwatch::Now());

        actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(3 == CountIf(actionList, ActionMatch(L"1 add * 0|1|2", value))) << fatal;

    }

    void Cases::PlacementWithApplicationScaleoutCountTest3()
    {
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);

        // two services have different metrics, but they should be in same domain due to application
        // TODO: testing application upgrade from no scaleout
        std::wstring testName = L"PlacementWithApplicationScaleoutCountTest3";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        int appScaleoutCount = 3;
        for (int i = 0; i < appScaleoutCount; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/1"));
        }

        for (int i = appScaleoutCount; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/10"));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        plb.UpdateApplication(ApplicationDescription(std::wstring(appName1),
            std::map<std::wstring,
            ApplicationCapacitiesDescription>(),
            appScaleoutCount));

        std::wstring serviceWithScaleoutCount1 = wformatString("{0}_Service{1}", testName, L"1");
        // service1 can only be placed on node 0, 1 and 2 because of the node capacities
        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount1, testType, appName1, true, CreateMetrics(L"MyMetric/1.0/1/1")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L"P/0, S/3, S/4"), 0));

        std::wstring serviceWithScaleoutCount2 = wformatString("{0}_Service{1}", testName, L"2");
        // service2 can be placed on any node because no capacity defined
        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount2, testType, appName1, true, CreateMetrics(L"MyMetric/1.0/1/1")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceWithScaleoutCount2), 0, CreateReplicas(L"P/3, S/4"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        // Refresh again and the scheduler action should be CreationWithMove
        fm_->RefreshPLB(Stopwatch::Now());

        actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add * *", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"1 add * 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 move primary 0=>*", value))) << fatal;
    }

    void Cases::PlacementWithApplicationScaleoutViolation()
    {
        // We will ask for placing new replicas of a partition that is violating scaleout.
        std::wstring testName = L"PlacementWithApplicationScaleoutViolation";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        int appScaleoutCount = 3;
        plb.UpdateApplication(ApplicationDescription(std::wstring(appName1),
            std::map<std::wstring,
            ApplicationCapacitiesDescription>(),
            appScaleoutCount));


        std::wstring serviceName = wformatString("{0}_Service", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceName, testType, appName1, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0, S/1, S/2, S/3"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithWithApplicationCapacityTest1()
    {
        // Basic application capacity placement scenario test
        std::wstring testName = L"PlacementWithWithApplicationCapacityTest1";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        int appScaleoutCount = 2;
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(appName1), appScaleoutCount, CreateApplicationCapacities(L"MyMetric/20/10/0")));

        std::wstring serviceWithScaleoutCount1 = wformatString("{0}{1}ScaleoutCount", testName, L"1");
        std::wstring serviceWithScaleoutCount2 = wformatString("{0}{1}ScaleoutCount", testName, L"2");

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount1, testType, appName1, true, CreateMetrics(L"MyMetric/1.0/6/2")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount2, testType, appName1, true, CreateMetrics(L"MyMetric/1.0/3/3")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L"P/0, S/1"), 0));
        // 1 should be place don node 0 and 1 by the scaleout count and node load would be [8, 8]
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L""), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(2u == actionList.size()) << fatal;
        expect(2u == CountIf(actionList, ActionMatch(L"1 add * 0|1", value))) << fatal;

        fm_->Clear();

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceWithScaleoutCount1), 1, CreateReplicas(L"P/1, S/0"), 0));
        // 2 can't be placed since it is over capacity
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(serviceWithScaleoutCount2), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

    }

    void Cases::PlacementWithWithApplicationCapacityTest2()
    {
        // PerNode capacity is fine, but app capacity is violated, replica won't be placed
        std::wstring testName = L"PlacementWithWithApplicationCapacityTest2";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        int appScaleoutCount = 2;
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(appName1), appScaleoutCount, CreateApplicationCapacities(L"MyMetric/20/10/0")));

        std::wstring serviceWithScaleoutCount1 = wformatString("{0}{1}ScaleoutCount", testName, L"1");
        std::wstring serviceWithScaleoutCount2 = wformatString("{0}{1}ScaleoutCount", testName, L"2");

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount1, testType, appName1, true, CreateMetrics(L"MyMetric/1.0/8/4")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount2, testType, appName1, true, CreateMetrics(L"MyMetric/1.0/1/1")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L"P/0"), 0));
        // node load would be [16, 4], 2 can't be placed since it is over total app capacity
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(serviceWithScaleoutCount2), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementWithWithApplicationCapacityTest3()
    {
        // Multiple application placement scenario test
        std::wstring testName = L"PlacementWithWithApplicationCapacityTest3";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        int appScaleoutCount = 3;
        // App capacity: [total, perNode, reserved]
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(appName1), appScaleoutCount, CreateApplicationCapacities(L"MyMetric/30/10/0")));

        std::wstring serviceWithScaleoutCount1 = wformatString("{0}{1}ScaleoutCount", testName, L"1");
        std::wstring serviceWithScaleoutCount2 = wformatString("{0}{1}ScaleoutCount", testName, L"2");

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount1, testType, appName1, true, CreateMetrics(L"MyMetric/1.0/2/2")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount2, testType, appName1, true, CreateMetrics(L"MyMetric/1.0/3/3")));

        std::wstring appName2 = wformatString("{0}Application2", testName);
        appScaleoutCount = 2;
        // App capacity: [total, perNode, reserved]
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(appName2), appScaleoutCount, CreateApplicationCapacities(L"MyMetric/20/10/0")));

        std::wstring serviceWithScaleoutCount3 = wformatString("{0}{1}ScaleoutCount", testName, L"3");
        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceWithScaleoutCount3, testType, appName2, true, CreateMetrics(L"MyMetric/1.0/2/2")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceWithScaleoutCount1), 0, CreateReplicas(L""), 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceWithScaleoutCount2), 0, CreateReplicas(L""), 3));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(serviceWithScaleoutCount3), 0, CreateReplicas(L""), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;

    }

    void Cases::PlacementWithApplicationCapacityAndDisappearingReplicas()
    {
        std::wstring testName = L"PlacementWithApplicationCapacityAndDisappearingReplicas";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        int appScaleoutCount = 2;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));

        std::wstring applicationName = wformatString("{0}_Application", testName);
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L"ItsFoggyOutsideMetric/20/10/0"),
            appScaleoutCount));

        std::wstring testType = wformatString("{0}_Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}_Service", testName);
        plb.UpdateService(CreateServiceDescriptionWithApplication(std::wstring(serviceName), testType, std::wstring(applicationName), true, CreateMetrics(L"ItsFoggyOutsideMetric/1.0/10/10")));

        // There are 2 FUs of this service, both with a single primary (TBD and MoveInProgress) on node 1
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/1/V"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L"P/1/D"), 0));

        // one new FailoverUnit with replica diff 2
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(serviceName), 0, CreateReplicas(L""), 2));


        // Scaleout count == 2, MaxNodeCapacity == 10 - NO VIOLATION:
        // Node0: Load: 0, Dissapearing load: 0
        // Node1: Load: 0, Dissapearing load: 20
        fm_->RefreshPLB(Stopwatch::Now());

        // One replica should be placed on node 0, nothing on node 1
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add * 0", value))) << fatal;
    }

    void Cases::PlacementWithApplicationAndClusterWideService()
    {
        std::wstring testName = L"PlacementWithApplicationAndClusterWideService";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::wstring applicationName = wformatString("{0}_Application", testName);
        int appScaleoutCount = 3;
        // App capacity: [total, perNode, reserved]
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(applicationName), appScaleoutCount, std::map<std::wstring, ApplicationCapacitiesDescription>()));

        std::wstring testType = wformatString("{0}_Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        // Application already has replicas on nodes 0, 1 and 2
        std::wstring statefulService = wformatString("{0}_StatefulService", testName);
        plb.UpdateService(CreateServiceDescriptionWithApplication(statefulService, testType, applicationName, true, CreateMetrics(L"")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(statefulService), 0, CreateReplicas(L"P/0,S/1,S/2"), 0));

        std::wstring serviceName = wformatString("{0}_Service", testName);

        plb.UpdateService(ServiceDescription(
            std::wstring(serviceName),
            std::wstring(testType),
            std::wstring(applicationName),
            false,          // isStateful
            std::wstring(L""),   // placementConstraints
            std::wstring(L""),   // affinitizedService
            true,           // alignedAffinity
            std::vector<ServiceMetric>(),
            FABRIC_MOVE_COST_LOW,
            true,           // onEveryNode
            1,              // partitionCount
            -1));           // targetReplicaSetSize

        // We need to place 3 instances
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L""), INT_MAX));
        fm_->RefreshPLB(Stopwatch::Now());

        // Place 3 instances, none of them to node 4
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(0u == CountIf(actionList, ActionMatch(L"1 add instance 4", value))) << fatal;
        fm_->Clear();

        // 3 instances placed
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName), 1, CreateReplicas(L"I/0, I/1, I/2"), INT_MAX));

        // Now make sure that no placement happens.
        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinPlacementInterval);

        actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::PlacementALotOfParallelApplicationUpdatesTest()
    {
        std::wstring testName = L"PlacementALotOfParallelApplicationUpdatesTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow, and tests an edge case - execute only in test mode (functional)
            Trace.WriteInfo("PLBPlacementTestSource", "Skipping {0} (IsTestMode == false).", testName);
            return;
        }

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        int appsPerThread = 100;
        int numberOfThreads = 100;

        std::wstring testType = wformatString("{0}_Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        Common::atomic_long failedQueryCount(0);

        auto ParallelApplicationUpdates = [&](int appScaleoutCount, int fuVersion) -> void
        {
            // application creation
            std::vector<Common::TimerSPtr> creationThreads;
            for (int threadId = 0; threadId < numberOfThreads; ++threadId)
            {

                creationThreads.push_back(Common::Timer::Create(
                    TimerTagDefault,
                    [testName, appsPerThread, threadId, appScaleoutCount, &plb, &failedQueryCount](Common::TimerSPtr const&) mutable
                {
                    for (int i = 0; i < appsPerThread; ++i)
                    {
                        std::wstring applicationName = wformatString("{0}_Application_thread{1}_{2}", testName, threadId, i);
                        // App capacity: [total, perNode, reserved]
                        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
                            std::wstring(applicationName), appScaleoutCount, std::map<std::wstring, ApplicationCapacitiesDescription>()));

                        // Query for application load to put more stress on locking.
                        ServiceModel::ApplicationLoadInformationQueryResult applicationLoadQueryResult;
                        Common::ErrorCode errorCode = plb.GetApplicationLoadInformationResult(applicationName, applicationLoadQueryResult);
                        if (!errorCode.IsSuccess())
                        {
                            Trace.WriteError("PLBPlacementTestSource", "Failed to query load information for {0}, ErrorCode = {1}",
                                applicationName, errorCode);
                            failedQueryCount++;
                        }
                    }
                },false));
            }

            for (int threadId = 0; threadId < numberOfThreads; ++threadId)
            {
                //we want the thread to execute exactly once...
                creationThreads[threadId]->SetCancelWait();
                creationThreads[threadId]->Change(TimeSpan::Zero, TimeSpan::MaxValue);
            }

            expect(failedQueryCount.load() == 0) << fatal;

            for (int i = 0; i < numberOfThreads * appsPerThread; ++i)
            {
                std::wstring statefulService = wformatString("{0}_StatefulService_{1}", testName, i);
                std::wstring applicationName = wformatString("{0}_Application_thread{1}_{2}", testName, (i % 3), i);
                plb.UpdateService(CreateServiceDescriptionWithApplication(
                    statefulService, testType, applicationName, true, CreateMetrics(L"")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(
                    CreateGuid(i), std::wstring(statefulService), fuVersion, CreateReplicas(L"P/0,S/1"), 0));
            }
            //wait for all threads to finish...
            for (int threadId = 0; threadId < numberOfThreads; ++threadId)
            {
                creationThreads[threadId]->Cancel();
            }
        };

        ParallelApplicationUpdates(3, 0);
        ParallelApplicationUpdates(2, 1);

        StopwatchTime now = Stopwatch::Now();
        fm_->RefreshPLB(now);
    }

    void Cases::PlacementWithApplicationReservationCapacityAndOutsideService()
    {
        // Application will have no services, but will have reserved capacity so that outside service cannot be placed
        std::wstring testName = L"PlacementWithApplicationReservationCapacityAndOutsideService";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
        }

        // Need nodes in order to be able to update application
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        int appScaleoutCount = 2;
        plb.UpdateApplication(ApplicationDescription(std::wstring(appName1),
            CreateApplicationCapacities(L"CPU/200/100/100"),
            appScaleoutCount,       // MinimumNodes == 2
            appScaleoutCount));     // MaximumNodes == 2

        fm_->RefreshPLB(Stopwatch::Now());

        std::wstring serviceWithoutScaleout = wformatString("{0}_RegularService", testName);
        ErrorCode error = plb.UpdateService(ServiceDescription(
            std::wstring(serviceWithoutScaleout),
            std::wstring(testType),
            std::wstring(L""),       // application
            true,               // statefull
            std::wstring(L""),       // placement constraints
            std::wstring(L""),       // affinitized service
            true,               // alligned affinity
            CreateMetrics(L"CPU/1.0/301/301"),
            FABRIC_MOVE_COST_LOW,
            false,              // on every node
            1,                  // partition count
            1));                // target replica set size

        expect(error.ReadValue() == ErrorCodeValue::InsufficientClusterCapacity) << fatal;
    }

    void Cases::PlacementWithApplicationAndOutsideServicePositiveNegative()
    {
        // 2 nodes in the cluster, capacity of each node is 100 for metric CPU
        // Application will have services with load such that additional service can't be placed.
        // Then, we will adjust the load to be able to place new service
        std::wstring testName = L"PlacementWithApplicationAndOutsideServicePositiveNegative";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // 2 nodes, total capacity == 200
        for (int i = 0; i < 2; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
        }

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        int appScaleoutCount = 2;
        plb.UpdateApplication(ApplicationDescription(std::wstring(appName1),
            CreateApplicationCapacities(L""),
            0,       // MinimumNodes == 0
            appScaleoutCount));     // MaximumNodes == 2

        // Add one service for the application and one partition with total load of 100!
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}_ApplicationService", testName);
        plb.UpdateService(CreateServiceDescriptionWithApplication(std::wstring(serviceName),
            testType,
            std::wstring(appName1),
            true, CreateMetrics(L"CPU/1.0/100/100")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::wstring serviceWithoutScaleout = wformatString("{0}_RegularService", testName);
        ErrorCode error = plb.UpdateService(ServiceDescription(
            std::wstring(serviceWithoutScaleout),
            std::wstring(testType),
            std::wstring(L""),       // application
            true,               // statefull
            std::wstring(L""),       // placement constraints
            std::wstring(L""),       // affinitized service
            true,               // alligned affinity
            CreateMetrics(L"CPU/1.0/100/100"),
            FABRIC_MOVE_COST_LOW,
            false,              // on every node
            1,                  // partition count
            2));                // target replica set size

        expect(error.ReadValue() == ErrorCodeValue::InsufficientClusterCapacity) << fatal;

        // Now, report load of 0 for the application
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, std::wstring(serviceName), L"CPU", 0, std::map<Federation::NodeId, unsigned int>()));

        fm_->RefreshPLB(Stopwatch::Now());

        // Now we do have space to create application
        error = plb.UpdateService(ServiceDescription(
            std::wstring(serviceWithoutScaleout),
            std::wstring(testType),
            std::wstring(L""),       // application
            true,               // statefull
            std::wstring(L""),       // placement constraints
            std::wstring(L""),       // affinitized service
            true,               // alligned affinity
            CreateMetrics(L"CPU/1.0/100/100"),
            FABRIC_MOVE_COST_LOW,
            false,              // on every node
            1,                  // partition count
            2));                // target replica set size

        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
    }

    void Cases::PlacementWithApplicationReservationWithAppsCreationAndDeletion()
    {
        // Application have reserved capacity; check update and deletion
        std::wstring testName = L"PlacementWithApplicationReservationWithAppsCreationAndDeletion";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring appName1 = wformatString("{0}Application1", testName);
        int appScaleoutCount = 5;
        plb.UpdateApplication(ApplicationDescription(std::wstring(appName1),
            CreateApplicationCapacities(L"CPU/200/100/90"),
            appScaleoutCount,       // MinimumNodes == 5
            appScaleoutCount));     // MaximumNodes == 5

        std::wstring service1OfApp1 = wformatString("Service0_{0}_Application1", testName);
        ErrorCode error = plb.UpdateService(ServiceDescription(
            std::wstring(service1OfApp1),
            std::wstring(testType),
            std::wstring(appName1),       // application
            true,               // statefull
            std::wstring(L""),       // placement constraints
            std::wstring(L""),       // affinitized service
            true,               // alligned affinity
            CreateMetrics(L"CPU/1.0/80/80"),
            FABRIC_MOVE_COST_LOW,
            false,              // on every node
            1,                  // partition count
            5));                // target replica set size

        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(service1OfApp1), 0, CreateReplicas(L"P/0, S/1, S/2, S/3, S/4"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::wstring serviceWithoutScaleout = wformatString("{0}_RegularService", testName);
        error = plb.UpdateService(ServiceDescription(
            std::wstring(serviceWithoutScaleout),
            std::wstring(testType),
            std::wstring(L""),       // application
            true,               // statefull
            std::wstring(L""),       // placement constraints
            std::wstring(L""),       // affinitized service
            true,               // alligned affinity
            CreateMetrics(L"CPU/1.0/5/5"),
            FABRIC_MOVE_COST_LOW,
            false,              // on every node
            1,                  // partition count
            5));                // target replica set size

        expect(error.ReadValue() == ErrorCodeValue::Success) << fatal;
    }

    void Cases::PlacementWithBigLoads()
    {
        std::wstring testName = L"PlacementWithBigLoads";
        Trace.WriteInfo("PLBBalancingTestSource", "{0}", testName);
        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 30);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestServiceSmall", L"TestType", true, CreateMetrics(L"SurprizeMetric/1.0/0/0")));
        plb.UpdateService(CreateServiceDescription(L"TestServiceBig", L"TestType", true, CreateMetrics(L"SurprizeMetric/1.0/2147483647/2147483647")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestServiceSmall"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestServiceSmall"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestServiceBig"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestServiceBig"), 0, CreateReplicas(L""), 1));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestServiceSmall", L"SurprizeMetric", INT_MAX, std::map<Federation::NodeId, unsigned int>()));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestServiceSmall", L"SurprizeMetric", INT_MAX, std::map<Federation::NodeId, unsigned int>()));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 1u) << fatal;
        expect(CountIf(actionList, ActionMatch(L"3 add primary 1", value)) == 1u) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");
    }

    void Cases::PlacementWithAffinityUpgrade1()
    {
        // Aligned affinity replicas should be swapped together: happy path scenario
        std::wstring testName = L"PlacementWithAffinityUpgrade1";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(CheckAlignedAffinityForUpgrade, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/10"));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring parentApp = wformatString("{0}_parent_app", testName);
        std::wstring childApp1 = wformatString("{0}_child1_app", testName); // Aligned
        std::wstring childApp2 = wformatString("{0}_child2_app", testName); // Non-Aligned


        plb.UpdateApplication(ApplicationDescription(std::wstring(parentApp), std::map<std::wstring, ApplicationCapacitiesDescription>(), 0));
        plb.UpdateApplication(ApplicationDescription(std::wstring(childApp1), std::map<std::wstring, ApplicationCapacitiesDescription>(), 0));
        plb.UpdateApplication(ApplicationDescription(std::wstring(childApp2), std::map<std::wstring, ApplicationCapacitiesDescription>(), 0));

        std::wstring parentService = wformatString("{0}_parent", testName);
        std::wstring childService1 = wformatString("{0}_child1", testName); // Aligned
        std::wstring childService2 = wformatString("{0}_child2", testName); // Non-Aligned

        // Add services with new replica and extra replica for coverage
        std::wstring testService = wformatString("{0}_test", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(parentService, testType, parentApp, true, CreateMetrics(L"MyMetric/1.0/20/0")));

        // aligned
        plb.UpdateService(ServiceDescription(
            std::wstring(childService1),
            std::wstring(testType),
            std::wstring(childApp1),       // application
            true,               // statefull
            std::wstring(L""),       // placement constraints
            std::wstring(parentService),       // affinitized service
            true,               // alligned affinity
            CreateMetrics(L"MyMetric/1.0/20/0"),
            FABRIC_MOVE_COST_LOW,
            false              // on every node
            ));

        // non-aligned
        plb.UpdateService(ServiceDescription(
            std::wstring(childService2),
            std::wstring(testType),
            std::wstring(childApp2),       // application
            true,               // statefull
            std::wstring(L""),       // placement constraints
            std::wstring(parentService),       // affinitized service
            false,               // alligned affinity
            CreateMetrics(L""),
            FABRIC_MOVE_COST_LOW,
            false              // on every node
            ));

        plb.UpdateService(CreateServiceDescription(testService, testType, true, CreateMetrics(L"")));

        // Regular scenario, aligned child1 should be swapped with parent, but not child2
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(parentService), 0, CreateReplicas(L"P/0/I, S/1, S/2"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(childService1), 0, CreateReplicas(L"P/0, S/1, S/2"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(childService2), 0, CreateReplicas(L"P/0, S/1, S/2"), 0, upgradingFlag_));

        // Partitions with new and extra replicas
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(testService), 0, CreateReplicas(L""), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(actionList.size() == 3u) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 swap primary 0<=>1", value))) << fatal;

        expect(1u == CountIf(actionList, ActionMatch(L"3 add primary *", value))) << fatal;

    }

    void Cases::PlacementWithAffinityUpgrade2()
    {
        // Aligned affinity replicas should be swapped together: capacity violation
        std::wstring testName = L"PlacementWithAffinityUpgrade2";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(CheckAlignedAffinityForUpgrade, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(0, L"", L"UD0", L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(1, L"", L"UD0", L"MyMetric/20"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(2, L"", L"UD1", L"MyMetric/10"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(3, L"", L"UD1", L"MyMetric/10"));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring parentApp = wformatString("{0}_parent_app", testName);
        plb.UpdateApplication(ApplicationDescription(std::wstring(parentApp), std::map<std::wstring, ApplicationCapacitiesDescription>(), 0));

        std::wstring parentService = wformatString("{0}_parent", testName);
        std::wstring childService1 = wformatString("{0}_child1", testName); // Aligned
        std::wstring childService2 = wformatString("{0}_child2", testName); // Non-Aligned

        plb.UpdateService(CreateServiceDescriptionWithApplication(parentService, testType, parentApp, true, CreateMetrics(L"MyMetric/1.0/20/0")));

        plb.UpdateService(CreateServiceDescriptionWithAffinity(childService1, testType, true, parentService, CreateMetrics(L"MyMetric/1.0/10/0")));
        plb.UpdateService(CreateServiceDescriptionWithNonAlignedAffinity(childService2, testType, true, std::wstring(parentService)));

        // Add services with new replica and extra replica for coverage
        std::wstring testApp = wformatString("{0}_test_app", testName);
        plb.UpdateApplication(ApplicationDescription(std::wstring(testApp), std::map<std::wstring, ApplicationCapacitiesDescription>(), 0));

        std::wstring testService = wformatString("{0}_test", testName);
        plb.UpdateService(CreateServiceDescriptionWithApplication(testService, testType, testApp, true, CreateMetrics(L"")));

        // Regular scenario, aligned child1 should be swapped with parent, but not child2
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(parentService), 0, CreateReplicas(L"P/0, S/1, S/2"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(childService1), 0, CreateReplicas(L"P/0/I, S/1, S/2"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(childService2), 0, CreateReplicas(L"P/0, S/1, S/2"), 0, upgradingFlag_));

        // Partitions with new and extra replicas
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(testService), 0, CreateReplicas(L""), 1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(testService), 0, CreateReplicas(L"P/0, S/1, S/2"), -1, upgradingFlag_));


        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // Capacity is relaxed, affinity group should be generated
        expect(actionList.size() == 4u) << fatal;
        // Due to UD constraint, node 2 is the only choice
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 swap primary 0<=>2", value))) << fatal;

        expect(1u == CountIf(actionList, ActionMatch(L"3 add primary *", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"4 drop secondary *", value))) << fatal;

        fm_->Clear();

        PLBConfigScopeChange(RelaxCapacityConstraintForUpgrade, bool, false);

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(testService), 1, CreateReplicas(L"P/3"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(testService), 1, CreateReplicas(L"P/0, S/2"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        actionList = GetActionListString(fm_->MoveActions);

        // Capacity is NOT relaxed, Node1 and node2 only has capacity for 1 swap
        // With RelaxCapacity false, the search for upgrade is skipped
        expect(actionList.size() == 0u) << fatal;

    }

    void Cases::ApplicationUpgradeWithReservedLoadAndAllignedAffinity()
    {
        std::wstring testName = L"ApplicationUpgradeWithReservedLoadAndAllignedAffinity";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(CheckAlignedAffinityForUpgrade, bool, true);

        PLBConfigScopeChange(DummyPLBEnabled, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/100"));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring applicationName = wformatString("{0}_Application", testName);

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            3,  // MaximumNodes
            CreateApplicationCapacities(L"MyMetric/300/100/90")));

        std::wstring parentService = wformatString("{0}_ParentService", testName);
        std::wstring childService = wformatString("{0}_ChildService", testName); // Aligned
        std::wstring otherService = wformatString("{0}_OtherService", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(parentService, testType, applicationName, true, CreateMetrics(L"MyMetric/1.0/50/40")));
        plb.UpdateService(CreateServiceDescriptionWithAffinityAndApplication(childService, testType, true, applicationName, parentService, CreateMetrics(L"MyMetric/1.0/50/40")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(otherService, testType, L"", true, CreateMetrics(L"MyMetric/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(parentService), 0, CreateReplicas(L"P/0, S/1, S/2"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(childService), 0, CreateReplicas(L"P/0/I, S/1, S/2"), 0, upgradingFlag_));
        // This service will not allow promotion to node 2 because of node capacity
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(otherService), 0, CreateReplicas(L"P/2"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(actionList.size() == 2u) << fatal;
        expect(2u == CountIf(actionList, ActionMatch(L"0|1 swap primary 0<=>1", value))) << fatal;
    }

    void Cases::PlacementWithStatelessServiceAndAlignedAffinity()
    {
        // Aligned affinity replicas should be swapped together: happy path scenario
        std::wstring testName = L"PlacementWithStatelessServiceAndAlignedAffinity";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(CheckAlignedAffinityForUpgrade, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/100"));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring parentApp = wformatString("{0}_parent_app", testName);
        std::wstring childApp1 = wformatString("{0}_child1_app", testName); // Aligned

        plb.UpdateApplication(ApplicationDescription(std::wstring(parentApp), std::map<std::wstring, ApplicationCapacitiesDescription>(), 0));
        plb.UpdateApplication(ApplicationDescription(std::wstring(childApp1), std::map<std::wstring, ApplicationCapacitiesDescription>(), 0));

        std::wstring parentService = wformatString("{0}_parent", testName);
        std::wstring childService1 = wformatString("{0}_child1", testName); // Aligned

        // Add services with new replica and extra replica for coverage
        std::wstring testService = wformatString("{0}_test", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(parentService, testType, parentApp, true, CreateMetrics(L"MyMetric/1.0/20/0")));

        // child is stateless with aligned affinity
        plb.UpdateService(ServiceDescription(
            std::wstring(childService1),
            std::wstring(testType),
            std::wstring(childApp1),       // application
            false,               // stateful
            std::wstring(L""),       // placement constraints
            std::wstring(parentService),       // affinitized service
            true,               // alligned affinity
            CreateMetrics(L"MyMetric/1.0/20/0"),
            FABRIC_MOVE_COST_LOW,
            false              // on every node
            ));

        plb.UpdateService(CreateServiceDescription(testService, testType, true, CreateMetrics(L"")));

        // Regular scenario, aligned child1 should be swapped with parent, but not child2
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(parentService), 0, CreateReplicas(L"P/0/I, S/1, S/2"), 0, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(childService1), 0, CreateReplicas(L"I/0, I/1, I/2"), 0, upgradingFlag_));

        // Partitions with new and extra replicas
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(testService), 0, CreateReplicas(L""), 1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(actionList.size() == 2u) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1|2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 add primary *", value))) << fatal;

    }

    void Cases::PlacementSingletonPromoteSecondary()
    {
        std::wstring testName = L"PlacementSingletonPromoteSecondary";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        Reliability::FailoverConfig::GetConfig().IsSingletonReplicaMoveAllowedDuringUpgradeEntry.Test_SetValue(true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0, L"", L"ud1", std::map<std::wstring, std::wstring>(), L""));
        plb.UpdateNode(CreateNodeDescription(1, L"", L"ud1", std::map<std::wstring, std::wstring>(), L""));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"MyType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(std::wstring(L"MyService"), std::wstring(L"MyType"), true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"MyService"), 0, CreateReplicas(L"P/0"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateFailoverUnit((FailoverUnitDescription(CreateGuid(0), std::wstring(L"MyService"), 2, CreateReplicas(L"P/0/DI, S/1"), 0, upgradingFlag_)));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //we should promote singleton replicas irrespective of ud issues
        //do not generate void movement
        expect(1u == CountIf(actionList, ActionMatch(L"0 promote secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithDownNode()
    {
        std::wstring testName = L"PlacementWithDownNode";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(NodeDescription(CreateNodeInstance(2, 0),
            false,
            Reliability::NodeDeactivationIntent::Enum::None,
            Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            std::map<std::wstring, unsigned int>()));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}_service", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceName, testType, L"", true, CreateMetrics(L"")));

        // 1 new replica required
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(actionList.size() == 1u) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithDownNodesAndUD()
    {
        std::wstring testName = L"PlacementWithDownNodeAndUD";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(UpgradeDomainConstraintPriority, int, 0);
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        //#Placement object dump, you can copy / paste into LBSimulator for debugging
        //#nodeId #nodeIndex faultDomainIndex upgradeDomainIndex loads disappearingLoads capacityRatios bufferedCapacities totalCapacities isDeactivated isUp
        //10 0 () (0) 0:0 1 : 0 2 : 0  0 : 0 1 : 0 2 : 0  0 : 1 1 : 1 2 : 1  0 : -1 1 : -1 2 : -1  0 : -1 1 : -1 2 : -1  false false
        //30 1 () (1) 0 : 0 1 : 0 2 : 0  0 : 0 1 : 0 2 : 0  0 : 1 1 : 1 2 : 1  0 : -1 1 : -1 2 : -1  0 : -1 1 : -1 2 : -1  false true
        //20 2 () (2) 0 : 0 1 : 0 2 : 0  0 : 0 1 : 0 2 : 0  0 : 1 1 : 1 2 : 1  0 : -1 1 : -1 2 : -1  0 : -1 1 : -1 2 : -1  false true
        //40 3 () (0) 0 : 2 1 : 0 2 : 2  0 : 0 1 : 0 2 : 0  0 : 1 1 : 1 2 : 1  0 : -1 1 : -1 2 : -1  0 : -1 1 : -1 2 : -1  false false
        //60 4 () (1) 0 : 7 1 : 4 2 : 6  0 : 0 1 : 0 2 : 0  0 : 1 1 : 1 2 : 1  0 : -1 1 : -1 2 : -1  0 : -1 1 : -1 2 : -1  false true
        //50 5 () (2) 0 : 7 1 : 2 2 : 6  0 : 0 1 : 0 2 : 0  0 : 1 1 : 1 2 : 1  0 : -1 1 : -1 2 : -1  0 : -1 1 : -1 2 : -1  false true

        plb.UpdateNode(CreateNodeDescription(16, L"10_fd", L"UD1"));     // 10
        plb.UpdateNode(CreateNodeDescription(32, L"20_fd", L"UD2"));     // 20
        plb.UpdateNode(CreateNodeDescription(48, L"30_fd", L"UD3"));     // 30
        plb.UpdateNode(CreateNodeDescription(64, L"40_fd", L"UD1"));     // 40
        plb.UpdateNode(CreateNodeDescription(80, L"50_fd", L"UD2"));     // 50
        plb.UpdateNode(CreateNodeDescription(96, L"60_fd", L"UD3"));    // 60

        // Services and types
        //fabric: / stateless type : CalculatorServiceType application : stateful : false placementConstraints : affinity : alignedAffinity : true metrics : (PrimaryCount / 1 / 0 / 0 ReplicaCount / 0.3 / 0 / 0 Count / 0.1 / 0 / 0) defaultMoveCost : 1 everyNode : false partitionCount : 1 targetReplicaSetSize : 3
        //fabric : / volatile2 type : TestStoreServiceType application : stateful : true placementConstraints : affinity : alignedAffinity : true metrics : (PrimaryCount / 1 / 0 / 0 ReplicaCount / 0.3 / 0 / 0 Count / 0.1 / 0 / 0) defaultMoveCost : 1 everyNode : false partitionCount : 1 targetReplicaSetSize : 3
        //fabric : / volatile3 type : TestStoreServiceType application : stateful : true placementConstraints : affinity : alignedAffinity : true metrics : (PrimaryCount / 1 / 0 / 0 ReplicaCount / 0.3 / 0 / 0 Count / 0.1 / 0 / 0) defaultMoveCost : 1 everyNode : false partitionCount : 1 targetReplicaSetSize : 3

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"CalculatorServiceType"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestStoreServiceType"), std::set<NodeId>()));

        plb.UpdateService(ServiceDescription(
            std::wstring(L"fabric:/stateless"),      //std::wstring && serviceName,
            std::wstring(L"CalculatorServiceType"),  //std::wstring && servicTypeName,
            std::wstring(L""),                       //std::wstring && applicationName,
            false,                              //bool isStateful,
            std::wstring(L""),                       //std::wstring && placementConstraints,
            std::wstring(L""),                       //std::wstring && affinitizedService,
            true,                               //bool alignedAffinity,
            std::vector<ServiceMetric>(),       //std::vector<ServiceMetric> && metrics,
            FABRIC_MOVE_COST_LOW,               //uint defaultMoveCost,
            false,                              //bool onEveryNode,
            1,                                  //int partitionCount = 0,
            3,                                  //int targetReplicaSetSize = 0,
            false));                            // bool hasPersistedState = true));

        plb.UpdateService(ServiceDescription(
            std::wstring(L"fabric:/volatile2"),      //std::wstring && serviceName,
            std::wstring(L"TestStoreServiceType"),   //std::wstring && servicTypeName,
            std::wstring(L""),                       //std::wstring && applicationName,
            true,                               //bool isStateful,
            std::wstring(L""),                       //std::wstring && placementConstraints,
            std::wstring(L""),                       //std::wstring && affinitizedService,
            true,                               //bool alignedAffinity,
            std::vector<ServiceMetric>(),       //std::vector<ServiceMetric> && metrics,
            FABRIC_MOVE_COST_LOW,               //uint defaultMoveCost,
            false,                              //bool onEveryNode,
            1,                                  //int partitionCount = 0,
            3,                                  //int targetReplicaSetSize = 0,
            false));                            // bool hasPersistedState = true));

        plb.UpdateService(ServiceDescription(
            std::wstring(L"fabric:/volatile3"),      //std::wstring && serviceName,
            std::wstring(L"TestStoreServiceType"),   //std::wstring && servicTypeName,
            std::wstring(L""),                       //std::wstring && applicationName,
            true,                               //bool isStateful,
            std::wstring(L""),                       //std::wstring && placementConstraints,
            std::wstring(L""),                       //std::wstring && affinitizedService,
            true,                               //bool alignedAffinity,
            std::vector<ServiceMetric>(),       //std::vector<ServiceMetric> && metrics,
            FABRIC_MOVE_COST_LOW,               //uint defaultMoveCost,
            false,                              //bool onEveryNode,
            1,                                  //int partitionCount = 0,
            3,                                  //int targetReplicaSetSize = 0,
            false));                            // bool hasPersistedState = true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"fabric:/stateless"), 0, CreateReplicas(L"I/64,I/80,I/96"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"fabric:/volatile2"), 0, CreateReplicas(L"S/64,P/80,S/96"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"fabric:/volatile3"), 0, CreateReplicas(L"S/64,S/80,P/96"), 0));

        //#partitionId serviceName version isInTransition movable primaryLoad secondaryLoad existingReplicas newReplicas standByLocations primaryUpgradeLocation secondaryUpgradeLocation inUpgrade isSwapPrimary upgradeIndex
        //949bc28d - 9885 - 4832 - a683 - 4ad71cad4896 fabric: / volatile2 13 false true 0 : 1 1 : 1 2 : 1  0 : 0 1 : 1 2 : 1  (60 / Secondary / true 50 / Primary / true) (Secondary)() () () (false) (false)
        //7d6cccc4 - a6f5 - 40e4 - 9051 - 9243631a383c fabric : / volatile3 16 false true 0 : 1 1 : 1 2 : 1  0 : 0 1 : 1 2 : 1  (60 / Primary / true 50 / Secondary / true) (Secondary)() () () (false) (false)
        //129eefdb - 4451 - 4bf0 - b117 - 409b067f49c5 fabric : / stateless 7 false true 0 : 0 1 : 0 2 : 1  0 : 0 1 : 0 2 : 1  (50 / Secondary / true 60 / Secondary / true) (Secondary)() () () (false) (false)

        // Nodes go down now!
        plb.UpdateNode(NodeDescription(CreateNodeInstance(16, 0),       // 10
            false,
            Reliability::NodeDeactivationIntent::Enum::None,
            Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(),
            std::vector<std::wstring>(Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", L"10_fd").Segments),
            std::wstring(L"UD1"),
            std::map<std::wstring, unsigned int>(),
            std::map<std::wstring, unsigned int>()));
        plb.UpdateNode(NodeDescription(CreateNodeInstance(64, 0),        // 40
            false,
            Reliability::NodeDeactivationIntent::Enum::None,
            Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(),
            std::vector<std::wstring>(Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", L"40_fd").Segments),
            std::wstring(L"UD1"),
            std::map<std::wstring, unsigned int>(),
            std::map<std::wstring, unsigned int>()));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"fabric:/stateless"), 0, CreateReplicas(L"I/80,I/96"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"fabric:/volatile2"), 0, CreateReplicas(L"P/80,S/96"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"fabric:/volatile3"), 0, CreateReplicas(L"S/80,P/96"), 1));

        fm_->Clear();
        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinPlacementInterval);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(actionList.size() == 3u) << fatal;
        expect(3 == CountIf(actionList, ActionMatch(L"* add * 32|48", value))) << fatal;
    }

    void Cases::PlacementWithDownNodesAndFD()
    {
        std::wstring testName = L"PlacementWithDownNodesAndFD";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(UpgradeDomainConstraintPriority, int, 0);
        PLBConfigScopeChange(FaultDomainConstraintPriority, int, 0);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Entire fd:/rack1 is down (nodes 16 and 64)
        plb.UpdateNode(NodeDescription(CreateNodeInstance(16, 0),       // 10
            false,
            Reliability::NodeDeactivationIntent::Enum::None,
            Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(),
            std::vector<std::wstring>(Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", L"fd:/rack1").Segments),
            std::wstring(L"UD1"),
            std::map<std::wstring, unsigned int>(),
            std::map<std::wstring, unsigned int>()));
        plb.UpdateNode(CreateNodeDescription(32, L"fd:/rack2", L"UD2"));     // 20
        plb.UpdateNode(CreateNodeDescription(48, L"fd:/rack3", L"UD3"));     // 30
        plb.UpdateNode(NodeDescription(CreateNodeInstance(64, 0),        // 40
            false,
            Reliability::NodeDeactivationIntent::Enum::None,
            Reliability::NodeDeactivationStatus::Enum::None,
            std::map<std::wstring, std::wstring>(),
            std::vector<std::wstring>(Uri(*Reliability::LoadBalancingComponent::Constants::FaultDomainIdScheme, L"", L"fd:/rack1").Segments),
            std::wstring(L"UD4"),
            std::map<std::wstring, unsigned int>(),
            std::map<std::wstring, unsigned int>()));
        plb.UpdateNode(CreateNodeDescription(80, L"fd:/rack2", L"UD5"));     // 50
        plb.UpdateNode(CreateNodeDescription(96, L"fd:/rack3", L"UD6"));     // 60

        // Services and types

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"CalculatorServiceType"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestStoreServiceType"), std::set<NodeId>()));

        plb.UpdateService(ServiceDescription(
            std::wstring(L"fabric:/stateless"),      //std::wstring && serviceName,
            std::wstring(L"CalculatorServiceType"),  //std::wstring && servicTypeName,
            std::wstring(L""),                       //std::wstring && applicationName,
            false,                              //bool isStateful,
            std::wstring(L""),                       //std::wstring && placementConstraints,
            std::wstring(L""),                       //std::wstring && affinitizedService,
            true,                               //bool alignedAffinity,
            std::vector<ServiceMetric>(),       //std::vector<ServiceMetric> && metrics,
            FABRIC_MOVE_COST_LOW,               //uint defaultMoveCost,
            false,                              //bool onEveryNode,
            1,                                  //int partitionCount = 0,
            3,                                  //int targetReplicaSetSize = 0,
            false));                            // bool hasPersistedState = true));

        plb.UpdateService(ServiceDescription(
            std::wstring(L"fabric:/volatile2"),      //std::wstring && serviceName,
            std::wstring(L"TestStoreServiceType"),   //std::wstring && servicTypeName,
            std::wstring(L""),                       //std::wstring && applicationName,
            true,                               //bool isStateful,
            std::wstring(L""),                       //std::wstring && placementConstraints,
            std::wstring(L""),                       //std::wstring && affinitizedService,
            true,                               //bool alignedAffinity,
            std::vector<ServiceMetric>(),       //std::vector<ServiceMetric> && metrics,
            FABRIC_MOVE_COST_LOW,               //uint defaultMoveCost,
            false,                              //bool onEveryNode,
            1,                                  //int partitionCount = 0,
            3,                                  //int targetReplicaSetSize = 0,
            false));                            // bool hasPersistedState = true));

        plb.UpdateService(ServiceDescription(
            std::wstring(L"fabric:/volatile3"),      //std::wstring && serviceName,
            std::wstring(L"TestStoreServiceType"),   //std::wstring && servicTypeName,
            std::wstring(L""),                       //std::wstring && applicationName,
            true,                               //bool isStateful,
            std::wstring(L""),                       //std::wstring && placementConstraints,
            std::wstring(L""),                       //std::wstring && affinitizedService,
            true,                               //bool alignedAffinity,
            std::vector<ServiceMetric>(),       //std::vector<ServiceMetric> && metrics,
            FABRIC_MOVE_COST_LOW,               //uint defaultMoveCost,
            false,                              //bool onEveryNode,
            1,                                  //int partitionCount = 0,
            3,                                  //int targetReplicaSetSize = 0,
            false));                            // bool hasPersistedState = true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"fabric:/stateless"), 0, CreateReplicas(L"I/80,I/96"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"fabric:/volatile2"), 0, CreateReplicas(L"P/80,S/96"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"fabric:/volatile3"), 0, CreateReplicas(L"S/80,P/96"), 1));

        fm_->Clear();
        fm_->RefreshPLB(Stopwatch::Now() + PLBConfig::GetConfig().MinPlacementInterval);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(actionList.size() == 3u) << fatal;
        expect(3 == CountIf(actionList, ActionMatch(L"* add * 32|48", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeCompletedUDsInvertedSwap()
    {
        //Simple placement test which test if our logic is successfully turned off
        //by swapping one primary replica, with our logic turned off, it should select
        //any random secondary replica, but by adding additional replicas to nodes in UDs 0 and 1, PLB should avoid them
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeCompletedUDsInvertedSwap");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(PreferUpgradedUDs, bool, false);
        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("UD{0}", int(i / 2))));
        }

        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"UD0");
        completedUDs.insert(L"UD1");
        plb.UpdateClusterUpgrade(true, std::move(completedUDs));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        upgradingFlag_.SetUpgrading(true);
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0/I,S/1,S/2,S/4,S/8"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/2, S/3"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //For partition 0, replica should not be placed in UD1 out of 5 UDs since it is in completed UD
        expect(actionList.size() == 1u) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"0 swap primary 2|1", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeCompletedUDsTest1Inverted()
    {
        //Simple placement test which test if our logic is successfully turned off
        //by placing one secondary replica, with our logic turned off, it should select
        //any random node, but by adding additional replicas to nodes in UDs 0 and 1, PLB should avoid them
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeCompletedUDsTest1Inverted");
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(PreferUpgradedUDs, bool, false);

        for (int i = 0; i < 20; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("UD{0}", int(i / 2))));
        }

        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"UD0");
        completedUDs.insert(L"UD1");
        plb.UpdateClusterUpgrade(true, std::move(completedUDs));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        upgradingFlag_.SetUpgrading(true);
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 1, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/8, SB/10"), 1, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/12, D/15/K"), 1, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1, S/2, S/3"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(actionList.size() == 3u) << fatal;
        //For partition 0, replica should be placed outside of UD1 since it's upgraded UD, and we are trying to avoid it
        expect(0 == CountIf(actionList, ActionMatch(L"0 add secondary 1|2|3", value))) << fatal;

        //For partition 1, replica should be placed on SB location instead of completed UDs
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 10", value))) << fatal;

        //For partition 2, replica should be placed on upgrade location instead of completed UDs
        expect(1 == CountIf(actionList, ActionMatch(L"2 add secondary 15", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeCompletedUDsTest1()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeCompletedUDsTest1");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 40; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("UD{0}", int(i / 2))));
        }

        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"UD0");
        completedUDs.insert(L"UD1");
        plb.UpdateClusterUpgrade(true, std::move(completedUDs));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/8, SB/10"), 1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/12, D/20/K"), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //For partition 0, replica should be placed in UD1 out of 10 UDs since it is in completed UD
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 2|3", value))) << fatal;

        //For partition 1, replica should be placed on SB location instead of completed UDs
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 10", value))) << fatal;

        //For partition 2, replica should be placed on upgrade location instead of completed UDs
        expect(1 == CountIf(actionList, ActionMatch(L"2 add secondary 20", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeCompletedUDsTest2Inverted()
    {
        // ToBeSwapped case with Upgraded UDs and capacity violation
        // In this case, upgraded UDs logic is turned off, and simple service is added to make
        // PLB avoid those replicas in UD 0 and 1
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeCompletedUDsTest2Inverted");
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(PreferUpgradedUDs, bool, false);

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow, and tests an edge case - execute only in test mode (functional)
            Trace.WriteInfo("PLBPlacementTestSource", "Skipping {0} (IsTestMode == false).", "PlacementWithUpgradeCompletedUDsTest2Inverted");
            return;
        }

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(0, L"", L"UD0", L"UpgradeCompletedUDsTest2_Metric1/10"));
        // 2 nodes in each UD
        for (int i = 1; i < 20; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("UD{0}", int(i / 2))));
        }

        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"UD0");
        plb.UpdateClusterUpgrade(true, std::move(completedUDs));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"UpgradeCompletedUDsTest2_Metric1/1.0/20/10")));

        upgradingFlag_.SetUpgrading(true);
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/2/I, S/1, S/4, S/6, S/8, S/10, S/12, S/14, S/16, S/18"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/2/I, S/0, S/4, S/6, S/8, S/10, S/12, S/14, S/16, S/18"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(actionList.size() == 2u) << fatal;

        //UD0 should be chosen
        expect(0 == CountIf(actionList, ActionMatch(L"0 swap primary 2<=>1", value))) << fatal;
        // Capacity should be relaxed
        expect(0 == CountIf(actionList, ActionMatch(L"1 swap primary 2<=>0", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeCompletedUDsTest2()
    {
        // ToBeSwapped case with Upgraded UDs and capacity violation
        Trace.WriteInfo("PLBPlacementTestSource", "PlacementWithUpgradeCompletedUDsTest2");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(0, L"", L"UD0", L"UpgradeCompletedUDsTest2_Metric1/10"));
        // 2 nodes in each UD
        for (int i = 1; i < 20; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("UD{0}", int(i / 2))));
        }

        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"UD0");
        plb.UpdateClusterUpgrade(true, std::move(completedUDs));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"UpgradeCompletedUDsTest2_Metric1/1.0/20/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/2/I, S/1, S/4, S/6, S/8, S/10, S/12, S/14, S/16, S/18"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/2/I, S/0, S/4, S/6, S/8, S/10, S/12, S/14, S/16, S/18"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(actionList.size() == 2u) << fatal;

        //UD0 should be chosen
        expect(1 == CountIf(actionList, ActionMatch(L"0 swap primary 2<=>1", value))) << fatal;
        // Capacity should be relaxed
        expect(1 == CountIf(actionList, ActionMatch(L"1 swap primary 2<=>0", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeCompletedUDsTest3Inverted()
    {
        // Application upgraded UDs verification with preferring logic turned off
        std::wstring testName = L"PlacementWithUpgradeCompletedUDsTest3";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(PreferUpgradedUDs, bool, false);

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow, and tests an edge case - execute only in test mode (functional)
            Trace.WriteInfo("PLBPlacementTestSource", "Skipping {0} (IsTestMode == false).", testName);
            return;
        }

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 20; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("UD{0}", int(i / 2))));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"UD0");

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L""),
            true,
            std::move(completedUDs)
        ));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService", L"TestType", applicationName, true));
        
        upgradingFlag_.SetUpgrading(true);
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/4/I, S/1, S/2, S/6, S/8, S/10, S/12, S/14, S/16, S/18"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/6/I, S/1, S/4, S/8, S/10, S/12, S/14, S/16, S/18"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/8, S/12, S/14, S/16, S/18"), 1, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1"), 0));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(3u == actionList.size()) << fatal;

        //Node 1 in UD0 is the only invalid node since it's in upgrade domain which we try to avoid
        expect(0 == CountIf(actionList, ActionMatch(L"* swap primary *<=>1", value))) << fatal;
        expect(0 == CountIf(actionList, ActionMatch(L"2 add secondary 0|1", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeCompletedUDsTest3()
    {
        // Application upgraded UDs verification
        std::wstring testName = L"PlacementWithUpgradeCompletedUDsTest3";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 20; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("UD{0}", int(i / 2))));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"UD0");

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L""),
            true,
            std::move(completedUDs)
            ));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService", L"TestType", applicationName, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/4/I, S/1, S/6, S/8, S/10, S/12, S/14, S/16, S/18"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/6/I, S/1, S/4, S/8, S/10, S/12, S/14, S/16, S/18"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/8, S/12, S/14, S/16, S/18"), 1));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(3u == actionList.size()) << fatal;

        //Node 1 in UD0 is the only valid node
        expect(2 == CountIf(actionList, ActionMatch(L"* swap primary *<=>1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add secondary 0|1", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeCompletedUDsTest4Inverted()
    {
        // To be swapped primary replicas of two services with affinity between them
        // Nodes in UDs 1 and 0 should be avoided
        std::wstring testName = L"PlacementWithUpgradeCompletedUDsTest4Inverted";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        PLBConfigScopeChange(PreferUpgradedUDs, bool, false);

        if (!PLBConfig::GetConfig().IsTestMode)
        {
            // This test is slow, and tests an edge case - execute only in test mode (functional)
            Trace.WriteInfo("PLBPlacementTestSource", "Skipping {0} (IsTestMode == false).", testName);
            return;
        }

        for (int i = 0; i < 12; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("{0}", int(i))));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"0");
        completedUDs.insert(L"1");

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L""),
            true,
            std::move(completedUDs)
        ));

        std::wstring parentType = wformatString("{0}_ParentType", testName);
        std::wstring childType = wformatString("{0}_ChildType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(parentType), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(childType), std::set<NodeId>()));

        std::wstring parentService = wformatString("{0}_P", testName);
        std::wstring childService = wformatString("{0}_C", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(parentService, parentType, std::wstring(applicationName), true));

        plb.UpdateService(ServiceDescription(
            std::wstring(childService),
            std::wstring(childType),
            std::wstring(applicationName),
            true,
            std::wstring(L""),
            std::wstring(parentService),
            false,
            std::vector<ServiceMetric>(),
            FABRIC_MOVE_COST_LOW,
            false)
        );

        upgradingFlag_.SetUpgrading(true);
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(childService), 0, CreateReplicas(L"P/4/I, S/1, S/5, S/6, S/7, S/8, S/9, S/10, S/11"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(parentService), 0, CreateReplicas(L"P/4/I, S/1, S/5, S/6, S/7, S/8, S/9, S/10, S/11"), 0, upgradingFlag_));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/5/I, S/1/B"), 0, upgradingFlag_));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(2u == actionList.size()) << fatal;
        //For partition 0/1, replica should be swapped to UD1
        expect(0 == CountIf(actionList, ActionMatch(L"* swap primary *<=>1", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeCompletedUDsTest4()
    {
        std::wstring testName = L"PlacementWithUpgradeCompletedUDsTest4";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 12; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("{0}", int(i))));
        }

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"0");
        completedUDs.insert(L"1");

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L""),
            true,
            std::move(completedUDs)
            ));

        std::wstring parentType = wformatString("{0}_ParentType", testName);
        std::wstring childType = wformatString("{0}_ChildType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(parentType), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(childType), std::set<NodeId>()));

        std::wstring parentService = wformatString("{0}_P", testName);
        std::wstring childService = wformatString("{0}_C", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(parentService, parentType, std::wstring(applicationName), true));

        plb.UpdateService(ServiceDescription(
            std::wstring(childService),
            std::wstring(childType),
            std::wstring(applicationName),
            true,
            std::wstring(L""),
            std::wstring(parentService),
            false,
            std::vector<ServiceMetric>(),
            FABRIC_MOVE_COST_LOW,
            false)
            );

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(childService), 0, CreateReplicas(L"P/4/I, S/1, S/5, S/6, S/7, S/8, S/9, S/10, S/11"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(parentService), 0, CreateReplicas(L"P/4/I, S/1, S/5, S/6, S/7, S/8, S/9, S/10, S/11"), 0));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(L"TestService"), 0, CreateReplicas(L"P/5/I, S/1/B"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //For partition 0/1, replica should be swapped to UD1
        expect(2 == CountIf(actionList, ActionMatch(L"* swap primary *<=>1", value))) << fatal;

    }

    void Cases::PlacementWithUpgradeCompletedUDsTest5()
    {
        std::wstring testName = L"PlacementWithUpgradeCompletedUDsTest5";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(PreventTransientOvercommit, bool, true);
        PLBConfigScopeChange(PlacementSearchIterationsPerRound, int, 1);
        PLBConfigScopeChange(PlaceChildWithoutParent, bool, false);
        PLBConfigScopeChange(RelaxAffinityConstraintDuringUpgrade, bool, false);
        PLBConfigScopeChange(CheckAlignedAffinityForUpgrade, bool, true);
        PLBConfigScopeChange(PlacementSearchTimeout, TimeSpan, TimeSpan::FromSeconds(10.0));

        std::wstring defragMetric = L"Metric1";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        // Customer cluster node setting
        plb.UpdateNode(CreateNodeDescription(0, L"fd:/0", L"0", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd:/1", L"1", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd:/2", L"2", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd:/3", L"3", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd:/4", L"4", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd:/0", L"5", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(6, L"fd:/1", L"6", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(7, L"fd:/2", L"7", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(8, L"fd:/3", L"8", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(9, L"fd:/4", L"9", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(10, L"fd:/0", L"1", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(11, L"fd:/1", L"2", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(12, L"fd:/2", L"3", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(13, L"fd:/3", L"4", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(14, L"fd:/4", L"5", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(15, L"fd:/0", L"6", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(16, L"fd:/1", L"7", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(17, L"fd:/2", L"8", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(18, L"fd:/3", L"9", std::map<std::wstring, std::wstring>(), L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescription(19, L"fd:/4", L"0", std::map<std::wstring, std::wstring>(), L"Metric1/100"));

        // Cluster upgrade has finished 8 UDs out of 9
        std::set<std::wstring> fabricUpgradeCompletedUDs;
        fabricUpgradeCompletedUDs.insert(L"0");
        fabricUpgradeCompletedUDs.insert(L"1");
        fabricUpgradeCompletedUDs.insert(L"2");
        fabricUpgradeCompletedUDs.insert(L"3");
        fabricUpgradeCompletedUDs.insert(L"4");
        fabricUpgradeCompletedUDs.insert(L"5");
        fabricUpgradeCompletedUDs.insert(L"6");
        fabricUpgradeCompletedUDs.insert(L"7");
        fabricUpgradeCompletedUDs.insert(L"8");

        plb.UpdateClusterUpgrade(true, std::move(fabricUpgradeCompletedUDs));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::set<std::wstring> completedUDs;

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L""),
            true,
            std::set<std::wstring>(completedUDs)
            ));

        std::wstring parentType = wformatString("{0}_ParentType", testName);
        std::wstring childType = wformatString("{0}_ChildType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(parentType), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(childType), std::set<NodeId>()));

        std::wstring parentService = wformatString("{0}_P", testName);
        std::wstring childService = wformatString("{0}_C", testName);

        plb.UpdateService(ServiceDescription(
            std::wstring(parentService),
            std::wstring(parentType),
            std::wstring(applicationName),
            true,
            std::wstring(L""),
            std::wstring(L""),
            false,
            CreateMetrics(L"Metric1/1.0/10/10"),
            FABRIC_MOVE_COST_LOW,
            false,
            1,
            1)
            );

        plb.UpdateService(ServiceDescription(
            std::wstring(childService),
            std::wstring(childType),
            std::wstring(applicationName),
            true,
            std::wstring(L""),
            std::wstring(parentService),
            false,
            std::vector<ServiceMetric>(),
            FABRIC_MOVE_COST_LOW,
            false,
            1,
            1)
            );

        completedUDs.insert(L"0");
        completedUDs.insert(L"1");

        // Application upgrade finished 2 UDs
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L""),
            true,
            std::move(completedUDs)
            ));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(parentService), 0, CreateReplicas(L"P/12/DI"), 1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(childService), 0, CreateReplicas(L"P/12/DI"), 1));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"Metric1/1.0/80/100")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
        CreateGuid(3), std::wstring(L"TestService"), 0, CreateReplicas(L"P/5, S/10, S/11, S/19"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        // App upgrade finished UD0/1, while cluster upgrade finished UD0 to UD8
        // Verify: new replica can be only be placed in UD0
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 0|1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 0|1", value))) << fatal;
    }

    void Cases::PlacementWithUpgradeCompletedUDsTest6()
    {
        std::wstring testName = L"PlacementWithUpgradeCompletedUDsTest6";
        Trace.WriteInfo("PLBUpgradeTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("UD{0}", int(i / 2))));
        }

        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"UD0");
        completedUDs.insert(L"UD1");
        plb.UpdateClusterUpgrade(true, std::move(completedUDs));

        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring serviceType = wformatString("{0}_TestType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        std::wstring serviceNameStateful = wformatString("{0}_Stateful", testName);
        plb.UpdateService(CreateServiceDescription(serviceNameStateful, serviceType, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceNameStateful), 0, CreateReplicas(L"P/0"), 1));

        std::wstring serviceNameStateless = wformatString("{0}_Stateless", testName);
        plb.UpdateService(ServiceDescription(std::wstring(serviceNameStateless), std::wstring(serviceType), std::wstring(L""), false,
            std::wstring(L""), std::wstring(L""), true, std::vector<ServiceMetric>(), FABRIC_MOVE_COST_LOW, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(serviceNameStateless), 0, CreateReplicas(L"I/0, I/1, I/2, I/3"), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //For partition 0, replica should be placed in UD1 out of 5 UDs since it is in completed UD
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 2|3", value))) << fatal;

        expect(6 == CountIf(actionList, ActionMatch(L"1 add instance *", value))) << fatal;

    }

    void Cases::BalancingExistingReplicaDuringPlacement()
    {
        // Balancing existing replicas during placement
        // Purpose: Regression test for the old vs new movement correlation assumptions,
        // during solution movement acceptance (RDBug 8098654)
        std::wstring testName = L"BalancingExistingReplicaDuringPlacement";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, false);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"M1/100"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp1", 1, 4, CreateApplicationCapacities(L"M1/100/60/0")));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(L"TestApp2", 1, 4, CreateApplicationCapacities(L"M1/100/60/0")));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType1"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType2"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"StatefulService1", L"ServiceType1", L"TestApp1", true, CreateMetrics(L"M1/1.0/20/20")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"StatelessService1", L"ServiceType1", L"TestApp2", false, CreateMetrics(L"M1/1.0/20/20")));
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"StatefulService2", L"ServiceType2", true, L"", CreateMetrics(L"M1/1.0/20/20")));

        upgradingFlag_.SetUpgrading(true);
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"StatefulService1"), 0, CreateReplicas(L"P/0,SB/2,SB/4"), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"StatelessService1"), 0, CreateReplicas(L"S/0,S/1,SB/2,SB/4"), 1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"StatefulService2"), 0, CreateReplicas(L"P/0/I,S/1,D/2/K"), 1, upgradingFlag_));
        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());
    }

    void Cases::ImprovePlacementWithSingleReplicaMove()
    {
        std::wstring testName = L"ImprovePlacementWithSingleReplicaMove";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/150"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType0"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestServiceType0", true, CreateMetrics(L"M1/1.0/100/100")));

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(1));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType1"), std::move(blockList)));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestServiceType1", true, CreateMetrics(L"M1/1.0/90/90")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 1));

        // first try just Creation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // verify that PLB couldn't place any replicas
        expect(0u == actionList.size()) << fatal;

        // try CreationWithMove with partial and full closure
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        // verify that PLB with full closure placed replica
        // existing replica had to be moved to Node1, so the new one could be placed
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 move primary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add primary 0", value))) << fatal;
    }

    void Cases::ImprovePlacementWithMoveWithAffinity()
    {
        std::wstring testName = L"ImprovePlacementWithMoveWithAffinity";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(MinLoadBalancingInterval, Common::TimeSpan, Common::TimeSpan::FromSeconds(5.0));
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/110"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/120"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestServiceType", true, CreateMetrics(L"M1/1.0/40/30")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService1", L"TestServiceType", true, L"TestService0", CreateMetrics(L"M1/1.0/30/30")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestServiceType", true, L"TestService0", CreateMetrics(L"M1/1.0/20/20")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService3", L"TestServiceType", true, L"TestService0", CreateMetrics(L"M1/1.0/15/15")));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService4", L"TestServiceType", true, L"TestService0", CreateMetrics(L"M1/1.0/15/15")));
        plb.UpdateService(CreateServiceDescription(L"TestService5", L"TestServiceType", true, CreateMetrics(L"M1/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService5"), 0, CreateReplicas(L"P/0"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService4"), 0, CreateReplicas(L""), 1));

        // first try just Creation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // verify that PLB couldn't place any replicas
        expect(0u == actionList.size()) << fatal;

        // try CreationWithMove with partial closure which includes R0, R1, R2, R3 and R4
        // R5 is not in the closure (no Affinity or AppGroup)
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        // move parent(P0) and all its children to Node1 => 1 move for parent + 2 moves for R1 and R2 (children)
        // then place new replicas on Node1 => 2 moves for new replicas
        // R5 remains on Node0
        expect(5u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 move primary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 move primary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 move primary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 add primary 1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"4 add primary 1", value))) << fatal;
    }

    void Cases::ImprovePlacementWithMoveWithScaleoutCount()
    {
        std::wstring testName = L"ImprovePlacementWithMoveWithScaleoutCount";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/110"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/170"));
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L""),
            1,       // MinimumNodes == 1
            1));     // MaximumNodes == 1

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService0",
            L"TestServiceType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/40/40")));


        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestServiceType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/30/30")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestServiceType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/30/30")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService3",
            L"TestServiceType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/30/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 1));

        // first try just Creation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // verify that PLB couldn't place any replicas
        expect(0u == actionList.size()) << fatal;


        // try CreationWithMove with partial closure
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);

        // move parent(P0) and all children to Node1
        // then place new replica on Node1
        expect(4u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 move primary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 move secondary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 move secondary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 add primary 1", value))) << fatal;
    }

    void Cases::ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithTwoReplicas()
    {
        std::wstring testName = L"ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithTwoReplicas";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/110"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestServiceType", true, CreateMetrics(L"MyMetric/1.0/40/40")));

        // parent - Service1 - blocklisted Node0
        std::set<NodeId> blockList1;
        blockList1.insert(CreateNodeId(0));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType1"), std::move(blockList1)));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestServiceType1", true, CreateMetrics(L"MyMetric/1.0/40/40")));

        // child - Service2 - blocklisted Node1
        std::set<NodeId> blockList2;
        blockList2.insert(CreateNodeId(1));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType2"), std::move(blockList2)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestServiceType2", true, L"TestService1", CreateMetrics(L"MyMetric/1.0/20/20")));


        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L""),
            1,       // MinimumNodes == 0
            1));     // MaximumNodes == 1

        std::set<NodeId> blockList3;
        blockList3.insert(CreateNodeId(0));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType3"), std::move(blockList3)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService3",
            L"TestServiceType3",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/50/40")));

        std::set<NodeId> blockList4;
        blockList4.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType4"), std::move(blockList4)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService4",
            L"TestServiceType4",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/30/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService4"), 0, CreateReplicas(L""), 1));

        // first try just Creation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // verify that PLB couldn't place any replicas
        expect(0u == actionList.size()) << fatal;


        // try CreationWithMove with partial closure
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);

        expect(4u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 move primary 1=>2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 move primary 2=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add primary 2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"4 add primary 1", value))) << fatal;

    }

    void Cases::ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithOneReplica()
    {
        std::wstring testName = L"ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithOneReplica";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/110"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestServiceType", true, CreateMetrics(L"MyMetric/1.0/40/40")));

        // parent - Service1 - blocklisted Node0
        std::set<NodeId> blockList1;
        blockList1.insert(CreateNodeId(0));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType1"), std::move(blockList1)));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestServiceType1", true, CreateMetrics(L"MyMetric/1.0/40/40")));

        // child - Service2 - blocklisted Node1
        std::set<NodeId> blockList2;
        blockList2.insert(CreateNodeId(1));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType2"), std::move(blockList2)));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestServiceType2", true, L"TestService1", CreateMetrics(L"MyMetric/1.0/20/20")));


        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L""),
            1,       // MinimumNodes == 0
            1));     // MaximumNodes == 1

        std::set<NodeId> blockList3;
        blockList3.insert(CreateNodeId(0));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType3"), std::move(blockList3)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService3",
            L"TestServiceType3",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/50/40")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService4",
            L"TestServiceType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/30/30")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService4"), 0, CreateReplicas(L"P/2"), 0));

        // first try just Creation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        // verify that CreationWithMove made moves and placed replicas
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;

        expect(1u == CountIf(actionList, ActionMatch(L"3 move primary 2=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"4 move primary 2=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 move primary 1=>2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add primary 2", value))) << fatal;
    }

    void Cases::ImprovePlacementWithMoveWithSingleReplicaAndAffinity()
    {
        std::wstring testName = L"ImprovePlacementWithMoveWithSingleReplicaAndAffinity";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/60"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/80"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestServiceType", true, CreateMetrics(L"MyMetric/1.0/60/60")));

        // parent - Service1 - blocklisted Node0
        std::set<NodeId> blockList1;
        blockList1.insert(CreateNodeId(0));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType1"), std::move(blockList1)));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestServiceType1", true, CreateMetrics(L"MyMetric/1.0/40/40")));

        // child - Service
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestService2", L"TestServiceType", true, L"TestService1", CreateMetrics(L"MyMetric/1.0/30/30")));

        // service with blocklisted Node2
        std::set<NodeId> blockList3;
        blockList3.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType3"), std::move(blockList3)));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestServiceType3", true, CreateMetrics(L"MyMetric/1.0/50/50")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 1));

        // first try just Creation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;

        // verify that CreationWithMove with partial closure made moves and placed replicas
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 move primary 1=>2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add primary 2", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 add primary 1", value))) << fatal;
    }

    void Cases::ImprovePlacementWithMoveWithSingleReplicaAndScaleoutCount()
    {
        std::wstring testName = L"ImprovePlacementWithMoveWithSingleReplicaAndScaleoutCount";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/80"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/80"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/80"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestServiceType", true, CreateMetrics(L"MyMetric/1.0/20/20")));

        // parent - Service1 - blocklisted Node2
        std::wstring applicationName = wformatString("fabric:/{0}_Application", testName);
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            CreateApplicationCapacities(L""),
            1,       // MinimumNodes == 1
            1));     // MaximumNodes == 1

        std::set<NodeId> blockList1;
        blockList1.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType1"), std::move(blockList1)));
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService1",
            L"TestServiceType1",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/50/50")));

        plb.UpdateService(CreateServiceDescriptionWithApplication(
            L"TestService2",
            L"TestServiceType",
            std::wstring(applicationName),
            true,
            CreateMetrics(L"MyMetric/1.0/30/30")));

        std::set<NodeId> blockList3;
        blockList3.insert(CreateNodeId(1));
        blockList3.insert(CreateNodeId(2));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestServiceType3"), std::move(blockList3)));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestServiceType3", true, CreateMetrics(L"MyMetric/1.0/60/60")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService3"), 0, CreateReplicas(L""), 1));

        // first try just Creation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // verify that PLB could not place any replicas
        expect(0u == actionList.size()) << fatal;

        // verify that CreationWithMove with partial closure made moves and placed replicas
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 move primary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"2 add primary 1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"3 add primary 0", value))) << fatal;
    }

    void Cases::ImprovePlacementWithMovePreventTransientOverCommitNoMovement()
    {
        std::wstring testName = L"ImprovePlacementWithMovePreventTransientOverCommitNoMovement";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, true);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> nodeProp0;
        nodeProp0[L"Type"] = L"TypeA";
        std::map<std::wstring, std::wstring> nodeProp1;
        nodeProp1[L"Type"] = L"TypeB";

        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(0, L"MyMetric/100", std::move(nodeProp0)));
        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(1, L"MyMetric/100", std::move(nodeProp1)));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"MyMetric/1.0/100/100")));
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService1", L"TestType", true, L"Type == TypeA", CreateMetrics(L"MyMetric/1.0/100/100")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 1));

        // first try just Creation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // verify that PLB could not place any replicas
        expect(0u == actionList.size()) << fatal;

        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(0u == actionList.size()) << fatal;
    }

    void Cases::ImprovePlacementWithMovePreventTransientOverCommitCreateMovement()
    {
        std::wstring testName = L"ImprovePlacementWithMovePreventTransientOverCommitCreateMovement";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> nodeProp0;
        nodeProp0[L"Type"] = L"TypeA";
        std::map<std::wstring, std::wstring> nodeProp1;
        nodeProp1[L"Type"] = L"TypeB";

        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(0, L"MyMetric/100", std::move(nodeProp0)));
        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(1, L"MyMetric/100", std::move(nodeProp1)));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"MyMetric/1.0/100/100")));
        plb.UpdateService(CreateServiceDescriptionWithConstraint(L"TestService1", L"TestType", true, L"Type == TypeA", CreateMetrics(L"MyMetric/1.0/100/100")));


        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 1));

        // first try just Creation
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // verify that PLB could not place any replicas
        expect(0u == actionList.size()) << fatal;

        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 move primary 0=>1", value))) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"1 add primary 0", value))) << fatal;
    }

    void Cases::ImprovePlacementWithMoveBigTest()
    {
        std::wstring testName = L"ImprovePlacementWithMoveBigTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 1);
        PLBConfigScopeChange(ConstraintCheckEnabled, bool, false);
        PLBConfigScopeChange(LoadBalancingEnabled, bool, false);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PLBConfigScopeChange(PlacementSearchIterationsPerRound, int, 50);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 9; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/150"));
        }
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(9, L"MyMetric/200"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"MyMetric/1.0/10/10")));

        for (int i = 0; i < 10; i++)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(i), std::wstring(L"TestService"), 0,
                CreateReplicas(L"P/0, S/1, S/2, S/3, S/4, S/5, S/6, S/7, S/8, S/9"), 0));
        }


        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestTypeAffinity"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestServiceParent", L"TestTypeAffinity", true, CreateMetrics(L"MyMetric/1.0/30/30")));

        // child1 - Service
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestServiceChild1", L"TestTypeAffinity", true, L"TestServiceParent", CreateMetrics(L"MyMetric/1.0/20/20")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(10), std::wstring(L"TestServiceParent"), 0, CreateReplicas(L"P/0"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(11), std::wstring(L"TestServiceChild1"), 0, CreateReplicas(L"P/0"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        // child2 - Service
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestServiceChild2", L"TestTypeAffinity", true, L"TestServiceParent", CreateMetrics(L"MyMetric/1.0/15/15")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(12), std::wstring(L"TestServiceChild2"), 0, CreateReplicas(L""), 1));
        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->ClearMoveActions();

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // verify that PLB could not place any replicas
        expect(0u == actionList.size()) << fatal;

        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;
    }

    void Cases::UseHeuristicDuringPlacementIncomingLoadFallbackTest()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementFallbackTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 1.3));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.0));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("{0}/{1}",
                    defragMetric,
                    100
                )));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // One node is full, second node is half full
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(
            wformatString("Service1"),
            L"TestType",
            true,
            CreateMetrics(wformatString("{0}/{1}/{2}/{3}",
                defragMetric,
                1.0,
                100,
                50))));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            wformatString("Service1"),
            0,
            CreateReplicas(L"P/0, S/1"),
            0));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(0),
            std::move(FailoverUnitDescription(
                CreateGuid(0),
                wformatString("Service1"),
                0,
                CreateReplicas(L"P/0, S/1"),
                0))));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Create new replica with replica diff +3
        plb.UpdateService(CreateServiceDescription(
            wformatString("New_Service"),
            L"TestType",
            true,
            CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                defragMetric,
                1.0,
                1))));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            wformatString("New_Service"),
            0,
            CreateReplicas(L""),
            3));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(1),
            std::move(FailoverUnitDescription(
                CreateGuid(1),
                wformatString("New_Service"),
                0,
                CreateReplicas(L""),
                3))));

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are expecting that new replicas should be placed on second node,
        // but not all of them should respect heuristc funciton because second node isn't available for placement, but placement won't fail, it will fallback on other nodes
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 3) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < 4; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 1) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }
        expect(numOfEmptyNodes == 0) << fatal;
    }

    void Cases::UseHeuristicDuringPlacementHalfEmptySpaceFallbackTest()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementHalfEmptySpaceFallbackTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 0.0));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.5));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        for (int i = 0; i < 6; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("{0}/{1}",
                    defragMetric,
                    100
                )));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // Create new replicas which load is greater than capacity of three nodes
        // Incoming load is 500
        for (int i = 0; i < 50; i++)
        {
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                    defragMetric,
                    1.0,
                    10))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i + 1),
                wformatString("New_Service{0}", i),
                0,
                CreateReplicas(L""),
                1));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i + 1),
                std::move(FailoverUnitDescription(
                    CreateGuid(i + 1),
                    wformatString("New_Service{0}", i),
                    0,
                    CreateReplicas(L""),
                    1))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are expecting that incoming load of 300 shold be on three nodes, while incoming load of 200 are spread across three nodes
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 50) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        int fullNodes = 0;
        for (int i = 0; i < 6; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 1) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
            else if (queryResult.NodeLoadMetricInformation[0].NodeLoad == queryResult.NodeLoadMetricInformation[0].NodeCapacity)
            {
                fullNodes++;
            }
        }
        expect(numOfEmptyNodes == 0 && fullNodes == 3) << fatal;
    }

    void Cases::UseHeuristicDuringPlacementTestIncomingLoadFactor()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementTestIncomingLoadFactor";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 1.3));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.0));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                i,
                wformatString("dc0/r{0}", i%5),
                wformatString("{0}/{1}",
                defragMetric,
                100)));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // Two nodes are half full
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(
            wformatString("Service1"),
            L"TestType",
            true,
            CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
            defragMetric,
            1.0,
            50))));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            wformatString("Service1"),
            0,
            CreateReplicas(L"P/0, S/1"),
            0));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(0),
            std::move(FailoverUnitDescription(
            CreateGuid(0),
            wformatString("Service1"),
            0,
            CreateReplicas(L"P/0, S/1"),
            0))));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Create new replica load of 100 defrag metric
        for (int i = 0; i < 50; i++)
        {
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                defragMetric,
                1.0,
                1))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i+1),
                wformatString("New_Service{0}", i),
                0,
                CreateReplicas(L""),
                2));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i+1),
                std::move(FailoverUnitDescription(
                CreateGuid(i + 1),
                wformatString("New_Service{0}", i),
                0,
                CreateReplicas(L""),
                2))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are expecting that new replicas should occupy 2 half full and 1 new node
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 100) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        //Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < 10; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 1) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }
        expect(numOfEmptyNodes == 7) << fatal;
    }

    void Cases::UseHeuristicDuringPlacementHalfEmptySpace()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementHalfEmptySpace";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 0.0));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.5));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        // Create 5 nodes in cluster
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("{0}/{1}",
                    defragMetric,
                    100
                )));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(
            wformatString("Service1"),
            L"TestType",
            true,
            CreateMetrics(wformatString("{0}/{1}/{2}/{3}",
                defragMetric,
                1.0,
                100,
                50))));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            wformatString("Service1"),
            0,
            CreateReplicas(L"P/0"),
            0));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(0),
            std::move(FailoverUnitDescription(
                CreateGuid(0),
                wformatString("Service1"),
                0,
                CreateReplicas(L"P/0"),
                0))));

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are placing 10 new replicas, and two nodes out of four should be beneficial
        for (int i = 0; i < 5; i++)
        {
            // Create new replica with replica diff +2
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service_{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                    defragMetric,
                    1.0,
                    1))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i+1),
                wformatString("New_Service_{0}", i),
                0,
                CreateReplicas(L""),
                2));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i+1),
                std::move(FailoverUnitDescription(
                    CreateGuid(i + 1),
                    wformatString("New_Service_{0}", i),
                    0,
                    CreateReplicas(L""),
                    2))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are expecting that new replicas should be placed on three nodes
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 10) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < 5; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 1) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }
        expect(numOfEmptyNodes == 2) << fatal;
    }

    void Cases::UseHeuristicDuringPlacementWithBothParameters1()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementWithBothParameters";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 1.0));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.5));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        // Create 10 nodes in cluster
        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("{0}/{1}",
                    defragMetric,
                    100
                )));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // We are placing 30 new replicas, half of all the nodes are beneficial
        for (int i = 0; i < 15; i++)
        {
            // Create new replica with replica diff +2
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service_{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                    defragMetric,
                    1.0,
                    10))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i),
                wformatString("New_Service_{0}", i),
                0,
                CreateReplicas(L""),
                2));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i),
                std::move(FailoverUnitDescription(
                    CreateGuid(i),
                    wformatString("New_Service_{0}", i),
                    0,
                    CreateReplicas(L""),
                    2))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are expecting that new replicas should be placed on five nodes
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 30) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < 10; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 1) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }
        expect(numOfEmptyNodes == 5) << fatal;
    }

    void Cases::UseHeuristicDuringPlacementWithBothParameters2()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementWithBothParameters2";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 2.0));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.5));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        // Create 10 nodes in cluster
        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("{0}/{1}",
                    defragMetric,
                    100
                )));
        }

        plb.ProcessPendingUpdatesPeriodicTask();
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // We are placing 30 new replicas, 6/10 nodes are benefical -> max(2.0*300, 500) = 600
        for (int i = 0; i < 15; i++)
        {
            // Create new replica with replica diff +2
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service_{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                    defragMetric,
                    1.0,
                    10))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i),
                wformatString("New_Service_{0}", i),
                0,
                CreateReplicas(L""),
                2));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i),
                std::move(FailoverUnitDescription(
                    CreateGuid(i),
                    wformatString("New_Service_{0}", i),
                    0,
                    CreateReplicas(L""),
                    2))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are expecting that new replicas should be on 6 beneficial nodes
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 30) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < 10; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 1) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }
        expect(numOfEmptyNodes == 4) << fatal;
    }

    void Cases::PlacementWithoutHeuristicAndDefragOn()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementWithBothParameters";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        // Turn off heuristcs
        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        // Create 10 nodes in cluster
        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("{0}/{1}",
                    defragMetric,
                    100
                )));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        // We are placing 100 new replicas, there are no beneficial target nodes as we don't use heuristic
        for (int i = 0; i < 50; i++)
        {
            // Create new service with replica diff +2
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service_{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                    defragMetric,
                    1.0,
                    1))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i),
                wformatString("New_Service_{0}", i),
                0,
                CreateReplicas(L""),
                2));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i),
                std::move(FailoverUnitDescription(
                    CreateGuid(i),
                    wformatString("New_Service_{0}", i),
                    0,
                    CreateReplicas(L""),
                    2))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // As heuristic is turned off, we are expecting that new replicas should be placed on every nodes
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 100) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < 10; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 1) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }
        expect(numOfEmptyNodes == 0) << fatal;
    }

    void Cases::PlacementWithoutHeuristictWithMixedMetrics()
    {
        std::wstring testName = L"PlacementWithoutHeuristictWithMixedMetrics";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        std::wstring balancingMetric1 = L"BalancingMetric1";
        std::wstring balancingMetric2 = L"BalancingMetric2";

        // Turn off heuristcs
        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        // Create 10 nodes in cluster
        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("{0}/{1}",
                    defragMetric,
                    100
                )));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // We are placing 100 new replicas, there are no beneficial target nodes as we don't use heuristic
        for (int i = 0; i < 50; i++)
        {
            // Create new replica with replica diff +2
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service_{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{3}/{4}/{4}, {1}/{3}/{4}/{4}, {2}/{3}/{4}/{4}",
                    defragMetric,
                    balancingMetric1,
                    balancingMetric2,
                    1.0,
                    1))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i),
                wformatString("New_Service_{0}", i),
                0,
                CreateReplicas(L""),
                2));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i),
                std::move(FailoverUnitDescription(
                    CreateGuid(i),
                    wformatString("New_Service_{0}", i),
                    0,
                    CreateReplicas(L""),
                    2))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // As heuristic is turned off, we are expecting that new replicas should be placed on every nodes
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 100) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < 10; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 3) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }
        expect(numOfEmptyNodes == 0) << fatal;
    }

    void Cases::UseHeuristicDuringPlacementWithMixedMetrics()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementWithMixedMetrics";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        std::wstring balancingMetric1 = L"BalancingMetric1";
        std::wstring balancingMetric2 = L"BalancingMetric2";

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair<>(defragMetric, 0.25));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        // Create 10 nodes in cluster
        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("{0}/{1}",
                    defragMetric,
                    100
                )));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // We are placing 20 new replicas, quarter of all the nodes are beneficial
        for (int i = 0; i < 10; i++)
        {
            // Create new replica with replica diff +2
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service_{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{3}/{4}/{4}, {1}/{3}/{4}/{4}, {2}/{3}/{4}/{4}",
                    defragMetric,
                    balancingMetric1,
                    balancingMetric2,
                    1.0,
                    10))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i),
                wformatString("New_Service_{0}", i),
                0,
                CreateReplicas(L""),
                2));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i),
                std::move(FailoverUnitDescription(
                    CreateGuid(i),
                    wformatString("New_Service_{0}", i),
                    0,
                    CreateReplicas(L""),
                    2))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are expecting that new replicas should be placed the three nodes
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 20) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < 10; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 3) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }
        expect(numOfEmptyNodes == 7) << fatal;
    }

    void Cases::UseHeuristicDuringPlacementWithBlockListedNodes()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementWithBlockListedNodes";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 1.0));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.5));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        // Create 10 nodes in cluster
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("DefragMetric/100")
            ));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        std::set<NodeId> blockList;
        blockList.insert(CreateNodeId(1));
        blockList.insert(CreateNodeId(2));
        blockList.insert(CreateNodeId(3));
        blockList.insert(CreateNodeId(4));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::move(blockList)));

        // We are placing 10 new replicas, quarter of all the nodes are beneficial
        for (int i = 0; i < 10; i++)
        {
            // Create new replica with replica diff +2
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service_{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                    defragMetric,
                    1.0,
                    10))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i),
                wformatString("New_Service_{0}", i),
                0,
                CreateReplicas(L""),
                1));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i),
                std::move(FailoverUnitDescription(
                    CreateGuid(i),
                    wformatString("New_Service_{0}", i),
                    0,
                    CreateReplicas(L""),
                    1))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are expecting that new replicas should be placed the only avaliable node
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 10) << fatal;
        for (int i = 0; i < 10; i++)
        {
            expect(ActionMatch(actionList[i], wformatString(L"{0} add primary 0", i))) << fatal;
        }
    }

    void Cases::UseHeuristicDuringPlacementWithLocalDomains()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementWithLocalDomains";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"Metric2";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 1.2));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.0));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        // Create 10 nodes in cluster
        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("Metric0/100,Metric1/110,Metric2/120,Metric3/130,Metric4/140,Metric5/150,Metric6/160")
                ));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // Create first service with two partitions
        plb.UpdateService(CreateServiceDescription(
            wformatString("New_Service_1"),
            L"TestType",
            true,
            CreateMetrics(L"Metric0/1.0/10/10,Metric1/1.0/10/10,Metric2/1.0/20/20,Metric3/1.0/10/10,Metric4/1.0/10/10,Metric5/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1),
            wformatString("New_Service_1"),
            0,
            CreateReplicas(L"P/0, S/1, S/2"),
            0));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(1),
            std::move(FailoverUnitDescription(
                CreateGuid(1),
                wformatString("New_Service_1"),
                0,
                CreateReplicas(L"P/0, S/1, S/2"),
                0))));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2),
            wformatString("New_Service_1"),
            0,
            CreateReplicas(L"P/0, S/1, S/2"),
            0));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(2),
            std::move(FailoverUnitDescription(
                CreateGuid(2),
                wformatString("New_Service_1"),
                0,
                CreateReplicas(L"P/0, S/1, S/2"),
                0))));

        // Create second service with two partitions
        plb.UpdateService(CreateServiceDescription(
            wformatString("New_Service_2"),
            L"TestType",
            true,
            CreateMetrics(L"Metric3/1.0/10/10,Metric2/1.0/20/20,Metric5/1.0/10/10,Metric6/1.0/10/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3),
            wformatString("New_Service_2"),
            0,
            CreateReplicas(L"P/5, S/6, S/7"),
            0));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(3),
            std::move(FailoverUnitDescription(
                CreateGuid(3),
                wformatString("New_Service_2"),
                0,
                CreateReplicas(L"P/5, S/6, S/7"),
                0))));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4),
            wformatString("New_Service_2"),
            0,
            CreateReplicas(L"P/5, S/6, S/7"),
            0));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(4),
            std::move(FailoverUnitDescription(
                CreateGuid(4),
                wformatString("New_Service_2"),
                0,
                CreateReplicas(L"P/5, S/6, S/7"),
                0))));

        // Create two additionall services

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(5),
            wformatString("New_Service_1"),
            0,
            CreateReplicas(L""),
            1));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(5),
            std::move(FailoverUnitDescription(
                CreateGuid(5),
                wformatString("New_Service_1"),
                0,
                CreateReplicas(L""),
                1))));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(6),
            wformatString("New_Service_2"),
            0,
            CreateReplicas(L""),
            1));

        fm_->FuMap.insert(std::make_pair<>(CreateGuid(6),
            std::move(FailoverUnitDescription(
                CreateGuid(6),
                wformatString("New_Service_2"),
                0,
                CreateReplicas(L""),
                1))));

        plb.ProcessPendingUpdatesPeriodicTask();

        // We are placing 20 new replicas, half of all the nodes are beneficial
        for (int i = 7; i < 17; i++)
        {
            // Create new replica with replica diff +3
            plb.UpdateService(CreateServiceDescription(
                wformatString("New_Service_{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("Metric0/1.0/10/10,Metric1/1.0/10/10,Metric2/1.0/15/15,Metric3/1.0/10/10,Metric4/1.0/10/10,Metric5/1.0/10/10,Metric6/1.0/10/10"))));

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i),
                wformatString("New_Service_{0}", i),
                0,
                CreateReplicas(L""),
                2));

            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i),
                std::move(FailoverUnitDescription(
                    CreateGuid(i),
                    wformatString("New_Service_{0}", i),
                    0,
                    CreateReplicas(L""),
                    2))));
        }

        // We are expecting that new replicas should be placed on seven nodes
        // as 0.6% of free space should consider those nodes for all domains
        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == 22) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        // Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < 10; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 7) << fatal;
            if (queryResult.NodeLoadMetricInformation[2].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }
        expect(numOfEmptyNodes == 4) << fatal;
    }

    void Cases::UseHeuristicDuringPlacementWithCheckAffinityForUpgrade()
    {
        // Basic test for CheckAffinityForUpgradePlacement:
        // Parent will be in upgrade and will have +1 replica difference, child will not have it set.
        // Expectation is that we add one replica for parent and move child
        std::wstring testName = L"UseHeuristicDuringPlacementWithCheckAffinityForUpgrade";
        Trace.WriteInfo("PLBUpgradeTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MaxSimulatedAnnealingIterations, int, 0);

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 1.5));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.0));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(CheckAffinityForUpgradePlacement, bool, true);
        FailoverConfigScopeChange(IsSingletonReplicaMoveAllowedDuringUpgradeEntry, bool, true);

        // Create 10 nodes in cluster
        for (int i = 0; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
                i,
                wformatString("dc0/r{0}", i),
                wformatString("{0}", i),
                wformatString("DefragMetric/100")
            ));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring parentType = wformatString("{0}_ParentType", testName);
        std::wstring childType = wformatString("{0}_ChildType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(parentType), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(childType), std::set<NodeId>()));

        std::wstring parentService = wformatString("{0}_ParentService", testName);
        std::wstring childService = wformatString("{0}_ChildService", testName);
        plb.UpdateService(CreateServiceDescription(parentService, parentType, true, CreateMetrics(L"DefragMetric/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, false));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(childService, childType, true, parentService, CreateMetrics(L"DefragMetric/1.0/10/10"), false, 1, false));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(parentService), 0, CreateReplicas(L"P/0/LI"), 1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(childService), 0, CreateReplicas(L"P/0"), 0, upgradingFlag_));

        // Create one service on node 1 with load 60, so this node have 40 free capacity of DefragMetric
        std::wstring testType = wformatString("{0}_TestType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring testService = wformatString("{0}_TestService", testName);
        plb.UpdateService(CreateServiceDescription(testService, testType, true, CreateMetrics(L"DefragMetric/1.0/60/0"), FABRIC_MOVE_COST_LOW, false, 1, false));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(testService), 0, CreateReplicas(L"P/1"), 0));

        // Expectation is that heuristic suggests node 1 as it have enough free space for incoming replicas
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"1 move primary 0=>1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 1", value))) << fatal;
    }

    void Cases::PromoteAndDrop()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "PromoteAndDrop");
        FailoverConfigScopeChange(IsSingletonReplicaMoveAllowedDuringUpgradeEntry, bool, true);
        fm_->Clear();
        fm_->Load();

        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 3; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, std::vector<ServiceMetric>(), FABRIC_MOVE_COST_LOW, false, 1));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0/I,S/1"), -1, upgradingFlag_));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"P/0,S/1/L"), -1, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        //plb should drop extra replicas even if we have I or L flag
        expect(2u == actionList.size()) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"0|1 drop secondary 1", value))) << fatal;
    }

    void Cases::PlacementWithFaultDomainAndPlacementConstraintNodeSetTest()
    {
        // Testing scenario covers when faultdomain candidate count is much less than the total node count
        std::wstring testName = L"PlacementWithFaultDomainAndPlacementConstraintNodeSetTest";
        Trace.WriteInfo("PLBUpgradeTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> ValidProperties;
        ValidProperties.insert(std::make_pair(L"NodeType", L"OK"));
        std::map<std::wstring, std::wstring> InvalidProperties;
        InvalidProperties.insert(std::make_pair(L"NodeType", L"NotOK"));

        const int nodeCount = 100;
        const int udCount = 5;
        const int fdCount = 5;

        int i = 0;
        for (; i < nodeCount - fdCount*2; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, wformatString("{0}", i % fdCount), wformatString("{0}", i % udCount), std::map<std::wstring, std::wstring>(InvalidProperties)));
        }

        for (; i < nodeCount + 1; i++)
        {
            // Make sure the number of valid nodes is greater than the number of domain to kick in FilterbyDomain logic
            plb.UpdateNode(CreateNodeDescription(i, wformatString("{0}", i % fdCount), wformatString("{0}", i % udCount), std::map<std::wstring, std::wstring>(ValidProperties)));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::wstring testService = L"TestService";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(testService, L"TestType", true, L"NodeType==OK"));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(testService), 0, CreateReplicas(wformatString("P/{0}", nodeCount)), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
    }

    void Cases::PlacementRespectBalancingScoreTargetUnderloadedNodes()
    {
        // Create a cluster state with nodes having various loads
        // Set the desired number of nodes
        // Try to create some new services
        // Verify that the new services are placed on underloaded non-empty nodes (the lowest 2 are needed in this test)

        std::wstring testName = L"PlacementRespectBalancingScoreTargetUnderloadedNodes";
        Trace.WriteInfo("PLBConstraintCheckTestSource", "{0}", testName);

        std::wstring metric = L"CPU";

        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(metric, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyBoolValueMap scopedDefragMetricMap;
        scopedDefragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationScopedAlgorithmEnabled, PLBConfig::KeyBoolValueMap, scopedDefragMetricMap);

        // Change defrag triggering mechanism to not distribuite empty nodes
        PLBConfig::KeyIntegerValueMap defragmentationEmptyNodeDistributionPolicy;
        defragmentationEmptyNodeDistributionPolicy.insert(std::make_pair(metric, Metric::DefragDistributionType::NumberOfEmptyNodes));
        PLBConfigScopeChange(DefragmentationEmptyNodeDistributionPolicy,
            PLBConfig::KeyIntegerValueMap,
            defragmentationEmptyNodeDistributionPolicy);

        int numberOfNodesRequested = 4;
        PLBConfig::KeyDoubleValueMap defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold;
        defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold.insert(std::make_pair(metric, numberOfNodesRequested));
        PLBConfigScopeChange(DefragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold,
            PLBConfig::KeyDoubleValueMap,
            defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold);

        PLBConfig::KeyIntegerValueMap placementStrategy;
        placementStrategy.insert(std::make_pair(metric, 1));
        PLBConfigScopeChange(PlacementStrategy,
            PLBConfig::KeyIntegerValueMap,
            placementStrategy);

        PLBConfig::KeyDoubleValueMap scopedDefragEmptyWeight;
        scopedDefragEmptyWeight.insert(std::make_pair(metric, 0.5));
        PLBConfigScopeChange(DefragmentationEmptyNodeWeight, PLBConfig::KeyDoubleValueMap, scopedDefragEmptyWeight);

        PLBConfig::KeyDoubleValueMap placementIncomingLoadFactor;
        placementIncomingLoadFactor.insert(std::make_pair(metric, 1.4));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor, PLBConfig::KeyDoubleValueMap, placementIncomingLoadFactor);

        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(UseMoveCostReports, bool, true);
        PLBConfigScopeChange(EnableClusterSpecificInitialTemperature, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        const int nodeCount = 10;
        for (int i = 0; i < nodeCount; ++i)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        int serviceCount = 20;
        int count = 0;
        for (int i = 0; i < serviceCount; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
            fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0)));
        }

        // Fill nodes 1,2,3,4,5 with 85,65,45,25,5 load, respectufully
        for (int i = 1; i < 6; ++i)
        {
            for (int j = 0; j < (5 - i) * 4 + 1; ++j, ++count)
            {
                std::wstring serviceName = wformatString("TestService{0}", count);
                plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
                fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0)));
            }
        }

        for (int i = 0; i < 8; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("")), 1));
            fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("", i)), 0)));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        plb.Refresh(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;
        expect(8 == CountIf(actionList, ActionMatch(L"* add primary 4|5", value))) << fatal;
    }

    void Cases::PlacementRespectBalancingScoreWithBalancingPlacementPolicy()
    {
        // Create a cluster state with nodes having various loads
        // Set the desired number of nodes
        // Try to create some new services
        // Verify that the new services are placed on least loaded non-empty nodes

        std::wstring testName = L"PlacementRespectBalancingScoreWithBalancingPlacementPolicy";
        Trace.WriteInfo("PLBConstraintCheckTestSource", "{0}", testName);

        std::wstring metric = L"CPU";

        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(metric, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyBoolValueMap scopedDefragMetricMap;
        scopedDefragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationScopedAlgorithmEnabled, PLBConfig::KeyBoolValueMap, scopedDefragMetricMap);

        // Change defrag triggering mechanism to not distribuite empty nodes
        PLBConfig::KeyIntegerValueMap defragmentationEmptyNodeDistributionPolicy;
        defragmentationEmptyNodeDistributionPolicy.insert(std::make_pair(metric, Metric::DefragDistributionType::NumberOfEmptyNodes));
        PLBConfigScopeChange(DefragmentationEmptyNodeDistributionPolicy,
            PLBConfig::KeyIntegerValueMap,
            defragmentationEmptyNodeDistributionPolicy);

        int numberOfNodesRequested = 4;
        PLBConfig::KeyDoubleValueMap defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold;
        defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold.insert(std::make_pair(metric, numberOfNodesRequested));
        PLBConfigScopeChange(DefragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold,
            PLBConfig::KeyDoubleValueMap,
            defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold);

        PLBConfig::KeyIntegerValueMap placementStrategy;
        placementStrategy.insert(std::make_pair(metric, 1));
        PLBConfigScopeChange(PlacementStrategy,
            PLBConfig::KeyIntegerValueMap,
            placementStrategy);

        PLBConfig::KeyDoubleValueMap scopedDefragEmptyWeight;
        scopedDefragEmptyWeight.insert(std::make_pair(metric, 0.5));
        PLBConfigScopeChange(DefragmentationEmptyNodeWeight, PLBConfig::KeyDoubleValueMap, scopedDefragEmptyWeight);

        PLBConfig::KeyDoubleValueMap placementIncomingLoadFactor;
        placementIncomingLoadFactor.insert(std::make_pair(metric, 1.4));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor, PLBConfig::KeyDoubleValueMap, placementIncomingLoadFactor);

        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(UseMoveCostReports, bool, true);
        PLBConfigScopeChange(EnableClusterSpecificInitialTemperature, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        const int nodeCount = 10;
        for (int i = 0; i < nodeCount; ++i)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        int serviceCount = 20;
        int count = 0;
        for (int i = 0; i < serviceCount; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
        }

        // Fill nodes 1,2,3,4,5 with 85,65,45,25,5 load, respectufully
        for (int i = 1; i < 6; ++i)
        {
            for (int j = 0; j < (5 - i) * 4 + 1; ++j, ++count)
            {
                std::wstring serviceName = wformatString("TestService{0}", count);
                plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
            }
        }

        for (int i = 0; i < 8; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("")), 1));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        plb.Refresh(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;
        expect(8 == CountIf(actionList, ActionMatch(L"* add primary 4|5", value))) << fatal;
    }

    void Cases::PlacementRespectBalancingScoreWithPackingPlacementPolicy()
    {
        // Create a cluster state with nodes having various loads
        // Set the desired number of nodes
        // Try to create some new services
        // Verify that the new services are placed on most loaded nodes

        std::wstring testName = L"PlacementRespectBalancingScoreWithPackingPlacementPolicy";
        Trace.WriteInfo("PLBConstraintCheckTestSource", "{0}", testName);

        std::wstring metric = L"CPU";

        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(metric, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyBoolValueMap scopedDefragMetricMap;
        scopedDefragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationScopedAlgorithmEnabled, PLBConfig::KeyBoolValueMap, scopedDefragMetricMap);

        // Change defrag triggering mechanism to not distribuite empty nodes
        PLBConfig::KeyIntegerValueMap defragmentationEmptyNodeDistributionPolicy;
        defragmentationEmptyNodeDistributionPolicy.insert(std::make_pair(metric, Metric::DefragDistributionType::NumberOfEmptyNodes));
        PLBConfigScopeChange(DefragmentationEmptyNodeDistributionPolicy,
            PLBConfig::KeyIntegerValueMap,
            defragmentationEmptyNodeDistributionPolicy);

        int numberOfNodesRequested = 4;
        PLBConfig::KeyDoubleValueMap defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold;
        defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold.insert(std::make_pair(metric, numberOfNodesRequested));
        PLBConfigScopeChange(DefragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold,
            PLBConfig::KeyDoubleValueMap,
            defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold);

        PLBConfig::KeyIntegerValueMap placementStrategy;
        placementStrategy.insert(std::make_pair(metric, 3));
        PLBConfigScopeChange(PlacementStrategy,
            PLBConfig::KeyIntegerValueMap,
            placementStrategy);

        PLBConfig::KeyDoubleValueMap scopedDefragEmptyWeight;
        scopedDefragEmptyWeight.insert(std::make_pair(metric, 1));
        PLBConfigScopeChange(DefragmentationEmptyNodeWeight, PLBConfig::KeyDoubleValueMap, scopedDefragEmptyWeight);

        PLBConfig::KeyDoubleValueMap placementIncomingLoadFactor;
        placementIncomingLoadFactor.insert(std::make_pair(metric, 1.4));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor, PLBConfig::KeyDoubleValueMap, placementIncomingLoadFactor);

        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(UseMoveCostReports, bool, true);
        PLBConfigScopeChange(EnableClusterSpecificInitialTemperature, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        const int nodeCount = 10;
        for (int i = 0; i < nodeCount; ++i)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        int serviceCount = 20;
        int count = 0;
        for (int i = 0; i < serviceCount; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
        }

        // Fill nodes 1,2,3,4,5 with 85,65,45,25,5 load, respectufully
        for (int i = 1; i < 6; ++i)
        {
            for (int j = 0; j < (5 - i) * 4 + 1; ++j, ++count)
            {
                std::wstring serviceName = wformatString("TestService{0}", count);
                plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
            }
        }

        for (int i = 0; i < 8; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("")), 1));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        plb.Refresh(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;
        expect(8 == CountIf(actionList, ActionMatch(L"* add primary 1|2|3", value))) << fatal;
    }

    void Cases::PlacementRespectBalancingScoreWithNoPreferencePlacementPolicy()
    {
        // Create a cluster state with nodes having various loads
        // Set the desired number of nodes
        // Try to create some new services
        // Verify that the new services are placed on non-empty nodes

        std::wstring testName = L"PlacementRespectBalancingScoreWithNoPreferencePlacementPolicy";
        Trace.WriteInfo("PLBConstraintCheckTestSource", "{0}", testName);

        std::wstring metric = L"CPU";

        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(metric, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyBoolValueMap scopedDefragMetricMap;
        scopedDefragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationScopedAlgorithmEnabled, PLBConfig::KeyBoolValueMap, scopedDefragMetricMap);

        // Change defrag triggering mechanism to not distribuite empty nodes
        PLBConfig::KeyIntegerValueMap defragmentationEmptyNodeDistributionPolicy;
        defragmentationEmptyNodeDistributionPolicy.insert(std::make_pair(metric, Metric::DefragDistributionType::NumberOfEmptyNodes));
        PLBConfigScopeChange(DefragmentationEmptyNodeDistributionPolicy,
            PLBConfig::KeyIntegerValueMap,
            defragmentationEmptyNodeDistributionPolicy);

        int numberOfNodesRequested = 4;
        PLBConfig::KeyDoubleValueMap defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold;
        defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold.insert(std::make_pair(metric, numberOfNodesRequested));
        PLBConfigScopeChange(DefragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold,
            PLBConfig::KeyDoubleValueMap,
            defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold);

        PLBConfig::KeyIntegerValueMap placementStrategy;
        placementStrategy.insert(std::make_pair(metric, 2));
        PLBConfigScopeChange(PlacementStrategy,
            PLBConfig::KeyIntegerValueMap,
            placementStrategy);

        PLBConfig::KeyDoubleValueMap scopedDefragEmptyWeight;
        scopedDefragEmptyWeight.insert(std::make_pair(metric, 0.5));
        PLBConfigScopeChange(DefragmentationEmptyNodeWeight, PLBConfig::KeyDoubleValueMap, scopedDefragEmptyWeight);

        PLBConfig::KeyDoubleValueMap placementIncomingLoadFactor;
        placementIncomingLoadFactor.insert(std::make_pair(metric, 1.4));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor, PLBConfig::KeyDoubleValueMap, placementIncomingLoadFactor);

        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(UseMoveCostReports, bool, true);
        PLBConfigScopeChange(EnableClusterSpecificInitialTemperature, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        const int nodeCount = 10;
        for (int i = 0; i < nodeCount; ++i)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        int serviceCount = 20;
        int count = 0;
        for (int i = 0; i < serviceCount; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
        }

        // Fill nodes 1,2,3,4,5 with 85,65,45,25,5 load, respectufully
        for (int i = 1; i < 6; ++i)
        {
            for (int j = 0; j < (5 - i) * 4 + 1; ++j, ++count)
            {
                std::wstring serviceName = wformatString("TestService{0}", count);
                plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
            }
        }

        for (int i = 0; i < 8; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("")), 1));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        plb.Refresh(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;
        expect(8 == CountIf(actionList, ActionMatch(L"* add primary 1|2|3|4|5", value))) << fatal;
    }

    void Cases::PlacementRespectBalancingScoreTargetUnderloadedNodesUnderHalfEmptySpace()
    {
        // Create a cluster state with nodes having various loads
        // Set the desired number of nodes
        // Try to create some new services
        // Verify that the new services are placed on underloaded non-empty nodes
        // Both configs are defined and used, empty space percent asks for more load and should be respected
        // Results in lowest 3 nodes being targetted for placement

        std::wstring testName = L"PlacementRespectBalancingScoreTargetUnderloadedNodesUnderHalfEmptySpace";
        Trace.WriteInfo("PLBConstraintCheckTestSource", "{0}", testName);

        std::wstring metric = L"CPU";

        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(metric, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyBoolValueMap scopedDefragMetricMap;
        scopedDefragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationScopedAlgorithmEnabled, PLBConfig::KeyBoolValueMap, scopedDefragMetricMap);

        // Change defrag triggering mechanism to not distribuite empty nodes
        PLBConfig::KeyIntegerValueMap defragmentationEmptyNodeDistributionPolicy;
        defragmentationEmptyNodeDistributionPolicy.insert(std::make_pair(metric, Metric::DefragDistributionType::NumberOfEmptyNodes));
        PLBConfigScopeChange(DefragmentationEmptyNodeDistributionPolicy,
            PLBConfig::KeyIntegerValueMap,
            defragmentationEmptyNodeDistributionPolicy);

        int numberOfNodesRequested = 4;
        PLBConfig::KeyDoubleValueMap defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold;
        defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold.insert(std::make_pair(metric, numberOfNodesRequested));
        PLBConfigScopeChange(DefragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold,
            PLBConfig::KeyDoubleValueMap,
            defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold);

        PLBConfig::KeyIntegerValueMap placementStrategy;
        placementStrategy.insert(std::make_pair(metric, 1));
        PLBConfigScopeChange(PlacementStrategy,
            PLBConfig::KeyIntegerValueMap,
            placementStrategy);

        PLBConfig::KeyDoubleValueMap scopedDefragEmptyWeight;
        scopedDefragEmptyWeight.insert(std::make_pair(metric, 0.5));
        PLBConfigScopeChange(DefragmentationEmptyNodeWeight, PLBConfig::KeyDoubleValueMap, scopedDefragEmptyWeight);

        PLBConfig::KeyDoubleValueMap placementIncomingLoadFactor;
        placementIncomingLoadFactor.insert(std::make_pair(metric, 1.4));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor, PLBConfig::KeyDoubleValueMap, placementIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementEmptySpacePercent;
        placementEmptySpacePercent.insert(std::make_pair(metric, 0.25));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent, PLBConfig::KeyDoubleValueMap, placementEmptySpacePercent);

        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(UseMoveCostReports, bool, true);
        PLBConfigScopeChange(EnableClusterSpecificInitialTemperature, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        const int nodeCount = 10;
        for (int i = 0; i < nodeCount; ++i)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        int serviceCount = 20;
        int count = 0;
        for (int i = 0; i < serviceCount; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
            fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0)));
        }

        // Fill nodes 1,2,3,4,5 with 85,65,45,25,5 load, respectufully
        for (int i = 1; i < 6; ++i)
        {
            for (int j = 0; j < (5 - i) * 4 + 1; ++j, ++count)
            {
                std::wstring serviceName = wformatString("TestService{0}", count);
                plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
                fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0)));
            }
        }

        for (int i = 0; i < 8; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("")), 1));
            fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("", i)), 0)));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        plb.Refresh(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;
        expect(8 == CountIf(actionList, ActionMatch(L"* add primary 3|4|5", value))) << fatal;
    }

    void Cases::PlacementRespectBalancingScoreTargetUnderloadedNodesOverHalfEmptySpace()
    {
        // Create a cluster state with nodes having various loads
        // Set the desired number of nodes
        // Try to create some new services
        // Verify that the new services are placed on underloaded non-empty nodes
        // Both configs are defined and used, incoming load factor asks for more load and should be respected
        // Results in lowest 4 nodes being targetted for placement

        std::wstring testName = L"PlacementRespectBalancingScoreTargetUnderloadedNodesOverHalfEmptySpace";
        Trace.WriteInfo("PLBConstraintCheckTestSource", "{0}", testName);

        std::wstring metric = L"CPU";

        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(metric, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyBoolValueMap scopedDefragMetricMap;
        scopedDefragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationScopedAlgorithmEnabled, PLBConfig::KeyBoolValueMap, scopedDefragMetricMap);

        // Change defrag triggering mechanism to not distribuite empty nodes
        PLBConfig::KeyIntegerValueMap defragmentationEmptyNodeDistributionPolicy;
        defragmentationEmptyNodeDistributionPolicy.insert(std::make_pair(metric, Metric::DefragDistributionType::NumberOfEmptyNodes));
        PLBConfigScopeChange(DefragmentationEmptyNodeDistributionPolicy,
            PLBConfig::KeyIntegerValueMap,
            defragmentationEmptyNodeDistributionPolicy);

        int numberOfNodesRequested = 4;
        PLBConfig::KeyDoubleValueMap defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold;
        defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold.insert(std::make_pair(metric, numberOfNodesRequested));
        PLBConfigScopeChange(DefragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold,
            PLBConfig::KeyDoubleValueMap,
            defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold);

        PLBConfig::KeyIntegerValueMap placementStrategy;
        placementStrategy.insert(std::make_pair(metric, 1));
        PLBConfigScopeChange(PlacementStrategy,
            PLBConfig::KeyIntegerValueMap,
            placementStrategy);

        PLBConfig::KeyDoubleValueMap scopedDefragEmptyWeight;
        scopedDefragEmptyWeight.insert(std::make_pair(metric, 0.5));
        PLBConfigScopeChange(DefragmentationEmptyNodeWeight, PLBConfig::KeyDoubleValueMap, scopedDefragEmptyWeight);

        PLBConfig::KeyDoubleValueMap placementIncomingLoadFactor;
        placementIncomingLoadFactor.insert(std::make_pair(metric, 1.4));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor, PLBConfig::KeyDoubleValueMap, placementIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementEmptySpacePercent;
        placementEmptySpacePercent.insert(std::make_pair(metric, 0.25));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent, PLBConfig::KeyDoubleValueMap, placementEmptySpacePercent);

        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(UseMoveCostReports, bool, true);
        PLBConfigScopeChange(EnableClusterSpecificInitialTemperature, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        const int nodeCount = 10;
        for (int i = 0; i < nodeCount; ++i)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        int serviceCount = 20;
        int count = 0;
        for (int i = 0; i < serviceCount; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
            fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0)));
        }

        // Fill nodes 1,2,3,4,5 with 85,65,45,25,5 load, respectufully
        for (int i = 1; i < 6; ++i)
        {
            for (int j = 0; j < (5 - i) * 4 + 1; ++j, ++count)
            {
                std::wstring serviceName = wformatString("TestService{0}", count);
                plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
                fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0)));
            }
        }

        for (int i = 0; i < 20; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("")), 1));
            fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("", i)), 0)));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        plb.Refresh(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(20u == actionList.size()) << fatal;
        expect(20 == CountIf(actionList, ActionMatch(L"* add primary 2|3|4|5", value))) << fatal;
    }

    void Cases::PlacementRespectBalancingScoreTargetUnderloadedNodesInfiniteCapacity()
    {
        // Create a cluster state with nodes having various loads
        // Set the desired number of nodes
        // Try to create some new services
        // Verify that the new services are placed on underloaded non-empty nodes (the lowest 2 are needed in this test)
        // Nodes with infinite capacities are always targetted
        // Results in lowest 2 nodes along with nodes with infinite capacities being targetted for placement

        std::wstring testName = L"PlacementRespectBalancingScoreTargetUnderloadedNodesInfiniteCapacity";
        Trace.WriteInfo("PLBConstraintCheckTestSource", "{0}", testName);

        std::wstring metric = L"CPU";

        PLBConfig::KeyDoubleValueMap globalWeights;
        globalWeights.insert(std::make_pair(metric, 1.0));
        PLBConfigScopeChange(GlobalMetricWeights, PLBConfig::KeyDoubleValueMap, globalWeights);

        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyBoolValueMap scopedDefragMetricMap;
        scopedDefragMetricMap.insert(std::make_pair(metric, true));
        PLBConfigScopeChange(DefragmentationScopedAlgorithmEnabled, PLBConfig::KeyBoolValueMap, scopedDefragMetricMap);

        // Change defrag triggering mechanism to not distribuite empty nodes
        PLBConfig::KeyIntegerValueMap defragmentationEmptyNodeDistributionPolicy;
        defragmentationEmptyNodeDistributionPolicy.insert(std::make_pair(metric, Metric::DefragDistributionType::NumberOfEmptyNodes));
        PLBConfigScopeChange(DefragmentationEmptyNodeDistributionPolicy,
            PLBConfig::KeyIntegerValueMap,
            defragmentationEmptyNodeDistributionPolicy);

        int numberOfNodesRequested = 4;
        PLBConfig::KeyDoubleValueMap defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold;
        defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold.insert(std::make_pair(metric, numberOfNodesRequested));
        PLBConfigScopeChange(DefragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold,
            PLBConfig::KeyDoubleValueMap,
            defragmentationMetricsPercentOrNumberOfEmptyNodesTriggeringThreshold);

        PLBConfig::KeyIntegerValueMap placementStrategy;
        placementStrategy.insert(std::make_pair(metric, 1));
        PLBConfigScopeChange(PlacementStrategy,
            PLBConfig::KeyIntegerValueMap,
            placementStrategy);

        PLBConfig::KeyDoubleValueMap scopedDefragEmptyWeight;
        scopedDefragEmptyWeight.insert(std::make_pair(metric, 1.0));
        PLBConfigScopeChange(DefragmentationEmptyNodeWeight, PLBConfig::KeyDoubleValueMap, scopedDefragEmptyWeight);

        PLBConfig::KeyDoubleValueMap placementIncomingLoadFactor;
        placementIncomingLoadFactor.insert(std::make_pair(metric, 1.4));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor, PLBConfig::KeyDoubleValueMap, placementIncomingLoadFactor);

        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(UseMoveCostReports, bool, true);
        PLBConfigScopeChange(EnableClusterSpecificInitialTemperature, bool, true);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        const int infiniteCapacityNodeCount = 2;
        const int nodeCount = 10;
        for (int i = 0; i < nodeCount; ++i)
        {
            if (i < infiniteCapacityNodeCount)
            {
                plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L""));
            }
            else
            {
                plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"CPU/100"));
            }
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        int serviceCount = 20;
        int count = 0;
        for (int i = 0; i < serviceCount; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0));
            fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(L"P/0"), 0)));
        }

        // Fill nodes 1,2,3,4,5 with 85,65,45,25,5 load, respectufully
        for (int i = 1; i < 6; ++i)
        {
            for (int j = 0; j < (5 - i) * 4 + 1; ++j, ++count)
            {
                std::wstring serviceName = wformatString("TestService{0}", count);
                plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
                plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0));
                fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("P/{0}", i)), 0)));
            }
        }

        for (int i = 0; i < 8; ++i, ++count)
        {
            std::wstring serviceName = wformatString("TestService{0}", count);
            plb.UpdateService(CreateServiceDescription(serviceName, L"TestType", true, CreateMetrics(L"CPU/1.0/5/5")));
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("")), 1));
            fm_->FuMap.insert(std::make_pair(CreateGuid(count), FailoverUnitDescription(CreateGuid(count), std::wstring(serviceName), 0, CreateReplicas(wformatString("", i)), 0)));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        StopwatchTime now = Stopwatch::Now();
        plb.Refresh(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(8u == actionList.size()) << fatal;
        expect(8 == CountIf(actionList, ActionMatch(L"* add primary 0|1|4|5", value))) << fatal;
    }

    void Cases::PrimaryReplicaMoveInUpgrade()
    {
        Trace.WriteInfo("PLBConstraintCheckTestSource", "PrimaryReplicaMoveInUpgrade");
        PLBConfigScopeChange(AllowConstraintCheckFixesDuringApplicationUpgrade, bool, true);
        PLBConfigScopeChange(MoveParentToFixAffinityViolation, bool, true);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/60"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/60"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/60"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType0"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType0", true, CreateMetrics(L"M1/1.0/50/30")));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(
            L"TestService1",
            L"TestType1",
            true,
            L"TestService0",
            CreateMetrics(L"M1/1.0/50/30")));

        Reliability::FailoverUnitFlags::Flags upgradingFlag;
        upgradingFlag.SetUpgrading(true);

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0/V, S/1/LJ"), 1, upgradingFlag));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3"), 0));
        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add secondary 2", value))) << fatal;
        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now() + Common::TimeSpan::FromSeconds(3600));

        std::vector<std::wstring> actionList1 = GetActionListString(fm_->MoveActions);
        expect(1 == CountIf(actionList1, ActionMatch(L"1 move primary 3=>1", value))) << fatal;

        // Initial placement:
        // Nodes:  |   N0(M1:60)   |   N1(M1:100)   |   N2(M1:60)  |    N3(M1:60)   |
        // Parent: |       P       |       S        |              |                |
        // Child:  |               |                |              |       P        |
        // Other:  |               |                |              |                |
    }

    void Cases::BatchPlacementTest1()
    {
        std::wstring testName = L"BatchPlacementTest1";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PLBConfigScopeChange(PlacementReplicaCountPerBatch, int, 8);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        const int nodeCount = 100;
        const int partitionCount = 9;
        const int instanceCount = 5;
        const int fdCount = 10;
        const int udCount = 10;

        for (int i = 0; i < nodeCount + 1; i++)
        {
            plb.UpdateNode(
                CreateNodeDescriptionWithDomainsAndCapacity(i, wformatString("{0}", i % fdCount), wformatString("{0}", i % udCount), L""));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring testType = wformatString("{0}_Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        int fuId = 0;

        // Service 1 need batch placment, but service 2 doesn't.
        std::wstring serviceName1 = wformatString("{0}_Service1", testName);
        plb.UpdateService(CreateServiceDescription(serviceName1, testType, false, CreateMetrics(L"MyMetric1/1.0/0/0")));
        std::wstring serviceName2 = wformatString("{0}_Service2", testName);
        plb.UpdateService(CreateServiceDescription(serviceName2, testType, false, CreateMetrics(L"MyMetric2/1.0/0/0")));

        for (int j = 0; j < partitionCount; j++)
        {
            plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(fuId), std::wstring(serviceName1), 0, CreateReplicas(L""), instanceCount));

            fm_->FuMap.insert(std::make_pair<>(
                CreateGuid(fuId),
                std::move(FailoverUnitDescription(CreateGuid(fuId), std::wstring(serviceName1), 0, CreateReplicas(L""), instanceCount))));

            fuId++;
        }

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(fuId), std::wstring(serviceName2), 0, CreateReplicas(L""), instanceCount));

        fm_->FuMap.insert(std::make_pair<>(
            CreateGuid(fuId),
            std::move(FailoverUnitDescription(CreateGuid(fuId), std::wstring(serviceName2), 0, CreateReplicas(L""), instanceCount))));

        fuId++;

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(50u == actionList.size()) << fatal;

        // 1 batch from the second service domain
        // 5 batches from the first service domain
        if (!PLBConfig::GetConfig().UseRGInBoost && !PLBConfig::GetConfig().UseAppGroupsInBoost)
        {
            expect(6u == fm_->numberOfUpdatesFromPLB) << fatal;
        }

        fm_->Clear();

        // Refresh again and the scheduler action should be no action
        fm_->RefreshPLB(StopwatchTime::MaxValue);
        actionList = GetActionListString(fm_->MoveActions);
        expect(0 == actionList.size()) << fatal;
    }

    void Cases::PlacementWithUpgradeCompletedUDsRelaxTest1()
    {
        // The scenario is to block placement of service by already upgraded UDs and capacity
        // With RelaxConstraintForPlacement TRUE, the replica should be placed by relaxed the constraints

        std::wstring testName = L"PlacementWithUpgradeCompletedUDsRelaxTest1";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
            0, L"", L"UD0", L"M1/10"));
        plb.UpdateNode(CreateNodeDescriptionWithDomainsAndCapacity(
            1, L"", L"UD0", L"M1/10"));

        for (int i = 2; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString("UD{0}", int(i / 2))));
        }

        std::wstring applicationName = wformatString("{0}_Application", testName);
        std::set<std::wstring> completedUDs;
        completedUDs.insert(L"UD0");

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            applicationName,
            0,  // MinimumNodes
            0,  // MaximumNodes
            CreateApplicationCapacities(L""),
            true,
            std::move(completedUDs)
            ));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestServiceWithApp", L"TestType", applicationName, true, CreateMetrics(L"M1/1/20/20")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestServiceWithApp"), 0, CreateReplicas(L""), 1));

        plb.UpdateService(CreateServiceDescription(L"TestService", L"TestType", true, CreateMetrics(L"M1/1/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));

        {
            PLBConfigScopeChange(RelaxConstraintForPlacement, bool, true);

            fm_->RefreshPLB(Stopwatch::Now());
            std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

            // For partition 0, replica should be placed in UD1 since it is in completed UD, but it will violate capacity
            // After relaxed run, it partition 0 should be placed in other UDs
            expect(2u == actionList.size()) << fatal;
            expect(1 == CountIf(actionList, ActionMatch(L"0 add * *", value))) << fatal;
        }

    }

    void Cases::PlacementWithUpgradeCompletedUDsRelaxTest2()
    {
        // The scenario is to make sure the relaxed placement won't cause unexpected affinity violations

        std::wstring testName = L"PlacementWithUpgradeCompletedUDsRelaxTest2";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService(CreateServiceDescription(L"TestServiceP", L"TestType", true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(L"TestServiceC", L"TestType", true, L"TestServiceP"));

        plb.UpdateService(CreateServiceDescription(L"TestServicePlacable", L"TestType", true));

        //Parent
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestServiceP"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        //Child
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestServiceC"), 0, CreateReplicas(L"P/0, S/1, SB/3"), 1));

        {
            PLBConfigScopeChange(RelaxConstraintForPlacement, bool, false);

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(2), std::wstring(L"TestServicePlacable"), 0, CreateReplicas(L""), 1));

            fm_->RefreshPLB(Stopwatch::Now());
            std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

            //Child partition can't be placed because of the conflict of affinity and SB location
            expect(1u == actionList.size()) << fatal;
            expect(1 == CountIf(actionList, ActionMatch(L"2 add * *", value))) << fatal;
        }

        fm_->Clear();

        {
            PLBConfigScopeChange(RelaxConstraintForPlacement, bool, true);

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(2), std::wstring(L"TestServicePlacable"), 1, CreateReplicas(L""), 1));

            fm_->RefreshPLB(Stopwatch::Now());
            std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

            //For partition 0, replica should be placed in UD1 out of 10 UDs since it is in completed UDs
            expect(2u == actionList.size()) << fatal;
            expect(1 == CountIf(actionList, ActionMatch(L"1 add * 2", value))) << fatal;
        }

    }

    void Cases::PlacementWithUpgradeCompletedUDsRelaxTest3()
    {
        // The scenario cover both preferred locations and upgrade domain as soft

        std::wstring testName = L"PlacementWithUpgradeCompletedUDsRelaxTest3";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 6; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString(L"{0}", i/2),
                std::map<std::wstring, std::wstring>(), L"M1/10"));
        }

        for (int i = 6; i < 10; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i, L"", wformatString(L"{0}", i/2),
                std::map<std::wstring, std::wstring>(), L"M1/1"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::wstring serviceWithUDViolation = wformatString("serviceWithUDViolation_{0}", testName);
        plb.UpdateService(CreateServiceDescription(serviceWithUDViolation, L"TestType", true, CreateMetrics(L"M1/1.0/2/2")));

        std::wstring servicePlacable = wformatString("servicePlacable{0}", testName);
        plb.UpdateService(CreateServiceDescription(servicePlacable, L"TestType", true, CreateMetrics(L"M1/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceWithUDViolation), 0, CreateReplicas(L"P/0, S/2, S/4"), 2));

        {
            PLBConfigScopeChange(RelaxConstraintForPlacement, bool, false);

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(2), std::wstring(servicePlacable), 0, CreateReplicas(L""), 1));

            fm_->RefreshPLB(Stopwatch::Now());
            std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

            //Child partition can't be placed because of the conflict of affinity and SB location
            expect(1u == actionList.size()) << fatal;
            expect(0 == CountIf(actionList, ActionMatch(L"0 add * *", value))) << fatal;
        }

        fm_->Clear();

        {
            PLBConfigScopeChange(RelaxConstraintForPlacement, bool, true);

            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(2), std::wstring(servicePlacable), 1, CreateReplicas(L""), 1));

            fm_->RefreshPLB(Stopwatch::Now());
            std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

            //For partition 0, replica should be placed in UD1 out of 10 UDs since it is in completed UDs
            expect(3u == actionList.size()) << fatal;
            expect(2 == CountIf(actionList, ActionMatch(L"0 add * 1|3|5", value))) << fatal;
        }
    }

    void Cases::PreferredContainerPlacementBasicTest()
    {
        // Basic test to place container on node that has all required images
        std::wstring testName = L"PreferredContainerPlacementBasicTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::vector<std::wstring> availableImagesNode0 = { L"image1", L"image2" };
        std::vector<std::wstring> availableImagesNode1 = { L"image3", L"image4" };
        std::vector<std::wstring> availableImagesNode2 = { L"image1", L"image5" };
        std::vector<std::wstring> availableImagesNode3 = { L"image2" };

        int numOfNodes = 4;
        for (int i = 0; i < numOfNodes; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateAvailableImagesPerNode(std::wstring(L"0"), availableImagesNode0);
        plb.UpdateAvailableImagesPerNode(std::wstring(L"1"), availableImagesNode1);
        plb.UpdateAvailableImagesPerNode(std::wstring(L"2"), availableImagesNode2);
        plb.UpdateAvailableImagesPerNode(std::wstring(L"3"), availableImagesNode3);

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring appTypeName = wformatString("{0}_AppType", testName);
        std::wstring appName = wformatString("{0}_Application", testName);
        ServiceModel::ServicePackageIdentifier spID;
        std::vector<ServicePackageDescription> packages;
        packages.push_back(CreateServicePackageDescription(
            L"ServicePackageName",
            appTypeName,
            appName,
            1,
            1000,
            spID,
            std::move(availableImagesNode2)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName, appName, packages));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<Federation::NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService", L"ServiceType", appName, true, CreateMetrics(L""), spID, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.Refresh(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;

        // replica sould be placed on node 1 or 2 
        // as they are the only ones that satisied min bar for preferred container placement
        // size of requied images = 2 => min bar are nodes with at least half of the required size (=1)
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 0|2", value))) << fatal;
    }

    void Cases::PreferredContainerPlacementBasicTestWithoutRG()
    {
        // Basic test that checks preferred placement for service packages
        // that don't have RG resources but have container images
        std::wstring testName = L"PreferredContainerPlacementBasicTestWithoutRG";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::vector<std::wstring> availableImagesNode0 = { L"image1", L"image2" };
        std::vector<std::wstring> availableImagesNode1 = { L"image3", L"image4" };
        std::vector<std::wstring> availableImagesNode2 = { L"image1", L"image5" };
        std::vector<std::wstring> availableImagesNode3 = { L"image2" };

        int numOfNodes = 4;
        for (int i = 0; i < numOfNodes; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.UpdateAvailableImagesPerNode(std::wstring(L"0"), availableImagesNode0);
        plb.UpdateAvailableImagesPerNode(std::wstring(L"1"), availableImagesNode1);
        plb.UpdateAvailableImagesPerNode(std::wstring(L"2"), availableImagesNode2);
        plb.UpdateAvailableImagesPerNode(std::wstring(L"3"), availableImagesNode3);

        plb.ProcessPendingUpdatesPeriodicTask();

        std::vector<std::wstring> requiredImages = { L"image4", L"image3", L"image7" };

        std::wstring appTypeName = wformatString("{0}_AppType", testName);
        std::wstring appName = wformatString("{0}_Application", testName);
        ServiceModel::ServicePackageIdentifier spID;
        std::vector<ServicePackageDescription> packages;
        packages.push_back(CreateServicePackageDescription(
            L"ServicePackageName",
            appTypeName,
            appName,
            0,
            0,
            spID,
            std::move(requiredImages)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName, appName, packages));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<Federation::NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService", L"ServiceType", appName, true, CreateMetrics(L""), spID, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.Refresh(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;

        // replica sould be placed on node 1 or 2 
        // as they are the only ones that satisied min bar for preferred container placement
        // size of requied images = 2 => min bar are nodes with at least half of the required size (=1)
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 1", value))) << fatal;
    }

    void Cases::PreferredContainerPlacementWithNodePropertiesBasicTest()
    {
        // Test containers placement with node properties
        std::wstring testName = L"PreferredContainerPlacementWithNodePropertiesBasicTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> nodeProp1;
        nodeProp1[L"Color"] = L"Blue";
        plb.UpdateNode(CreateNodeDescription(0, L"", L"", std::move(nodeProp1)));
        std::vector<std::wstring> availableImagesNode0 = { L"image1", L"image2" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"0"), availableImagesNode0);

        std::map<std::wstring, std::wstring> nodeProp2;
        nodeProp2[L"Color"] = L"Red";
        plb.UpdateNode(CreateNodeDescription(1, L"", L"", std::move(nodeProp2)));
        std::vector<std::wstring> availableImagesNode1 = { L"image3", L"image5", L"image7" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"1"), availableImagesNode1);

        plb.ProcessPendingUpdatesPeriodicTask();

        std::vector<std::wstring> requiredImages = { L"image5", L"image3", L"image7" };
        std::wstring appTypeName = wformatString("{0}_AppType", testName);
        std::wstring appName = wformatString("{0}_Application", testName);
        ServiceModel::ServicePackageIdentifier spID;
        std::vector<ServicePackageDescription> packages;
        packages.push_back(CreateServicePackageDescription(
            L"ServicePackageName",
            appTypeName,
            appName,
            1,
            1000,
            spID,
            std::move(requiredImages)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName, appName, packages));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<Federation::NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithServicePackage(
            L"TestService",
            L"ServiceType",
            true,
            spID,
            CreateMetrics(L""),
            true,
            appName,
            L"Color==Blue"));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.Refresh(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;

        // Validate that node properties has higher priority than prefering container placement
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 0", value))) << fatal;
    }

    void Cases::PreferredContainerPlacementWithNodeCapacityBasicTest()
    {
        // Test containers placement with node capacity
        std::wstring testName = L"PreferredContainerPlacementWithNodeCapacityBasicTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithResources(0, 2, 1024));

        plb.UpdateNode(CreateNodeDescriptionWithResources(1, 2, 1024));
        std::vector<std::wstring> availableImagesNode1 = { L"image1", L"image2" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"1"), availableImagesNode1);

        plb.UpdateNode(CreateNodeDescriptionWithResources(2, 4, 2200));
        std::vector<std::wstring> availableImagesNode2 = { L"image10"};
        plb.UpdateAvailableImagesPerNode(std::wstring(L"2"), availableImagesNode2);

        plb.UpdateNode(CreateNodeDescriptionWithResources(3, 2, 1000));
        std::vector<std::wstring> availableImagesNode3 = { L"image1" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"3"), availableImagesNode3);

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring appTypeName0 = wformatString("{0}_AppType0", testName);
        std::wstring appName0 = wformatString("{0}_Application0", testName);
        std::vector<std::wstring> requiredImages0 = { L"image2", L"image1" };
        ServiceModel::ServicePackageIdentifier spID0;
        std::vector<ServicePackageDescription> packages0;
        packages0.push_back(CreateServicePackageDescription(
            L"ServicePackageName0",
            appTypeName0,
            appName0,
            1,
            1000,
            spID0,
            std::move(requiredImages0)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName0, appName0, packages0));

        std::wstring appTypeName1 = wformatString("{0}_AppType1", testName);
        std::wstring appName1 = wformatString("{0}_Application1", testName);
        std::vector<std::wstring> requiredImages1 = { L"image5", L"image6" };
        ServiceModel::ServicePackageIdentifier spID1;
        std::vector<ServicePackageDescription> packages1;
        packages1.push_back(CreateServicePackageDescription(
            L"ServicePackageName1",
            appTypeName1,
            appName1,
            3,
            2000,
            spID1,
            std::move(requiredImages1)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName1, appName1, packages1));

        std::wstring appTypeName2 = wformatString("{0}_AppType2", testName);
        std::wstring appName2 = wformatString("{0}_Application2", testName);
        std::vector<std::wstring> requiredImages2 = { L"image3"};
        ServiceModel::ServicePackageIdentifier spID2;
        std::vector<ServicePackageDescription> packages2;
        packages2.push_back(CreateServicePackageDescription(
            L"ServicePackageName2",
            appTypeName2,
            appName2,
            1,
            500,
            spID2,
            std::move(requiredImages2)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName2, appName2, packages2));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<Federation::NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService0", L"ServiceType", appName0, true, CreateMetrics(L""), spID0, true));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"ServiceType", appName1, true, CreateMetrics(L""), spID1, true));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"ServiceType", appName2, true, CreateMetrics(L""), spID2, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 2));
        plb.Refresh(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(4u == actionList.size()) << fatal;

        // Validate that node capacity has higher priority than prefering container placement
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 1|3", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add primary 2", value))) << fatal;

        expect(2 == CountIf(actionList, ActionMatch(L"2 add * 0|1|3", value))) << fatal;
    }

    void Cases::PreferredContainerPlacementWithNodeCapacityBasicTestWithoutRG()
    {
        // Test containers placement with node capacity
        std::wstring testName = L"PreferredContainerPlacementWithNodeCapacityBasicTestWithoutRG";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithResources(0, 5, 5000));
        std::vector<std::wstring> availableImagesNode0 = { L"image2" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"0"), availableImagesNode0);

        plb.UpdateNode(CreateNodeDescriptionWithResources(1, 3, 2000));
        std::vector<std::wstring> availableImagesNode1 = { L"image3" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"1"), availableImagesNode1);


        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring appTypeName0 = wformatString("{0}_AppType0", testName);
        std::wstring appName0 = wformatString("{0}_Application0", testName);
        std::vector<std::wstring> requiredImages0 = { L"image3" };
        ServiceModel::ServicePackageIdentifier spID0;
        std::vector<ServicePackageDescription> packages0;
        packages0.push_back(CreateServicePackageDescription(
            L"ServicePackageName0",
            appTypeName0,
            appName0,
            0,
            0,
            spID0,
            std::move(requiredImages0)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName0, appName0, packages0));

        std::wstring appTypeName1 = wformatString("{0}_AppType1", testName);
        std::wstring appName1 = wformatString("{0}_Application1", testName);
        ServiceModel::ServicePackageIdentifier spID1;
        std::vector<ServicePackageDescription> packages1;
        packages1.push_back(CreateServicePackageDescription(
            L"ServicePackageName1",
            appTypeName1,
            appName1,
            5,
            5000,
            spID1,
            std::move(requiredImages0)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName1, appName1, packages1));

        std::wstring appTypeName2 = wformatString("{0}_AppType2", testName);
        std::wstring appName2 = wformatString("{0}_Application2", testName);
        std::vector<std::wstring> requiredImages2 = { L"image2" };
        ServiceModel::ServicePackageIdentifier spID2;
        std::vector<ServicePackageDescription> packages2;
        packages2.push_back(CreateServicePackageDescription(
            L"ServicePackageName2",
            appTypeName2,
            appName2,
            1,
            500,
            spID2,
            std::move(requiredImages2)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName2, appName2, packages2));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<Federation::NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService0", L"ServiceType", appName0, true, CreateMetrics(L""), spID0, true));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"ServiceType", appName1, true, CreateMetrics(L""), spID1, true));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"ServiceType", appName2, true, CreateMetrics(L""), spID2, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L""), 1));
        fm_->FuMap.insert(std::make_pair<>(CreateGuid(0),
            std::move(FailoverUnitDescription(
                CreateGuid(0),
                std::wstring(L"TestService0"),
                0,
                CreateReplicas(L""),
                1))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 1));
        fm_->FuMap.insert(std::make_pair<>(CreateGuid(1),
            std::move(FailoverUnitDescription(
                CreateGuid(1),
                std::wstring(L"TestService1"),
                0,
                CreateReplicas(L""),
                1))));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 2));
        fm_->FuMap.insert(std::make_pair<>(CreateGuid(2),
            std::move(FailoverUnitDescription(
                CreateGuid(2),
                std::wstring(L"TestService2"),
                0,
                CreateReplicas(L""),
                2))));
        plb.Refresh(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(3u == actionList.size()) << fatal;

        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add primary 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add primary 1", value))) << fatal;

        fm_->ApplyActions();
        fm_->UpdatePlb();
        fm_->Clear();

        // Refresh PLB to update SP loads
        plb.Refresh(Stopwatch::Now());

        ServiceModel::NodeLoadInformationQueryResult queryResult;
        ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(0), queryResult);
        expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
        // RG System metrics(CPU and Memory) and Default metrics (PrimaryCount, ReplicaCount and Count) => count = 5
        expect(queryResult.NodeLoadMetricInformation.size() == 5) << fatal;
        // CPU is fourth metric in the vector
        expect(queryResult.NodeLoadMetricInformation[3].NodeLoad == 5) << fatal;
        // Memory is last metric in the vector
        expect(queryResult.NodeLoadMetricInformation[4].NodeLoad == 5000) << fatal;

        retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(1), queryResult);
        expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
        // RG System metrics(CPU and Memory) and Default metrics (PrimaryCount, ReplicaCount and Count) => count = 5
        expect(queryResult.NodeLoadMetricInformation.size() == 5) << fatal;
        // CPU is fourth metric in the vector
        expect(queryResult.NodeLoadMetricInformation[3].NodeLoad == 1) << fatal;
        // Memory is last metric in the vector
        expect(queryResult.NodeLoadMetricInformation[4].NodeLoad == 500) << fatal;
    }

    void Cases::PreferredContainerPlacementNoBalancingTest()
    {
        // Basic test to place container on node that has all required images
        std::wstring testName = L"PreferredContainerPlacementNoBalancingTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        int numOfNodes = 2;
        for (int i = 0; i < numOfNodes; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        // Update only node0 to have images
        std::vector<std::wstring> availableImagesNode = { L"image1", L"image2", L"image3" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"0"), availableImagesNode);

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring appTypeName = wformatString("{0}_AppType", testName);
        std::wstring appName = wformatString("{0}_Application", testName);
        ServiceModel::ServicePackageIdentifier spID;
        std::vector<ServicePackageDescription> packages;
        packages.push_back(CreateServicePackageDescription(
            L"ServicePackageName",
            appTypeName,
            appName,
            1,
            1000,
            spID,
            std::move(availableImagesNode)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName, appName, packages));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<Federation::NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService", L"ServiceType", appName, true, CreateMetrics(L""), spID, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.Refresh(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;

        // replica sould be placed on node 0 because it has all necessary images
        // Verify that simulated annealing will not move replica for the replicas with preferred container placement
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 0", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add primary 0", value))) << fatal;
    }

    void Cases::PreferredContainerPlacementCCWithAffinityTest()
    {
        // Constraint check with affinity test
        std::wstring testName = L"PreferredContainerPlacementCCWithAffinityTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithResources(0, 5, 5096));

        plb.UpdateNode(CreateNodeDescriptionWithResources(1, 5, 7800));
        std::vector<std::wstring> availableImagesNode1 = { L"image3" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"1"), availableImagesNode1);

        plb.UpdateNode(CreateNodeDescriptionWithResources(2, 4, 2048));
        std::vector<std::wstring> availableImagesNode2 = { L"image1", L"image2" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"2"), availableImagesNode2);

        plb.ProcessPendingUpdatesPeriodicTask();

        std::vector<std::wstring> requiredImages = { L"image1", L"image2" };
        std::wstring appTypeName = wformatString("{0}_AppType", testName);
        std::wstring appName = wformatString("{0}Application", testName);
        std::vector<ServicePackageDescription> packages;
        ServiceModel::ServicePackageIdentifier spIdParent;
        ServiceModel::ServicePackageIdentifier spIdChild;
        packages.push_back(CreateServicePackageDescription(L"ServicePackageNameParent", appTypeName, appName, 3, 1024, spIdParent, std::move(requiredImages)));
        packages.push_back(CreateServicePackageDescription(L"ServicePackageNameChild", appTypeName, appName, 1, 1024, spIdChild));
        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName, appName, packages));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<Federation::NodeId>()));

        std::wstring parentService = wformatString("{0}_ParentService", testName);
        plb.UpdateService(CreateServiceDescriptionWithApplication(
            parentService,
            L"ServiceType",
            appName,
            true,
            CreateMetrics(L""),
            spIdParent,
            true));

        std::wstring childService = wformatString("{0}_ChildService", testName);
        plb.UpdateService(CreateServiceDescriptionWithAffinity(
            childService,
            L"ServiceType",
            true,
            parentService,
            CreateMetrics(L""),
            false,
            0,
            false,
            true,
            spIdChild));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(parentService), 0, CreateReplicas(L""), 1));
        fm_->FuMap.insert(std::make_pair<>(CreateGuid(0),
            std::move(FailoverUnitDescription(
                CreateGuid(0),
                std::wstring(parentService),
                0,
                CreateReplicas(L""),
                1))));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(childService), 0, CreateReplicas(L""), 1));
        fm_->FuMap.insert(std::make_pair<>(CreateGuid(1),
            std::move(FailoverUnitDescription(
                CreateGuid(1),
                std::wstring(childService),
                0,
                CreateReplicas(L""),
                1))));
        plb.Refresh(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;

        // Both parent and child are placed on the same node 
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add primary 2", value))) << fatal;

        fm_->ApplyActions();
        fm_->UpdatePlb();
        fm_->Clear();

        // Update child to report more CPU and memory so that creates node capacity violation
        std::vector<ServicePackageDescription> upgradedPackages;
        upgradedPackages.push_back(CreateServicePackageDescription(L"ServicePackageNameParent", appTypeName, appName, 3, 1024, spIdParent, std::move(requiredImages)));
        upgradedPackages.push_back(CreateServicePackageDescription(L"ServicePackageNameChild", appTypeName, appName, 2, 2000, spIdChild));
        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName, appName, packages, upgradedPackages));

        fm_->RefreshPLB(Stopwatch::Now());

        // Check that CC has been fixed by moving replicas to another node
        actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        VerifyPLBAction(plb, L"ConstraintCheck");
        expect(1 == CountIf(actionList, ActionMatch(L"0 move primary 2=>0|1", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 move primary 2=>0|1", value))) << fatal;
    }

    void Cases::PreferredContainerPlacementBalanceOnSimilarNodesTest()
    {
        std::wstring testName = L"PreferredContainerPlacementBalanceOnSimilarNodesTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        int numOfNodes = 4;
        for (int i = 0; i < numOfNodes; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::vector<std::wstring> availableImagesNode1 = { L"image1", L"image2", L"image3" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"1"), availableImagesNode1);

        std::vector<std::wstring> availableImagesNode2 = { L"image2", L"image3", L"image4" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"2"), availableImagesNode2);

        std::vector<std::wstring> availableImagesNode3 = { L"image4" };
        plb.UpdateAvailableImagesPerNode(std::wstring(L"3"), availableImagesNode3);

        plb.ProcessPendingUpdatesPeriodicTask();

        std::vector<std::wstring> requiredImages = { L"image1",L"image2", L"image3", L"image4" };
        std::wstring appTypeName = wformatString("{0}_AppType", testName);
        std::wstring appName = wformatString("{0}_Application", testName);
        ServiceModel::ServicePackageIdentifier spID;
        std::vector<ServicePackageDescription> packages;
        packages.push_back(CreateServicePackageDescription(
            L"ServicePackageName",
            appTypeName,
            appName,
            1,
            1000,
            spID,
            std::move(requiredImages)));

        plb.UpdateApplication(CreateApplicationWithServicePackages(appTypeName, appName, packages));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ServiceType"), std::set<Federation::NodeId>()));

        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService", L"ServiceType", appName, true, CreateMetrics(L""), spID, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L""), 1));
        plb.Refresh(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;

        // Node 3 will be discarded as it has only 1 required image and min bar is 2
        expect(1 == CountIf(actionList, ActionMatch(L"0 add primary 1|2", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add primary 1|2", value))) << fatal;
    }

    void Cases::PlacementOnNodeWithShouldDisapperLoadTest()
    {
        PlacementOnNodeWithShouldDisapperLoadTestHelper(L"PlacementOnNodeWithShouldDisapperLoadTest", true);
    }

    void Cases::PlacementOnNodeWithShouldDisapperLoadTestFeatureSwitchOff()
    {
        PlacementOnNodeWithShouldDisapperLoadTestHelper(L"PlacementOnNodeWithShouldDisapperLoadTestFeatureSwitchOff", false);
    }

    static const boost::ut::suite<"TestPLBPlacementSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestPLBPlacementSuite/PlacementBasicTest"_test = [] { Cases().PlacementBasicTest(); };
        "TestPLBPlacementSuite/PromoteAndSwapbackPlacementConstraint"_test = [] { Cases().PromoteAndSwapbackPlacementConstraint(); };
        "TestPLBPlacementSuite/PlacementPreferredPrimary"_test = [] { Cases().PlacementPreferredPrimary(); };
        "TestPLBPlacementSuite/PlacementWithLBDomainTest"_test = [] { Cases().PlacementWithLBDomainTest(); };
        "TestPLBPlacementSuite/PlacementWithFailoverUnitVersionChange"_test = [] { Cases().PlacementWithFailoverUnitVersionChange(); };
        "TestPLBPlacementSuite/PlacementBalancedTest"_test = [] { Cases().PlacementBalancedTest(); };
        "TestPLBPlacementSuite/PlacementAffinityNoParentPartition"_test = [] { Cases().PlacementAffinityNoParentPartition(); };
        "TestPLBPlacementSuite/PlacementFaultDomainDeactivationCompleteNodes"_test = [] { Cases().PlacementFaultDomainDeactivationCompleteNodes(); };
        "TestPLBPlacementSuite/PlacementFaultDomainSafetyCheckCompleteNodes"_test = [] { Cases().PlacementFaultDomainSafetyCheckCompleteNodes(); };
        "TestPLBPlacementSuite/PlacementFaultDomainDeactivatedNodesBlockList"_test = [] { Cases().PlacementFaultDomainDeactivatedNodesBlockList(); };
        "TestPLBPlacementSuite/PlacementWithStandbyTest"_test = [] { Cases().PlacementWithStandbyTest(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest1"_test = [] { Cases().PlacementWithUpgradeTest1(); };
        "TestPLBPlacementSuite/PlacementWithServiceUpdate"_test = [] { Cases().PlacementWithServiceUpdate(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest2"_test = [] { Cases().PlacementWithUpgradeTest2(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest3"_test = [] { Cases().PlacementWithUpgradeTest3(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest4"_test = [] { Cases().PlacementWithUpgradeTest4(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest5"_test = [] { Cases().PlacementWithUpgradeTest5(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeWithPreferredLocationConstraintTest"_test = [] { Cases().PlacementWithUpgradeWithPreferredLocationConstraintTest(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeAndPrimaryToBeSwappedOutAndMissingReplicasTest"_test = [] { Cases().PlacementWithUpgradeAndPrimaryToBeSwappedOutAndMissingReplicasTest(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeAndStandByReplicasTest"_test = [] { Cases().PlacementWithUpgradeAndStandByReplicasTest(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeAndStandByReplicasWithNoTransientOvercommitTest"_test = [] { Cases().PlacementWithUpgradeAndStandByReplicasWithNoTransientOvercommitTest(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest7"_test = [] { Cases().PlacementWithUpgradeTest7(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest8"_test = [] { Cases().PlacementWithUpgradeTest8(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest9"_test = [] { Cases().PlacementWithUpgradeTest9(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest10"_test = [] { Cases().PlacementWithUpgradeTest10(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeWithDeactivatingNodesTest"_test = [] { Cases().PlacementWithUpgradeWithDeactivatingNodesTest(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeWithDeactivatingNodesAndWithSt1Test"_test = [] { Cases().PlacementWithUpgradeWithDeactivatingNodesAndWithSt1Test(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test1"_test = [] { Cases().PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test1(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test2"_test = [] { Cases().PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test2(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test3"_test = [] { Cases().PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test3(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test4"_test = [] { Cases().PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Test4(); };
        "TestPLBPlacementSuite/PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test1"_test = [] { Cases().PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test1(); };
        "TestPLBPlacementSuite/PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test2"_test = [] { Cases().PlacementWithBlockedUpgradeWithDeactivatingNodesAndWithChildSt1Test2(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeTest11"_test = [] { Cases().PlacementWithUpgradeTest11(); };
        "TestPLBPlacementSuite/PlacementAddPrimaryToNodeWithStandByTest"_test = [] { Cases().PlacementAddPrimaryToNodeWithStandByTest(); };
        "TestPLBPlacementSuite/PlacementAddSecondaryToNodeWithStandByTest"_test = [] { Cases().PlacementAddSecondaryToNodeWithStandByTest(); };
        "TestPLBPlacementSuite/PlacementAddSecondaryBySelectingStandByTest"_test = [] { Cases().PlacementAddSecondaryBySelectingStandByTest(); };
        "TestPLBPlacementSuite/PlacementWithoutDefaultLoadTest"_test = [] { Cases().PlacementWithoutDefaultLoadTest(); };
        "TestPLBPlacementSuite/PlacementWithDefaultLoadTest"_test = [] { Cases().PlacementWithDefaultLoadTest(); };
        "TestPLBPlacementSuite/PlacementWithServiceOnEveryNodeDefaultLoadConfig"_test = [] { Cases().PlacementWithServiceOnEveryNodeDefaultLoadConfig(); };
        "TestPLBPlacementSuite/PlacementFaultDomainWithDeactivation"_test = [] { Cases().PlacementFaultDomainWithDeactivation(); };
        "TestPLBPlacementSuite/PlacementFaultDomainMultiLevelWithDeactivation"_test = [] { Cases().PlacementFaultDomainMultiLevelWithDeactivation(); };
        "TestPLBPlacementSuite/PlacementWithCapacityTest"_test = [] { Cases().PlacementWithCapacityTest(); };
        "TestPLBPlacementSuite/PlacementWithCapacityTest2"_test = [] { Cases().PlacementWithCapacityTest2(); };
        "TestPLBPlacementSuite/PlacementWithBlockListTest"_test = [] { Cases().PlacementWithBlockListTest(); };
        "TestPLBPlacementSuite/PlacementOnAllNodesWithBlockListTest"_test = [] { Cases().PlacementOnAllNodesWithBlockListTest(); };
        "TestPLBPlacementSuite/PlacementWithFaultDomainTest"_test = [] { Cases().PlacementWithFaultDomainTest(); };
        "TestPLBPlacementSuite/PlacementWithFaultDomainAndUpgradeDomainTest"_test = [] { Cases().PlacementWithFaultDomainAndUpgradeDomainTest(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeDomainAndPlacementConstraints"_test = [] { Cases().PlacementWithUpgradeDomainAndPlacementConstraints(); };
        "TestPLBPlacementSuite/PlacementWithSkewFaultDomainAndUpgradeDomainTest"_test = [] { Cases().PlacementWithSkewFaultDomainAndUpgradeDomainTest(); };
        "TestPLBPlacementSuite/PlacementWithFaultDomainAndBlockListTest"_test = [] { Cases().PlacementWithFaultDomainAndBlockListTest(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest"_test = [] { Cases().PlacementWithAffinityTest(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest2"_test = [] { Cases().PlacementWithAffinityTest2(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest3"_test = [] { Cases().PlacementWithAffinityTest3(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest4"_test = [] { Cases().PlacementWithAffinityTest4(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest5"_test = [] { Cases().PlacementWithAffinityTest5(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest6"_test = [] { Cases().PlacementWithAffinityTest6(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest7"_test = [] { Cases().PlacementWithAffinityTest7(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest8"_test = [] { Cases().PlacementWithAffinityTest8(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest9"_test = [] { Cases().PlacementWithAffinityTest9(); };
        "TestPLBPlacementSuite/PlacementWithAffinityTest10"_test = [] { Cases().PlacementWithAffinityTest10(); };
        "TestPLBPlacementSuite/PlacementWithAffinityNonPrimaryAlignmentTest"_test = [] { Cases().PlacementWithAffinityNonPrimaryAlignmentTest(); };
        "TestPLBPlacementSuite/PlacementWithAffinityAndBlockList"_test = [] { Cases().PlacementWithAffinityAndBlockList(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerDropParentReplica"_test = [] { Cases().PlacementWithAffinityChildTargetLargerDropParentReplica(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerDropChildReplicas"_test = [] { Cases().PlacementWithAffinityChildTargetLargerDropChildReplicas(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerDropParentReplicaBelowTarget"_test = [] { Cases().PlacementWithAffinityChildTargetLargerDropParentReplicaBelowTarget(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerDropChildAndParentReplicas"_test = [] { Cases().PlacementWithAffinityChildTargetLargerDropChildAndParentReplicas(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerDropChildToBeDropped"_test = [] { Cases().PlacementWithAffinityChildTargetLargerDropChildToBeDropped(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerMissingChildReplicas"_test = [] { Cases().PlacementWithAffinityChildTargetLargerMissingChildReplicas(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTarget"_test = [] { Cases().PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTarget(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTargetAndNotColocated"_test = [] { Cases().PlacementWithAffinityChildTargetLargerMissingChildReplicaParentBelowTargetAndNotColocated(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerMissingParentReplica"_test = [] { Cases().PlacementWithAffinityChildTargetLargerMissingParentReplica(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerMissingParentAndChildReplica"_test = [] { Cases().PlacementWithAffinityChildTargetLargerMissingParentAndChildReplica(); };
        "TestPLBPlacementSuite/PlacementWithAffinityChildTargetLargerMissingChildReplicaPlacementWithMove"_test = [] { Cases().PlacementWithAffinityChildTargetLargerMissingChildReplicaPlacementWithMove(); };
        "TestPLBPlacementSuite/PlacementWithAffinityParentTargetLargerDropParentReplica"_test = [] { Cases().PlacementWithAffinityParentTargetLargerDropParentReplica(); };
        "TestPLBPlacementSuite/PlacementWithAffinityParentTargetLargerDropChildReplica"_test = [] { Cases().PlacementWithAffinityParentTargetLargerDropChildReplica(); };
        "TestPLBPlacementSuite/PlacementWithAffinityParentTargetLargerMissingParentReplica"_test = [] { Cases().PlacementWithAffinityParentTargetLargerMissingParentReplica(); };
        "TestPLBPlacementSuite/PlacementWithAffinityParentTargetLargerMissingChildReplica"_test = [] { Cases().PlacementWithAffinityParentTargetLargerMissingChildReplica(); };
        "TestPLBPlacementSuite/PlacementWithInitialViolationsTest"_test = [] { Cases().PlacementWithInitialViolationsTest(); };
        "TestPLBPlacementSuite/PlacementWithMissingNodePropertiesTest"_test = [] { Cases().PlacementWithMissingNodePropertiesTest(); };
        "TestPLBPlacementSuite/PromoteSecondaryTest"_test = [] { Cases().PromoteSecondaryTest(); };
        "TestPLBPlacementSuite/PromoteSecondaryWithAffinityTest"_test = [] { Cases().PromoteSecondaryWithAffinityTest(); };
        "TestPLBPlacementSuite/PromoteSecondaryWithAffinityTest2"_test = [] { Cases().PromoteSecondaryWithAffinityTest2(); };
        "TestPLBPlacementSuite/PromoteSecondaryWithApplicationCapacity"_test = [] { Cases().PromoteSecondaryWithApplicationCapacity(); };
        "TestPLBPlacementSuite/PromoteSecondaryWithApplicationCapacityAndOutsideService"_test = [] { Cases().PromoteSecondaryWithApplicationCapacityAndOutsideService(); };
        "TestPLBPlacementSuite/PromoteSecondaryWithApplicationCapacityMultiMetrics"_test = [] { Cases().PromoteSecondaryWithApplicationCapacityMultiMetrics(); };
        "TestPLBPlacementSuite/NoServicesTest"_test = [] { Cases().NoServicesTest(); };
        "TestPLBPlacementSuite/NoPartitionsTest"_test = [] { Cases().NoPartitionsTest(); };
        "TestPLBPlacementSuite/NoReplicasTest"_test = [] { Cases().NoReplicasTest(); };
        "TestPLBPlacementSuite/NoMatchingReplicasTest"_test = [] { Cases().NoMatchingReplicasTest(); };
        "TestPLBPlacementSuite/PlacementManyServicesTest"_test = [] { Cases().PlacementManyServicesTest(); };
        "TestPLBPlacementSuite/PlacementOnEveryNodeWithFaultDomain"_test = [] { Cases().PlacementOnEveryNodeWithFaultDomain(); };
        "TestPLBPlacementSuite/PlacementOnEveryNodeWithCapacity"_test = [] { Cases().PlacementOnEveryNodeWithCapacity(); };
        "TestPLBPlacementSuite/PlacementOnEveryNodeWithAddAndDrop"_test = [] { Cases().PlacementOnEveryNodeWithAddAndDrop(); };
        "TestPLBPlacementSuite/PlacementOnEveryNodeNotNeededWithPausedNode"_test = [] { Cases().PlacementOnEveryNodeNotNeededWithPausedNode(); };
        "TestPLBPlacementSuite/ServiceOnEveryNodeReplicaDrop"_test = [] { Cases().ServiceOnEveryNodeReplicaDrop(); };
        "TestPLBPlacementSuite/PlacementOnEveryNodeWithDeactivatedNodes"_test = [] { Cases().PlacementOnEveryNodeWithDeactivatedNodes(); };
        "TestPLBPlacementSuite/PlacementOnEveryNodeWithDeactivatedNodes2"_test = [] { Cases().PlacementOnEveryNodeWithDeactivatedNodes2(); };
        "TestPLBPlacementSuite/PlacementWithRelaxConstraintsTest"_test = [] { Cases().PlacementWithRelaxConstraintsTest(); };
        "TestPLBPlacementSuite/PlacementWithPrimaryReplicaFaultDomainConstraintsTest"_test = [] { Cases().PlacementWithPrimaryReplicaFaultDomainConstraintsTest(); };
        "TestPLBPlacementSuite/PlacementWithPrimaryReplicaFaultDomainConstraintsTest2"_test = [] { Cases().PlacementWithPrimaryReplicaFaultDomainConstraintsTest2(); };
        "TestPLBPlacementSuite/PlacementWithLimitedTimeTest"_test = [] { Cases().PlacementWithLimitedTimeTest(); };
        "TestPLBPlacementSuite/PlacementWithFaultDomainNonpackDistributionTest"_test = [] { Cases().PlacementWithFaultDomainNonpackDistributionTest(); };
        "TestPLBPlacementSuite/PlacementWithFaultDomainNonpackDistributionTest2"_test = [] { Cases().PlacementWithFaultDomainNonpackDistributionTest2(); };
        "TestPLBPlacementSuite/PlacementWithFaultDomainViolationTest"_test = [] { Cases().PlacementWithFaultDomainViolationTest(); };
        "TestPLBPlacementSuite/PlacementMissingReplicasWithDeactivatedNodesQuorumBasedDomainTest"_test = [] { Cases().PlacementMissingReplicasWithDeactivatedNodesQuorumBasedDomainTest(); };
        "TestPLBPlacementSuite/PlacementMissingReplicasWithEmptyDomainsQuorumBasedDomainTest"_test = [] { Cases().PlacementMissingReplicasWithEmptyDomainsQuorumBasedDomainTest(); };
        "TestPLBPlacementSuite/PlacementMissingReplicasWithQuorumBasedFaultDomainTest"_test = [] { Cases().PlacementMissingReplicasWithQuorumBasedFaultDomainTest(); };
        "TestPLBPlacementSuite/PlacementUpgradeReplicasWithaultDomainViolationTest"_test = [] { Cases().PlacementUpgradeReplicasWithaultDomainViolationTest(); };
        "TestPLBPlacementSuite/PlacementMissingReplicasWithQuorumBasedUpgradeDomainTest"_test = [] { Cases().PlacementMissingReplicasWithQuorumBasedUpgradeDomainTest(); };
        "TestPLBPlacementSuite/PlacementMissingReplicasWithQuorumBasedUpgradeAndFaultDomainTest"_test = [] { Cases().PlacementMissingReplicasWithQuorumBasedUpgradeAndFaultDomainTest(); };
        "TestPLBPlacementSuite/PlacementMissingReplicasWithQuorumBasedMultiLevelFaultDomainTest"_test = [] { Cases().PlacementMissingReplicasWithQuorumBasedMultiLevelFaultDomainTest(); };
        "TestPLBPlacementSuite/PlacementMissingReplicasWithTwoQuorumBasedFaultDomainsTest"_test = [] { Cases().PlacementMissingReplicasWithTwoQuorumBasedFaultDomainsTest(); };
        "TestPLBPlacementSuite/PlacementUpgradeReplicasWithQuorumBasedFaultDomainTest"_test = [] { Cases().PlacementUpgradeReplicasWithQuorumBasedFaultDomainTest(); };
        "TestPLBPlacementSuite/PlacementUpgradeSingletonWithQuorumBasedFaultDomainTest"_test = [] { Cases().PlacementUpgradeSingletonWithQuorumBasedFaultDomainTest(); };
        "TestPLBPlacementSuite/PlacementUpgradeSingletonWithQuorumBasedFaultDomainWithSATest"_test = [] { Cases().PlacementUpgradeSingletonWithQuorumBasedFaultDomainWithSATest(); };
        "TestPLBPlacementSuite/PlacementUpgradeReplicasWithQuorumBasedFaultDomainNoOptimizationTest"_test = [] { Cases().PlacementUpgradeReplicasWithQuorumBasedFaultDomainNoOptimizationTest(); };
        "TestPLBPlacementSuite/PlacementDropExtraReplicasWithQuorumBasedFaultDomainNoTreesTest"_test = [] { Cases().PlacementDropExtraReplicasWithQuorumBasedFaultDomainNoTreesTest(); };
        "TestPLBPlacementSuite/PlacementDropExtraReplicasWithQuorumBasedFaultDomainTest"_test = [] { Cases().PlacementDropExtraReplicasWithQuorumBasedFaultDomainTest(); };
        "TestPLBPlacementSuite/PlacementDropExtraReplicasOfServiceOnEveryNodeWithQuorumBasedFaultDomainTest"_test = [] { Cases().PlacementDropExtraReplicasOfServiceOnEveryNodeWithQuorumBasedFaultDomainTest(); };
        "TestPLBPlacementSuite/PlacementSmallServicesWithQuorumBasedFaultDomainsTest"_test = [] { Cases().PlacementSmallServicesWithQuorumBasedFaultDomainsTest(); };
        "TestPLBPlacementSuite/PlacementWithAffinityViolationTest"_test = [] { Cases().PlacementWithAffinityViolationTest(); };
        "TestPLBPlacementSuite/PlacementWithCapacityViolationTest"_test = [] { Cases().PlacementWithCapacityViolationTest(); };
        "TestPLBPlacementSuite/PlacementWithCapacityViolationNewPartitionTest"_test = [] { Cases().PlacementWithCapacityViolationNewPartitionTest(); };
        "TestPLBPlacementSuite/PlacementWithDirectionalAffinityAndBlockList"_test = [] { Cases().PlacementWithDirectionalAffinityAndBlockList(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMoveTest"_test = [] { Cases().PlacementWithExistingReplicaMoveTest(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMovementWithLimitedMaxPercentageToMoveTest"_test = [] { Cases().PlacementWithExistingReplicaMovementWithLimitedMaxPercentageToMoveTest(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMoveThrottleTestNegative"_test = [] { Cases().PlacementWithExistingReplicaMoveThrottleTestNegative(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMoveThrottleTestPositive"_test = [] { Cases().PlacementWithExistingReplicaMoveThrottleTestPositive(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMovePercentageThrottleTestNegative"_test = [] { Cases().PlacementWithExistingReplicaMovePercentageThrottleTestNegative(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMovePercentageThrottleTestPositive"_test = [] { Cases().PlacementWithExistingReplicaMovePercentageThrottleTestPositive(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMoveGlobalThrottleTestNegative"_test = [] { Cases().PlacementWithExistingReplicaMoveGlobalThrottleTestNegative(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMoveGlobalThrottleTestPositive"_test = [] { Cases().PlacementWithExistingReplicaMoveGlobalThrottleTestPositive(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMovePercentageGlobalThrottleTestNegative"_test = [] { Cases().PlacementWithExistingReplicaMovePercentageGlobalThrottleTestNegative(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMovePercentageGlobalThrottleTestPositive"_test = [] { Cases().PlacementWithExistingReplicaMovePercentageGlobalThrottleTestPositive(); };
        "TestPLBPlacementSuite/PlacementAndBalancingWithExistingReplicaMoveThrottleTest"_test = [] { Cases().PlacementAndBalancingWithExistingReplicaMoveThrottleTest(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMoveMultiNewReplicasTest"_test = [] { Cases().PlacementWithExistingReplicaMoveMultiNewReplicasTest(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMoveNonSolutionTest"_test = [] { Cases().PlacementWithExistingReplicaMoveNonSolutionTest(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationTest"_test = [] { Cases().PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationTest(); };
        "TestPLBPlacementSuite/PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationAndNoChainViolationsTest"_test = [] { Cases().PlacementWithExistingReplicaMoveAndDefragAndCapacityViolationAndNoChainViolationsTest(); };
        "TestPLBPlacementSuite/PlacementWithNoneRoleReplicasTest"_test = [] { Cases().PlacementWithNoneRoleReplicasTest(); };
        "TestPLBPlacementSuite/PlacementWithDynamicPlacementConstraintTest1"_test = [] { Cases().PlacementWithDynamicPlacementConstraintTest1(); };
        "TestPLBPlacementSuite/PlacementWithDynamicNodePropertyTest1"_test = [] { Cases().PlacementWithDynamicNodePropertyTest1(); };
        "TestPLBPlacementSuite/PlacementWithDynamicBlockListTest1"_test = [] { Cases().PlacementWithDynamicBlockListTest1(); };
        "TestPLBPlacementSuite/DroppingWithFaultDomainConstraint"_test = [] { Cases().DroppingWithFaultDomainConstraint(); };
        "TestPLBPlacementSuite/DroppingWithFaultAndUpgradeDomainConstraint"_test = [] { Cases().DroppingWithFaultAndUpgradeDomainConstraint(); };
        "TestPLBPlacementSuite/DroppingWithMultipleConstraints"_test = [] { Cases().DroppingWithMultipleConstraints(); };
        "TestPLBPlacementSuite/DroppingWithMultiPartitionedAffinity"_test = [] { Cases().DroppingWithMultiPartitionedAffinity(); };
        "TestPLBPlacementSuite/DroppingWithMoveInProgressAndNodeBlocklistConstraint"_test = [] { Cases().DroppingWithMoveInProgressAndNodeBlocklistConstraint(); };
        "TestPLBPlacementSuite/DroppingWithMoveInProgressAndPlacementConstraint"_test = [] { Cases().DroppingWithMoveInProgressAndPlacementConstraint(); };
        "TestPLBPlacementSuite/MultipleDropsWithMoveInProgressAndPlacementConstraint"_test = [] { Cases().MultipleDropsWithMoveInProgressAndPlacementConstraint(); };
        "TestPLBPlacementSuite/MultipleDropsWithMoveInProgressAndPlacementConstraintWithDomains"_test = [] { Cases().MultipleDropsWithMoveInProgressAndPlacementConstraintWithDomains(); };
        "TestPLBPlacementSuite/DroppingWithMoveInProgressAndFaultDomainAndReplicaExclusionConstraint"_test = [] { Cases().DroppingWithMoveInProgressAndFaultDomainAndReplicaExclusionConstraint(); };
        "TestPLBPlacementSuite/DroppingWithMoveInProgressAndFaultAndUpgradeDomainConstraint"_test = [] { Cases().DroppingWithMoveInProgressAndFaultAndUpgradeDomainConstraint(); };
        "TestPLBPlacementSuite/DroppingWithMoveInProgressReplicaInParentServiceAndAffinityConstraints"_test = [] { Cases().DroppingWithMoveInProgressReplicaInParentServiceAndAffinityConstraints(); };
        "TestPLBPlacementSuite/DroppingWithMoveInProgressReplicaInChildServiceAndAffinityConstraints"_test = [] { Cases().DroppingWithMoveInProgressReplicaInChildServiceAndAffinityConstraints(); };
        "TestPLBPlacementSuite/DroppingWithMoveInProgressAndUpgradeAndFaultDomainAndAffinityTest"_test = [] { Cases().DroppingWithMoveInProgressAndUpgradeAndFaultDomainAndAffinityTest(); };
        "TestPLBPlacementSuite/DroppingWithMoveInProgressAndFaultDomainAndAffinityConstraints"_test = [] { Cases().DroppingWithMoveInProgressAndFaultDomainAndAffinityConstraints(); };
        "TestPLBPlacementSuite/DropOneInstanceFromEachDomain"_test = [] { Cases().DropOneInstanceFromEachDomain(); };
        "TestPLBPlacementSuite/DroppingWithFailoverUnitInUpgradeTest"_test = [] { Cases().DroppingWithFailoverUnitInUpgradeTest(); };
        "TestPLBPlacementSuite/DroppingWithDeactivatingNodesTest"_test = [] { Cases().DroppingWithDeactivatingNodesTest(); };
        "TestPLBPlacementSuite/PlacementWithSeparateSecondaryLoadTest1"_test = [] { Cases().PlacementWithSeparateSecondaryLoadTest1(); };
        "TestPLBPlacementSuite/PlacementWithDefragTest"_test = [] { Cases().PlacementWithDefragTest(); };
        "TestPLBPlacementSuite/PlacementWithDefragWithCapacityViolationTest"_test = [] { Cases().PlacementWithDefragWithCapacityViolationTest(); };
        "TestPLBPlacementSuite/NodeBufferPercentageWithPrimaryToBeSwappedTest"_test = [] { Cases().NodeBufferPercentageWithPrimaryToBeSwappedTest(); };
        "TestPLBPlacementSuite/NodeBufferPercentageWithPrimaryToBePlacedTest"_test = [] { Cases().NodeBufferPercentageWithPrimaryToBePlacedTest(); };
        "TestPLBPlacementSuite/NodeBufferPercentageWithStandByReplicaToBePlacedTest"_test = [] { Cases().NodeBufferPercentageWithStandByReplicaToBePlacedTest(); };
        "TestPLBPlacementSuite/NodeBufferPercentageWithDroppedReplicaToBePlacedTest"_test = [] { Cases().NodeBufferPercentageWithDroppedReplicaToBePlacedTest(); };
        "TestPLBPlacementSuite/NodeBufferPercentageWithMissingReplicaTest"_test = [] { Cases().NodeBufferPercentageWithMissingReplicaTest(); };
        "TestPLBPlacementSuite/PlacementWithDeactivatingNodesTest"_test = [] { Cases().PlacementWithDeactivatingNodesTest(); };
        "TestPLBPlacementSuite/PlacementStatefullVolatileTarget1WithDeactivatingNodesTest"_test = [] { Cases().PlacementStatefullVolatileTarget1WithDeactivatingNodesTest(); };
        "TestPLBPlacementSuite/PlacementWithNodeDeactivationTest2"_test = [] { Cases().PlacementWithNodeDeactivationTest2(); };
        "TestPLBPlacementSuite/PlacementWithNodeDeactivationTest3"_test = [] { Cases().PlacementWithNodeDeactivationTest3(); };
        "TestPLBPlacementSuite/PlacementWithClusterUpgradeRelaxAffinity"_test = [] { Cases().PlacementWithClusterUpgradeRelaxAffinity(); };
        "TestPLBPlacementSuite/PlacementWithShouldDisappearReplicasTest"_test = [] { Cases().PlacementWithShouldDisappearReplicasTest(); };
        "TestPLBPlacementSuite/PlacementWithShouldDisappearPrimaryTest"_test = [] { Cases().PlacementWithShouldDisappearPrimaryTest(); };
        "TestPLBPlacementSuite/PlacementWithShouldDisappearPrimaryAndSwappedOutTest"_test = [] { Cases().PlacementWithShouldDisappearPrimaryAndSwappedOutTest(); };
        "TestPLBPlacementSuite/PlacementWithShouldDisappearPrimaryAndSwappedOutToLowCapacityNodeTest"_test = [] { Cases().PlacementWithShouldDisappearPrimaryAndSwappedOutToLowCapacityNodeTest(); };
        "TestPLBPlacementSuite/PlacementWithShouldDisappearPrimaryAndSwappedOutButNoSecondaryTest"_test = [] { Cases().PlacementWithShouldDisappearPrimaryAndSwappedOutButNoSecondaryTest(); };
        "TestPLBPlacementSuite/PlacementWithToBeDroppedAndOneExtraReplicaTest"_test = [] { Cases().PlacementWithToBeDroppedAndOneExtraReplicaTest(); };
        "TestPLBPlacementSuite/PlacementWithShouldDisappearAndPrimaryToBeSwappedOutTest"_test = [] { Cases().PlacementWithShouldDisappearAndPrimaryToBeSwappedOutTest(); };
        "TestPLBPlacementSuite/PlacementWithShouldDisappearAndPrimaryToBePlacedTest"_test = [] { Cases().PlacementWithShouldDisappearAndPrimaryToBePlacedTest(); };
        "TestPLBPlacementSuite/PlacementWithExtraReplicaTest"_test = [] { Cases().PlacementWithExtraReplicaTest(); };
        "TestPLBPlacementSuite/PlacementWithPrimaryToBeSwappedOutAndOneExtraReplicaTest"_test = [] { Cases().PlacementWithPrimaryToBeSwappedOutAndOneExtraReplicaTest(); };
        "TestPLBPlacementSuite/PlacementWithOneParititionInUpgradeAndAnotherPartitionWithTwoExtraReplicasTest"_test = [] { Cases().PlacementWithOneParititionInUpgradeAndAnotherPartitionWithTwoExtraReplicasTest(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeAndPreferLocationTest"_test = [] { Cases().PlacementWithUpgradeAndPreferLocationTest(); };
        "TestPLBPlacementSuite/PlacementWithOneParititionInUpgradeAndAnotherToBeCreatedTest"_test = [] { Cases().PlacementWithOneParititionInUpgradeAndAnotherToBeCreatedTest(); };
        "TestPLBPlacementSuite/PlacementWithParititionInUpgradeAndOnePrimaryToBeSwappedOut"_test = [] { Cases().PlacementWithParititionInUpgradeAndOnePrimaryToBeSwappedOut(); };
        "TestPLBPlacementSuite/PlacementWithUpgradePlaceReplicaBackAndFaultDomainTest"_test = [] { Cases().PlacementWithUpgradePlaceReplicaBackAndFaultDomainTest(); };
        "TestPLBPlacementSuite/PlacementWithNewReplicaToUnderloadedDomainTest"_test = [] { Cases().PlacementWithNewReplicaToUnderloadedDomainTest(); };
        "TestPLBPlacementSuite/PlacementWithApplicationScaleoutCountTest1"_test = [] { Cases().PlacementWithApplicationScaleoutCountTest1(); };
        "TestPLBPlacementSuite/PlacementWithApplicationScaleoutCountTest2"_test = [] { Cases().PlacementWithApplicationScaleoutCountTest2(); };
        "TestPLBPlacementSuite/PlacementWithApplicationScaleoutCountTest3"_test = [] { Cases().PlacementWithApplicationScaleoutCountTest3(); };
        "TestPLBPlacementSuite/PlacementWithApplicationScaleoutViolation"_test = [] { Cases().PlacementWithApplicationScaleoutViolation(); };
        "TestPLBPlacementSuite/PlacementWithWithApplicationCapacityTest1"_test = [] { Cases().PlacementWithWithApplicationCapacityTest1(); };
        "TestPLBPlacementSuite/PlacementWithWithApplicationCapacityTest2"_test = [] { Cases().PlacementWithWithApplicationCapacityTest2(); };
        "TestPLBPlacementSuite/PlacementWithWithApplicationCapacityTest3"_test = [] { Cases().PlacementWithWithApplicationCapacityTest3(); };
        "TestPLBPlacementSuite/PlacementWithApplicationCapacityAndDisappearingReplicas"_test = [] { Cases().PlacementWithApplicationCapacityAndDisappearingReplicas(); };
        "TestPLBPlacementSuite/PlacementWithApplicationAndClusterWideService"_test = [] { Cases().PlacementWithApplicationAndClusterWideService(); };
        "TestPLBPlacementSuite/PlacementALotOfParallelApplicationUpdatesTest"_test = [] { Cases().PlacementALotOfParallelApplicationUpdatesTest(); };
        "TestPLBPlacementSuite/PlacementWithApplicationReservationCapacityAndOutsideService"_test = [] { Cases().PlacementWithApplicationReservationCapacityAndOutsideService(); };
        "TestPLBPlacementSuite/PlacementWithApplicationAndOutsideServicePositiveNegative"_test = [] { Cases().PlacementWithApplicationAndOutsideServicePositiveNegative(); };
        "TestPLBPlacementSuite/PlacementWithApplicationReservationWithAppsCreationAndDeletion"_test = [] { Cases().PlacementWithApplicationReservationWithAppsCreationAndDeletion(); };
        "TestPLBPlacementSuite/PlacementWithBigLoads"_test = [] { Cases().PlacementWithBigLoads(); };
        "TestPLBPlacementSuite/PlacementWithAffinityUpgrade1"_test = [] { Cases().PlacementWithAffinityUpgrade1(); };
        "TestPLBPlacementSuite/PlacementWithAffinityUpgrade2"_test = [] { Cases().PlacementWithAffinityUpgrade2(); };
        "TestPLBPlacementSuite/ApplicationUpgradeWithReservedLoadAndAllignedAffinity"_test = [] { Cases().ApplicationUpgradeWithReservedLoadAndAllignedAffinity(); };
        "TestPLBPlacementSuite/PlacementWithStatelessServiceAndAlignedAffinity"_test = [] { Cases().PlacementWithStatelessServiceAndAlignedAffinity(); };
        "TestPLBPlacementSuite/PlacementSingletonPromoteSecondary"_test = [] { Cases().PlacementSingletonPromoteSecondary(); };
        "TestPLBPlacementSuite/PlacementWithDownNode"_test = [] { Cases().PlacementWithDownNode(); };
        "TestPLBPlacementSuite/PlacementWithDownNodesAndUD"_test = [] { Cases().PlacementWithDownNodesAndUD(); };
        "TestPLBPlacementSuite/PlacementWithDownNodesAndFD"_test = [] { Cases().PlacementWithDownNodesAndFD(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsInvertedSwap"_test = [] { Cases().PlacementWithUpgradeCompletedUDsInvertedSwap(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest1Inverted"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest1Inverted(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest1"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest1(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest2Inverted"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest2Inverted(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest2"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest2(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest3Inverted"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest3Inverted(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest3"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest3(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest4Inverted"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest4Inverted(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest4"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest4(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest5"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest5(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsTest6"_test = [] { Cases().PlacementWithUpgradeCompletedUDsTest6(); };
        "TestPLBPlacementSuite/BalancingExistingReplicaDuringPlacement"_test = [] { Cases().BalancingExistingReplicaDuringPlacement(); };
        "TestPLBPlacementSuite/ImprovePlacementWithSingleReplicaMove"_test = [] { Cases().ImprovePlacementWithSingleReplicaMove(); };
        "TestPLBPlacementSuite/ImprovePlacementWithMoveWithAffinity"_test = [] { Cases().ImprovePlacementWithMoveWithAffinity(); };
        "TestPLBPlacementSuite/ImprovePlacementWithMoveWithScaleoutCount"_test = [] { Cases().ImprovePlacementWithMoveWithScaleoutCount(); };
        "TestPLBPlacementSuite/ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithTwoReplicas"_test = [] { Cases().ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithTwoReplicas(); };
        "TestPLBPlacementSuite/ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithOneReplica"_test = [] { Cases().ImprovePlacementWithMoveWithScaleoutCountAndAffinityWithOneReplica(); };
        "TestPLBPlacementSuite/ImprovePlacementWithMoveWithSingleReplicaAndAffinity"_test = [] { Cases().ImprovePlacementWithMoveWithSingleReplicaAndAffinity(); };
        "TestPLBPlacementSuite/ImprovePlacementWithMoveWithSingleReplicaAndScaleoutCount"_test = [] { Cases().ImprovePlacementWithMoveWithSingleReplicaAndScaleoutCount(); };
        "TestPLBPlacementSuite/ImprovePlacementWithMovePreventTransientOverCommitNoMovement"_test = [] { Cases().ImprovePlacementWithMovePreventTransientOverCommitNoMovement(); };
        "TestPLBPlacementSuite/ImprovePlacementWithMovePreventTransientOverCommitCreateMovement"_test = [] { Cases().ImprovePlacementWithMovePreventTransientOverCommitCreateMovement(); };
        "TestPLBPlacementSuite/ImprovePlacementWithMoveBigTest"_test = [] { Cases().ImprovePlacementWithMoveBigTest(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementIncomingLoadFallbackTest"_test = [] { Cases().UseHeuristicDuringPlacementIncomingLoadFallbackTest(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementHalfEmptySpaceFallbackTest"_test = [] { Cases().UseHeuristicDuringPlacementHalfEmptySpaceFallbackTest(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementTestIncomingLoadFactor"_test = [] { Cases().UseHeuristicDuringPlacementTestIncomingLoadFactor(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementHalfEmptySpace"_test = [] { Cases().UseHeuristicDuringPlacementHalfEmptySpace(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementWithBothParameters1"_test = [] { Cases().UseHeuristicDuringPlacementWithBothParameters1(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementWithBothParameters2"_test = [] { Cases().UseHeuristicDuringPlacementWithBothParameters2(); };
        "TestPLBPlacementSuite/PlacementWithoutHeuristicAndDefragOn"_test = [] { Cases().PlacementWithoutHeuristicAndDefragOn(); };
        "TestPLBPlacementSuite/PlacementWithoutHeuristictWithMixedMetrics"_test = [] { Cases().PlacementWithoutHeuristictWithMixedMetrics(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementWithMixedMetrics"_test = [] { Cases().UseHeuristicDuringPlacementWithMixedMetrics(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementWithBlockListedNodes"_test = [] { Cases().UseHeuristicDuringPlacementWithBlockListedNodes(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementWithLocalDomains"_test = [] { Cases().UseHeuristicDuringPlacementWithLocalDomains(); };
        "TestPLBPlacementSuite/UseHeuristicDuringPlacementWithCheckAffinityForUpgrade"_test = [] { Cases().UseHeuristicDuringPlacementWithCheckAffinityForUpgrade(); };
        "TestPLBPlacementSuite/PromoteAndDrop"_test = [] { Cases().PromoteAndDrop(); };
        "TestPLBPlacementSuite/PlacementWithFaultDomainAndPlacementConstraintNodeSetTest"_test = [] { Cases().PlacementWithFaultDomainAndPlacementConstraintNodeSetTest(); };
        "TestPLBPlacementSuite/PlacementRespectBalancingScoreTargetUnderloadedNodes"_test = [] { Cases().PlacementRespectBalancingScoreTargetUnderloadedNodes(); };
        "TestPLBPlacementSuite/PlacementRespectBalancingScoreWithBalancingPlacementPolicy"_test = [] { Cases().PlacementRespectBalancingScoreWithBalancingPlacementPolicy(); };
        "TestPLBPlacementSuite/PlacementRespectBalancingScoreWithPackingPlacementPolicy"_test = [] { Cases().PlacementRespectBalancingScoreWithPackingPlacementPolicy(); };
        "TestPLBPlacementSuite/PlacementRespectBalancingScoreWithNoPreferencePlacementPolicy"_test = [] { Cases().PlacementRespectBalancingScoreWithNoPreferencePlacementPolicy(); };
        "TestPLBPlacementSuite/PlacementRespectBalancingScoreTargetUnderloadedNodesUnderHalfEmptySpace"_test = [] { Cases().PlacementRespectBalancingScoreTargetUnderloadedNodesUnderHalfEmptySpace(); };
        "TestPLBPlacementSuite/PlacementRespectBalancingScoreTargetUnderloadedNodesOverHalfEmptySpace"_test = [] { Cases().PlacementRespectBalancingScoreTargetUnderloadedNodesOverHalfEmptySpace(); };
        "TestPLBPlacementSuite/PlacementRespectBalancingScoreTargetUnderloadedNodesInfiniteCapacity"_test = [] { Cases().PlacementRespectBalancingScoreTargetUnderloadedNodesInfiniteCapacity(); };
        "TestPLBPlacementSuite/PrimaryReplicaMoveInUpgrade"_test = [] { Cases().PrimaryReplicaMoveInUpgrade(); };
        "TestPLBPlacementSuite/BatchPlacementTest1"_test = [] { Cases().BatchPlacementTest1(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsRelaxTest1"_test = [] { Cases().PlacementWithUpgradeCompletedUDsRelaxTest1(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsRelaxTest2"_test = [] { Cases().PlacementWithUpgradeCompletedUDsRelaxTest2(); };
        "TestPLBPlacementSuite/PlacementWithUpgradeCompletedUDsRelaxTest3"_test = [] { Cases().PlacementWithUpgradeCompletedUDsRelaxTest3(); };
        "TestPLBPlacementSuite/PreferredContainerPlacementBasicTest"_test = [] { Cases().PreferredContainerPlacementBasicTest(); };
        "TestPLBPlacementSuite/PreferredContainerPlacementBasicTestWithoutRG"_test = [] { Cases().PreferredContainerPlacementBasicTestWithoutRG(); };
        "TestPLBPlacementSuite/PreferredContainerPlacementWithNodePropertiesBasicTest"_test = [] { Cases().PreferredContainerPlacementWithNodePropertiesBasicTest(); };
        "TestPLBPlacementSuite/PreferredContainerPlacementWithNodeCapacityBasicTest"_test = [] { Cases().PreferredContainerPlacementWithNodeCapacityBasicTest(); };
        "TestPLBPlacementSuite/PreferredContainerPlacementWithNodeCapacityBasicTestWithoutRG"_test = [] { Cases().PreferredContainerPlacementWithNodeCapacityBasicTestWithoutRG(); };
        "TestPLBPlacementSuite/PreferredContainerPlacementNoBalancingTest"_test = [] { Cases().PreferredContainerPlacementNoBalancingTest(); };
        "TestPLBPlacementSuite/PreferredContainerPlacementCCWithAffinityTest"_test = [] { Cases().PreferredContainerPlacementCCWithAffinityTest(); };
        "TestPLBPlacementSuite/PreferredContainerPlacementBalanceOnSimilarNodesTest"_test = [] { Cases().PreferredContainerPlacementBalanceOnSimilarNodesTest(); };
        "TestPLBPlacementSuite/PlacementOnNodeWithShouldDisapperLoadTest"_test = [] { Cases().PlacementOnNodeWithShouldDisapperLoadTest(); };
        "TestPLBPlacementSuite/PlacementOnNodeWithShouldDisapperLoadTestFeatureSwitchOff"_test = [] { Cases().PlacementOnNodeWithShouldDisapperLoadTestFeatureSwitchOff(); };
    };
    }

    bool TestPLBPlacement::ClassSetup()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "Random seed: {0}", PLBConfig::GetConfig().InitialRandomSeed);

        fm_ = std::make_shared<TestFM>();

        upgradingFlag_.SetUpgrading(true);
        swappingPrimaryFlag_.SetSwappingPrimary(true);

        return true;
    }

    bool TestPLBPlacement::TestSetup()
    {
        fm_->Load();

        return true;
    }

    bool TestPLBPlacement::ClassCleanup()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "Cleaning up the class.");

        // Dispose PLB
        fm_->PLBTestHelper.Dispose();

        return true;
    }

    void TestPLBPlacement::PlacementOnNodeWithShouldDisapperLoadTestHelper(std::wstring const& testName, bool featureSwitch)
    {
        // 3 nodes with capacity 90 each:
        //  Node 0: 0 load, 50 disappearing load
        //  Node 1: 50 load
        //  Node 2: 40 load
        // New replica placement asking for 50, and the best target for balance is node 0.
        // Feature swtich on: do not allow placement on node 0, off: allow placement on node 0.
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, true);
        PLBConfigScopeChange(CountDisappearingLoadForSimulatedAnnealing, bool, featureSwitch);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"IDSU/90"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"IDSU/90"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"IDSU/90"));
        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"IDSU/1.0/50/50")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"IDSU/1.0/50/50")));
        plb.UpdateService(CreateServiceDescription(L"TestService3", L"TestType", true, CreateMetrics(L"IDSU/1.0/40/40")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0/V,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"P/2"), 0));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(1u == actionList.size()) << fatal;
        int expectedOnTwo = featureSwitch ? 1 : 0;
        int expectedOnZero = featureSwitch ? 0 : 1;
        expect(expectedOnTwo == CountIf(actionList, ActionMatch(L"1 add primary 2", value))) << fatal;
        expect(expectedOnZero == CountIf(actionList, ActionMatch(L"1 add primary 0", value))) << fatal;
        VerifyPLBAction(plb, L"NewReplicaPlacement");
    }


    void TestPLBPlacement::PlacementWithExistingReplicaMoveThrottleTestHelper(bool placementExpected)
    {
        PLBConfigScopeChange(MoveExistingReplicaForPlacement, bool, true);
        PLBConfigScopeChange(MaxPercentageToMoveForPlacement, double, 0.5);
        PLBConfigScopeChange(PLBActionRetryTimes, int, 1);
        PLBConfigScopeChange(PreventTransientOvercommit, bool, false);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        // Create 5 nodes with capaticy 10
        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithCapacity(i, L"MyMetric/10"));
        }

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/2/2")));
        plb.UpdateService(CreateServiceDescription(L"TestService2", L"TestType", true, CreateMetrics(L"MyMetric/1.0/9/9")));

        // Each node has two replica and load of 4, both replica need to be moved out to place the big replica of load 9
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/3, S/4"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1, S/0, S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/4, S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L""), 1));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(0 == actionList.size()) << fatal;

        // Refresh again and the scheduler action should be CreationWithMove
        fm_->RefreshPLB(Stopwatch::Now());
        actionList = GetActionListString(fm_->MoveActions);
        VerifyPLBAction(plb, L"NewReplicaPlacementWithMove");
        if (placementExpected)
        {
            expect(1 == CountIf(actionList, ActionMatch(L"4 add primary *", value))) << fatal;
        }
        else
        {
            expect(0 == actionList.size()) << fatal;
        }
    }

    void TestPLBPlacement::PlacementWithUpgradeAndStandByReplicasHelper(std::wstring testName, PlacementAndLoadBalancing & plb)
    {
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"MyMetric/100"));

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(4, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(5, L"MyMetric/50"));

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(6, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(7, L"MyMetric/200"));

        std::wstring testType = wformatString("{0}_Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}_Service", testName);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"MyMetric/1.0/100/50")));

        // add primary on node 3 expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L"P/2, SB/3/J"), 1, upgradingFlag_));

        // add secondary on node 5 expected
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(2), std::wstring(serviceName), 0, CreateReplicas(L"P/4, SB/5/K"), 1, upgradingFlag_));

        // no operation expected as there is no secondary to do the swap-out
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(3), std::wstring(serviceName), 0, CreateReplicas(L"P/6/I, SB/7"), 0, upgradingFlag_));

        // no operation expected as there is no secondary to do the swap-back
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0, SB/1/J"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(2u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"1 add primary 3", value))) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"2 add secondary 5", value))) << fatal;
    }

    void TestPLBPlacement::PlacementWithUpgradeWithDeactivatingNodesAndWithChildSt1Helper(
        std::wstring testName,
        PlacementAndLoadBalancing & plb,
        std::wstring & volatileParentService,
        std::wstring & volatileChildService,
        std::wstring & persistedParentService,
        std::wstring & persistedChildService)
    {
        PLBConfigScopeChange(CheckAlignedAffinityForUpgrade, bool, true);
        FailoverConfigScopeChange(IsSingletonReplicaMoveAllowedDuringUpgradeEntry, bool, true);

        int nodeId = 0;

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
            nodeId++, L"", L"",
            Reliability::NodeDeactivationIntent::None,
            Reliability::NodeDeactivationStatus::None));

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
            nodeId++, L"", L"",
            Reliability::NodeDeactivationIntent::Restart,
            Reliability::NodeDeactivationStatus::DeactivationComplete));

        plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
            nodeId++, L"", L"",
            Reliability::NodeDeactivationIntent::None,
            Reliability::NodeDeactivationStatus::None));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring parentType = wformatString("{0}_ParentType", testName);
        std::wstring childType = wformatString("{0}_ChildType", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(parentType), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(childType), std::set<NodeId>()));

        volatileParentService = wformatString("{0}_VolatileParentService", testName);
        volatileChildService = wformatString("{0}_VolatileChildService", testName);
        persistedParentService = wformatString("{0}_PersistedParentService", testName);
        persistedChildService = wformatString("{0}_PersistedChildService", testName);
        plb.UpdateService(CreateServiceDescription(volatileParentService, parentType, true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 1, false));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(volatileChildService, childType, true, volatileParentService, CreateMetrics(L""), false, 1, false));
        plb.UpdateService(CreateServiceDescription(persistedParentService, parentType, true, CreateMetrics(L""), FABRIC_MOVE_COST_LOW, false, 1, true));
        plb.UpdateService(CreateServiceDescriptionWithAffinity(persistedChildService, childType, true, persistedParentService, CreateMetrics(L""), false, 1, true));
    }

    void TestPLBPlacement::PlacementMissingReplicasWithQuorumBasedDomainHelper(PlacementAndLoadBalancing & plb, bool fdTreeExists)
    {
        std::wstring serviceType = L"TestType";
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(serviceType), std::set<NodeId>()));

        Reliability::FailoverUnitFlags::Flags noneFlag_;

        // stateFull services - target 7
        std::wstring serviceName = L"StatefulPackingService";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceType, true, L"", CreateMetrics(L""), false, 7));
        // replica difference is 2 - we expect to add 2 secondary replicas in the first domain
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0, S/4,S/5, S/6"), 2));

        // stateFull services - target 7, non-packing
        serviceName = L"StatefulNonPackingService";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(
            serviceName, serviceType, true, L"FDPolicy ~ Nonpacking", CreateMetrics(L""), false, 7));
        // replica difference is 5
        //  - we expect to add 1 secondary replicas in the second domain if FD tree exists
        //  - otherwise we expect to add 4 replicas, 2 in the first and 2 in the second domain
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L"P/0, S/6"), 5));

        // stateless services- target 7
        serviceName = L"StatelessPackingService";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceType, false, L"", CreateMetrics(L""), false, 7));
        // replica difference is 2 - we expect to add 2 secondary replicas in the first domain
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(serviceName), 0, CreateReplicas(L"I/0, I/4,I/5, I/6"), 2));

        // stateless services- target 5, non-packing
        serviceName = L"StatelessNonPackingService";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(
            serviceName, serviceType, false, L"FDPolicy ~ Nonpacking", CreateMetrics(L""), false, 7));
        // replica difference is 5
        //  - we expect to add 1 secondary replicas in the second domain if FD tree exists
        //  - otherwise we expect to add 4 replicas, 2 in the first and 2 in the second domain
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(serviceName), 0, CreateReplicas(L"I/0, I/6"), 5));

        // stateless services- target -1
        serviceName = L"StatelessOnEveryNodeService";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceType, false, L"", CreateMetrics(L""), true, INT_MAX));
        // replica difference is INT_MAX - we expect to add 3 secondary replicas in the first domain
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(4), std::wstring(serviceName), 0, CreateReplicas(L"I/0, I/4,I/5, I/6"), INT_MAX));

        // stateFull services - target 6
        serviceName = L"StatefulPackingService6";
        plb.UpdateService(CreateServiceDescriptionWithConstraint(serviceName, serviceType, true, L"", CreateMetrics(L""), false, 6));
        // replica difference is 2 - we expect to add 1 secondary replicas in the first domain
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(serviceName), 0, CreateReplicas(L"P/0, S/4,S/5, S/6"), 2));

        fm_->RefreshPLB(Stopwatch::Now());

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        if (fdTreeExists)
        {
            expect(10u == actionList.size()) << fatal;
            expect(2 == CountIf(actionList, ActionMatch(L"0 add secondary 1|2|3", value))) << fatal;
            expect(1 == CountIf(actionList, ActionMatch(L"1 add secondary 4|5", value))) << fatal;
            expect(2 == CountIf(actionList, ActionMatch(L"2 add instance 1|2|3", value))) << fatal;
            expect(1 == CountIf(actionList, ActionMatch(L"3 add instance 4|5", value))) << fatal;
            expect(3 == CountIf(actionList, ActionMatch(L"4 add instance 1|2|3", value))) << fatal;
            expect(1 == CountIf(actionList, ActionMatch(L"5 add secondary 1|2|3", value))) << fatal;
        }
        else
        {
            expect(16u == actionList.size()) << fatal;
            expect(2 == CountIf(actionList, ActionMatch(L"0 add secondary 1|2|3", value))) << fatal;
            expect(2 == CountIf(actionList, ActionMatch(L"1 add secondary 1|2|3", value))) << fatal;
            expect(2 == CountIf(actionList, ActionMatch(L"1 add secondary 4|5", value))) << fatal;
            expect(2 == CountIf(actionList, ActionMatch(L"2 add instance 1|2|3", value))) << fatal;
            expect(2 == CountIf(actionList, ActionMatch(L"3 add instance 1|2|3", value))) << fatal;
            expect(2 == CountIf(actionList, ActionMatch(L"3 add instance 4|5", value))) << fatal;
            expect(3 == CountIf(actionList, ActionMatch(L"4 add instance 1|2|3", value))) << fatal;
            expect(1 == CountIf(actionList, ActionMatch(L"5 add secondary 1|2|3", value))) << fatal;
        }
    }

    void TestPLBPlacement::NodeBufferPercentageWithPrimaryToBePlacedTest()
    {
        Trace.WriteInfo("PLBPlacementTestSource", "NodeBufferPercentageWithPrimaryToBePlacedTest");
        PLBConfig::KeyDoubleValueMap nodeBufferPercentageMap;
        nodeBufferPercentageMap.insert(std::make_pair(L"MyMetric", 0.2));
        PLBConfigScopeChange(NodeBufferPercentage, PLBConfig::KeyDoubleValueMap , nodeBufferPercentageMap);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"MyMetric/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"MyMetric/100"));

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        // J is the flag used by FM to mark PrimaryUpgradeLocation
        plb.UpdateService(CreateServiceDescription(L"TestService0", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0), std::wstring(L"TestService0"), 0, CreateReplicas(L"P/0, S/1/J"), 0, upgradingFlag_));

        plb.UpdateService(CreateServiceDescription(L"TestService1", L"TestType", true, CreateMetrics(L"MyMetric/1.0/50/30")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, P/1"), 0, upgradingFlag_));

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        // Secondary replica on node 1 should be upgraded to primary although it will violate NodeBufferPercentage
        expect(1u == actionList.size()) << fatal;
        expect(1u == CountIf(actionList, ActionMatch(L"0 swap primary 0<=>1", value))) << fatal;
    }

    void TestPLBPlacement::UseHeuristicDuringPlacementOfHugeBatchTest()
    {
        std::wstring testName = L"UseHeuristicDuringPlacementOfHugeBatchTest";
        Trace.WriteInfo("PLBPlacementTestSource", "{0}", testName);

        unsigned int nodeCapacity = 200;
        unsigned int replicaLoad = 1;
        unsigned int loadWeight = 1;
        int numOfNodes = 100;

        double percentOfFullNodes = 0.6;
        int numOfNewReplicas = 1000;
        int numOfFullNodes = (int)(percentOfFullNodes * (double)numOfNodes);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::wstring defragMetric = L"DefragMetric";
        PLBConfig::KeyBoolValueMap defragMetricMap;
        defragMetricMap.insert(std::make_pair(defragMetric, true));
        PLBConfigScopeChange(DefragmentationMetrics, PLBConfig::KeyBoolValueMap, defragMetricMap);

        PLBConfig::KeyDoubleValueMap placementHeuristicIncomingLoadFactor;
        placementHeuristicIncomingLoadFactor.insert(std::make_pair(defragMetric, 1.3));
        PLBConfigScopeChange(PlacementHeuristicIncomingLoadFactor,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicIncomingLoadFactor);

        PLBConfig::KeyDoubleValueMap placementHeuristicEmptySpacePercent;
        placementHeuristicEmptySpacePercent.insert(std::make_pair(defragMetric, 0.0));
        PLBConfigScopeChange(PlacementHeuristicEmptySpacePercent,
            PLBConfig::KeyDoubleValueMap,
            placementHeuristicEmptySpacePercent);

        for (int i = 0; i < numOfNodes; i++)
        {
            plb.UpdateNode(CreateNodeDescriptionWithFaultDomainAndCapacity(
                i,
                wformatString("dc0/r{0}", i%10),
                wformatString("{0}/{1}",
                defragMetric,
                StringUtility::ToWString<unsigned int>(nodeCapacity))));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        for (int i = 0; i < numOfFullNodes; i++)
        {
            for (int j = 0; j < (int)nodeCapacity; j++)
            {
                plb.UpdateService(CreateServiceDescription(
                    wformatString("I_AM_SERVICE_ON_NODE_{0}_RB_{1}", i + 1, j + 1),
                    L"TestType",
                    true,
                    CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                    defragMetric,
                    StringUtility::ToWString<unsigned int>(loadWeight),
                    StringUtility::ToWString<unsigned int>(replicaLoad)))));
                plb.UpdateFailoverUnit(FailoverUnitDescription(
                    CreateGuid(i * nodeCapacity + j + 1),
                    wformatString("I_AM_SERVICE_ON_NODE_{0}_RB_{1}", i + 1, j + 1),
                    0,
                    CreateReplicas(wformatString("P/{0}", StringUtility::ToWString<int>(i))),
                    0));
                fm_->FuMap.insert(std::make_pair<>(CreateGuid(i + 1),
                    std::move(FailoverUnitDescription(
                    CreateGuid(i * nodeCapacity + j + 1),
                    wformatString("I_AM_SERVICE_ON_NODE_{0}_RB_{1}", i + 1, j + 1),
                    0,
                    CreateReplicas(wformatString("P/{0}", StringUtility::ToWString<int>(i))),
                    0))));
            }
        }
        // Force processing of pending updates so that service can be created.
        plb.ProcessPendingUpdatesPeriodicTask();

        for (int i = 0; i < numOfNewReplicas; i++)
        {
            plb.UpdateService(CreateServiceDescription(
                wformatString("I_AM_PLACEMENT_SERVICE_{0}", i),
                L"TestType",
                true,
                CreateMetrics(wformatString("{0}/{1}/{2}/{2}",
                defragMetric,
                StringUtility::ToWString<unsigned int>(loadWeight),
                StringUtility::ToWString<unsigned int>(replicaLoad)))));
            plb.UpdateFailoverUnit(FailoverUnitDescription(
                CreateGuid(i + numOfNodes*nodeCapacity),
                wformatString("I_AM_PLACEMENT_SERVICE_{0}", i),
                0,
                CreateReplicas(L""),
                1));
            fm_->FuMap.insert(std::make_pair<>(CreateGuid(i + numOfNodes*nodeCapacity),
                std::move(FailoverUnitDescription(
                CreateGuid(i + numOfNodes*nodeCapacity),
                wformatString("I_AM_PLACEMENT_SERVICE_{0}", i),
                0,
                CreateReplicas(L""),
                1))));
        }

        fm_->RefreshPLB(Stopwatch::Now());
        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);
        expect(actionList.size() == numOfNewReplicas) << fatal;
        fm_->ApplyActions();
        fm_->UpdatePlb();

        //Get plb snapshot
        fm_->RefreshPLB(Stopwatch::Now());

        int numOfEmptyNodes = 0;
        for (int i = 0; i < numOfNodes; i++)
        {
            ServiceModel::NodeLoadInformationQueryResult queryResult;
            ErrorCode retValue = plb.GetNodeLoadInformationQueryResult(CreateNodeId(i), queryResult);
            expect(ErrorCodeValue::Success == retValue.ReadValue()) << fatal;
            expect(queryResult.NodeLoadMetricInformation.size() == 1) << fatal;
            if (queryResult.NodeLoadMetricInformation[0].NodeLoad == 0)
            {
                numOfEmptyNodes++;
            }
        }

        int expectedNumberOfFreeNodes = (numOfNodes - static_cast<int>(numOfNodes*percentOfFullNodes)) - static_cast<int>(ceil((numOfNewReplicas / static_cast<double>(nodeCapacity)) * 1.3));
        expect(numOfEmptyNodes == expectedNumberOfFreeNodes) << fatal;
    }
}
