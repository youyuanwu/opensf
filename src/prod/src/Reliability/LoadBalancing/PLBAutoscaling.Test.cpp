// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TestFM.h"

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

    StringLiteral const PLBAssertTestSource("PLBAssertTest");

    class TestPLBAutoscaling
    {
    protected:
        TestPLBAutoscaling() {
            expect(ClassSetup()) << fatal;
            expect(TestSetup()) << fatal;
        }
        bool ClassSetup();
        bool TestSetup();

        void PartitionsScalingTestHelper(std::wstring const& metricName, unsigned int mergeSplit = 0);

        std::shared_ptr<TestFM> fm_;
    };

    namespace TestPLBAutoscalingSuite
    {
    struct Cases : TestPLBAutoscaling
    {
        void AutoScalingBasicTest();
        void AutoScalingInvalidPolicyTest();
        void AutoScalingEdgeCaseScaling();
        void AutoScalingMultiPartitionTest();
        void AutoScalingMultipleServices();
        void AutoScalingMaxUnlimited();
        void AutoScalingTelemetryTest();
        void AutoScalingSplitMerge1();
        void AutoScalingSplitMerge2();
        void AutoScalingLimitsEnforcedTest();
        void AutoScalingIntervalsTest();
        void AutoScalingServiceUpdateTest();
        void AutoScalingDefaultLoadTest();
        void AutoScalingTriggeringMechanismTest();
        void AutoScalingWithQuorumLogicTest();
        void AutoScalingResourceLoadTestBasic();
        void AutoScalingPartitionsBasicTest();
        void AutoScalingNoReplicasBuilt();
        void AutoScalingPartitionsUpThenDownTest();
        void AutoScalingPartitionsWithMemoryResourceTest();
        void AutoScalingPartitionsWithCPUResourceTest();
        void AutoScalingPartitionsLimitsRespectedTest();
        void AutoScalingPartitionOnAverageAndPrimaryReplicaLoad();
        void AutoScalingPartitionsIntervalsTest();
        void AutoScalingPartitionsDomainMergeTest();
        void AutoScalingPartitionsDomainSplitTest();
        void AutoScalingPartitionsScaleFailureTest();
        void AutoScalingStatefulServiceUpdateLoadWithoutPrimary();
        void AutoScalingStatelessServiceUpdateLoadWithoutInstances();
    };

    void Cases::AutoScalingBasicTest()
    {
        // Test case: average load is over maximum --> expect target count increase.
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingBasicTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::move(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"Metric1", 90));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 1, CreateReplicas(L"S/0, S/1, S/2"), 1, Reliability::FailoverUnitFlags::Flags::None, false, false, 4));
        now = now + PLBConfig::GetConfig().MinPlacementInterval + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add instance 3|4", value))) << fatal;
    }

    void Cases::AutoScalingInvalidPolicyTest()
    {
        // This test verify default scale interval = 1sec, 
        // in case scale interval is not defined or when it is set to zero to avoid infinite loop in autoscaling
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingInvalidPolicyTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            0,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::move(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        plb.UpdateFailoverUnit(
            FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"Metric1", 90));

        auto scalingPolicy1 = CreateAutoScalingPolicyForService(
            L"servicefabric:/_CpuCores", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            0,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType1",
            true,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy1),
            CreateMetrics(L"Metric1/1.0/0/0"),
            3));


        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;

        // PLB should set new target partitions for TestService1.
        expect(INT_MAX == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;

        plb.UpdateFailoverUnit(
            FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 1, CreateReplicas(L"S/0, S/1, S/2"), 1, Reliability::FailoverUnitFlags::Flags::None, false, false, 4));
        now = now + PLBConfig::GetConfig().MinPlacementInterval + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add instance 3|4", value))) << fatal;
    }

    void Cases::AutoScalingEdgeCaseScaling()
    {
        // Test case: MaxTarget is above number of suitable nodes, autoscaler should not stuck. (3 nodes with A nodetype, 5 nodes in total)
        //             Placement    Current    Current    Autoscaling                         Should     Goal    
        //             constraint   replicas   target     MaxCount     MinCount   Increment   scale      target
        // Service 1:  A nodetype      5          5          -1            2           1        Up          3  - -1 should scale on all the available nodes
        // Service 2:  A nodetype      5          5          -1            2           1        No          5  - target shouldn't change even replicas are on invalid nodetype
        // Service 3:  A nodetype      5          5          -1            2           1        Down        4  - scale down should just lower target for increment

        // Service 4:  A nodetype      5          5           5            3           1        Up          5  - target should not be lowered due to number of proper nodes, if it is already above
        // Service 5:  A nodetype      5          5           5            3           1        No          5  - target should stay the same as no autoscaling action needed

        // Service 6:  A nodetype      5          5           5            1           3        Down        2  - target is lowered by increment no matter of valid nodes 

        // Service 7:  Nothing         5          5          -1            2           1        Up          5  - 5 nodes in total, scaleup should keep target on 5

        // Service 8:  A nodetype      3          3           4            2           1        Up          4  - only 3 valid nodes, but scaleup should set target to 4
        // Service 9:  Nothing         3          3           4            2           1        Up          4  - 5 valid nodes, scaleup should increase target to 4
        // Service 10: A nodetype      5          5          -1            4           1        Up          4  - same as 1, but shouldn't go below minimum count

        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingEdgeCaseScaling");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> nodeProp0;
        nodeProp0[L"Type"] = L"TypeA";
        std::map<std::wstring, std::wstring> nodeProp1;
        nodeProp1[L"Type"] = L"TypeB";
        std::map<std::wstring, std::wstring> nodeProp2;
        nodeProp2[L"Type"] = L"TypeB";
        std::map<std::wstring, std::wstring> nodeProp3;
        nodeProp3[L"Type"] = L"TypeA";
        std::map<std::wstring, std::wstring> nodeProp4;
        nodeProp4[L"Type"] = L"TypeA";

        plb.UpdateNode(CreateNodeDescription(0, std::wstring(), std::wstring(), std::move(nodeProp0), std::wstring(), true));
        plb.UpdateNode(CreateNodeDescription(1, std::wstring(), std::wstring(), std::move(nodeProp1), std::wstring(), true));
        plb.UpdateNode(CreateNodeDescription(2, std::wstring(), std::wstring(), std::move(nodeProp2), std::wstring(), true));
        plb.UpdateNode(CreateNodeDescription(3, std::wstring(), std::wstring(), std::move(nodeProp3), std::wstring(), true));
        plb.UpdateNode(CreateNodeDescription(4, std::wstring(), std::wstring(), std::move(nodeProp4), std::wstring(), true));
        

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy1 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            -1,         // Maximum Instance Count
            1);         // Scale Increment
        auto scalingPolicy2 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            -1,         // Maximum Instance Count
            1);         // Scale Increment
        auto scalingPolicy3 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            -1,         // Maximum Instance Count
            1);         // Scale Increment

        auto scalingPolicy4 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            3,          // Minimum Instance Count
            5,          // Maximum Instance Count
            1);         // Scale Increment
        auto scalingPolicy5 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            3,          // Minimum Instance Count
            5,          // Maximum Instance Count
            1);         // Scale Increment

        auto scalingPolicy6 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            1,          // Minimum Instance Count
            5,          // Maximum Instance Count
            3);         // Scale Increment

        auto scalingPolicy7 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            -1,         // Maximum Instance Count
            1);         // Scale Increment

        auto scalingPolicy8 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);         // Scale Increment
        auto scalingPolicy9 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);         // Scale Increment

        auto scalingPolicy10 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            4,          // Minimum Instance Count
            -1,         // Maximum Instance Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        plb.UpdateService( ServiceDescription(L"TestService1", L"TestType", std::wstring(L""), false, L"Type==TypeA",
            std::wstring(L""), true,	CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false,	1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy1)));

        plb.UpdateService(ServiceDescription(L"TestService2", L"TestType", std::wstring(L""), false, L"Type==TypeA",
            std::wstring(L""), true, CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy2)));

        plb.UpdateService(ServiceDescription(L"TestService3", L"TestType", std::wstring(L""), false, L"Type==TypeA",
            std::wstring(L""), true, CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy3)));

        plb.UpdateService(ServiceDescription(L"TestService4", L"TestType", std::wstring(L""), false, L"Type==TypeA",
            std::wstring(L""), true, CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy4)));

        plb.UpdateService(ServiceDescription(L"TestService5", L"TestType", std::wstring(L""), false, L"Type==TypeA",
            std::wstring(L""), true, CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy5)));

        plb.UpdateService(ServiceDescription(L"TestService6", L"TestType", std::wstring(L""), false, L"Type==TypeA",
            std::wstring(L""), true, CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy6)));

        plb.UpdateService(ServiceDescription(L"TestService7", L"TestType", std::wstring(L""), false, L"",
            std::wstring(L""), true, CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy7)));

        plb.UpdateService(ServiceDescription(L"TestService8", L"TestType", std::wstring(L""), false, L"Type==TypeA",
            std::wstring(L""), true, CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy8)));

        plb.UpdateService(ServiceDescription(L"TestService9", L"TestType", std::wstring(L""), false, L"",
            std::wstring(L""), true, CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy9)));

        plb.UpdateService(ServiceDescription(L"TestService10", L"TestType", std::wstring(L""), false, L"Type==TypeA",
            std::wstring(L""), true, CreateMetrics(L"Metric1/1.0/10/10"), FABRIC_MOVE_COST_LOW, false, 1, 7, true,
            ServiceModel::ServicePackageIdentifier(), ServiceModel::ServicePackageActivationMode::ExclusiveProcess, 0, std::move(scalingPolicy10)));


        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, S/1, S/2, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 5));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0, S/1, S/2, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 5));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService3"), 0, CreateReplicas(L"S/0, S/1, S/2, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 5));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService4"), 0, CreateReplicas(L"S/0, S/1, S/2, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 5));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService5"), 0, CreateReplicas(L"S/0, S/1, S/2, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 5));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService6"), 0, CreateReplicas(L"S/0, S/1, S/2, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 5));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(6), std::wstring(L"TestService7"), 0, CreateReplicas(L"S/0, S/1, S/2, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 5));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(7), std::wstring(L"TestService8"), 0, CreateReplicas(L"S/0, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(8), std::wstring(L"TestService9"), 0, CreateReplicas(L"S/0, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(9), std::wstring(L"TestService10"), 0, CreateReplicas(L"S/0, S/1, S/2, S/3, S/4"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 5));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"Metric1", 150));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService3", L"Metric1", 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(3, L"TestService4", L"Metric1", 150));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(5, L"TestService6", L"Metric1", 1));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(6, L"TestService7", L"Metric1", 150));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(7, L"TestService8", L"Metric1", 150));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(8, L"TestService9", L"Metric1", 150));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(9, L"TestService10", L"Metric1", 150));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        expect(3 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(1))) << fatal; //-1 is not changed
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(2))) << fatal;
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(3))) << fatal;
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(4))) << fatal; //-1 is not changed
        expect(2 == fm_->GetTargetReplicaCountForPartition(CreateGuid(5))) << fatal;
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(6))) << fatal; //-1 is not changed
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(7))) << fatal;
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(8))) << fatal;
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(9))) << fatal;
    }

    void Cases::AutoScalingMultiPartitionTest()
    {
        // Test case: 
        //      Partition 0: average load is over maximum  --> target count increase.
        //      Partition 1: average load is below minimum --> target count decrease.
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingBasicTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::move(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"Metric1", 90));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService", L"Metric1", 5));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
        expect(2 == fm_->GetTargetReplicaCountForPartition(CreateGuid(1))) << fatal;
    }

    void Cases::AutoScalingMultipleServices()
    {
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingMultipleServices");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy1 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            5,          // Maximum Instance Count
            1);         // Scale Increment

        auto scalingPolicy2 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            3,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            5,          // Maximum Instance Count
            2);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::move(scalingPolicy1),
            CreateMetrics(L"Metric1/1.0/0/0")));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType",
            false,
            3,
            std::move(scalingPolicy2),
            CreateMetrics(L"Metric1/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"Metric1", 1000));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService2", L"Metric1", 1000));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(1);
        fm_->RefreshPLB(now);

        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(1))) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 1, CreateReplicas(L"S/0, S/1,S/2,S/3"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 4));

        now = now + TimeSpan::FromSeconds(2);
        fm_->RefreshPLB(now);

        expect(5 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
        expect(5 == fm_->GetTargetReplicaCountForPartition(CreateGuid(1))) << fatal;
    }

    void Cases::AutoScalingMaxUnlimited()
    {
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingMaxUnlimited");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            -1,         // Maximum Instance Count
            10);        // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::move(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"Metric1", 90));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        // Since there are only 5 nodes, targetReplicaCount should become 5 (scaling to every node due to -1).
        expect(5 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 2, CreateReplicas(L"S/0, S/1, S/2"), 2, Reliability::FailoverUnitFlags::Flags::None, false, false, 13));
        now = now + PLBConfig::GetConfig().MinPlacementInterval + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(2u == actionList.size()) << fatal;
        expect(2 == CountIf(actionList, ActionMatch(L"0 add instance *", value))) << fatal;
    }

    void Cases::AutoScalingTelemetryTest()
    {
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingTelemetryTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto now = Stopwatch::Now();

        auto scalingPolicy1 = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1) ;        // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy1),
            CreateMetrics(L"Metric1/1.0/0/0"),
            1));

        auto scalingPolicy2 = CreateAutoScalingPolicyForPartition(
            L"servicefabric:/_CpuCores", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,         // Maximum Instance Count
            1);        // Scale Increment

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType",
            false,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy2),
            CreateMetrics(L""),
            1));

        fm_->RefreshPLB(now);

        PlacementAndLoadBalancingTestHelper const& plbTestHelper = fm_->PLBTestHelper;
        expect(plbTestHelper.CheckAutoScalingStatistics(L"Metric1", 1)) << fatal;
        expect(plbTestHelper.CheckAutoScalingStatistics(L"servicefabric:/_CpuCores", 1)) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType",
            false,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(),
            CreateMetrics(L""),
            1));

        fm_->RefreshPLB(now);
        expect(plbTestHelper.CheckAutoScalingStatistics(L"servicefabric:/_CpuCores", 0)) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy1),
            CreateMetrics(L"Metric1/1.0/0/0"),
            2));
        fm_->RefreshPLB(now);
        expect(plbTestHelper.CheckAutoScalingStatistics(L"Metric1", 2)) << fatal;
    }


    void Cases::AutoScalingSplitMerge1()
    {
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingSplitMerge1");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(SplitDomainEnabled, bool, true);

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            2);        // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::move(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"Metric1", 90));


        plb.UpdateService(CreateServiceDescription(
            std::wstring(L"TestService2"),
            std::wstring(L"TestType"),
            false,
            CreateMetrics(L"Metric2/1.0/3/3")));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;

        //now domains are merged
        plb.UpdateService(CreateServiceDescription(
            std::wstring(L"TestService2"),
            std::wstring(L"TestType"),
            false,
            CreateMetrics(L"Metric1/1.0/3/3")));

        fm_->Clear();
        fm_->RefreshPLB(now);
        //even though the time has not expired we should be sending updates to FM
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;

        //now we split again
        plb.UpdateService(CreateServiceDescription(
            std::wstring(L"TestService2"),
            std::wstring(L"TestType"),
            false,
            CreateMetrics(L"Metric2/1.0/3/3")));

        fm_->Clear();
        fm_->RefreshPLB(now);
        //even though the time has not expired we should be sending updates to FM
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
    }

    void Cases::AutoScalingSplitMerge2()
    {
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingSplitMerge2");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(SplitDomainEnabled, bool, true);

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            2);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::move(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"Metric1", 90));

        //domains have merged
        plb.UpdateService(CreateServiceDescription(
            std::wstring(L"TestService2"),
            std::wstring(L"TestType"),
            false,
            CreateMetrics(L"Metric1/1.0/3/3")));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        //after merge we should perserve the queue of pending services
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
    }

    void Cases::AutoScalingLimitsEnforcedTest()
    {
        // Test cases:
        //    - Do not decrease instance count if it will go below minimum.
        //    - Do not increase instance count if it will go above maximum.
        std::wstring testName = L"AutoScalingLimitsEnforcedTest";
        Trace.WriteInfo("PLBAutoscalingTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);        // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(L"TestService1", L"TestType1", false, 3, std::move(scalingPolicy), CreateMetrics(L"Metric1/1.0/0/0")));

        // FT 0: 4 instances, target is 4, avg load > 40
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, S/1, S/2, S/3"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 4));
        // FT 1: 2 instances, target is 2, avg load < 20
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, S/1"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 2));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"Metric1", 300));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService2", L"Metric1", 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // Check that nothing has scaled.
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(1))) << fatal;
    }

    void Cases::AutoScalingIntervalsTest()
    {
        // Test cases:
        //  - Load over average, but auto-scale interval has not passed.
        //  - Return load below average, expect auto-scale to do nothing.
        //  - Go over average, and increase.
        std::wstring testName = L"AutoScalingIntervalsTest";
        Trace.WriteInfo("PLBAutoscalingTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            40,         // Upper Load Threshold
            300,        // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(L"TestService1", L"TestType1", false, 3, std::move(scalingPolicy), CreateMetrics(L"Metric1/1.0/0/0")));

        // FT 0: 3 instances, target is 3, avg load > 40
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"Metric1", 300));
        plb.ProcessPendingUpdatesPeriodicTask();

        auto now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        // Check that nothing has scaled (timeout not elapsed).
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;

        // Return the load below average, timeout passes now.
        std::map<Federation::NodeId, unsigned int> instanceLoads;
        instanceLoads[CreateNodeId(0)] = 30;
        instanceLoads[CreateNodeId(1)] = 29;
        instanceLoads[CreateNodeId(2)] = 31;
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"Metric1", 0, instanceLoads, false));

        // 300s is auto-scaling interval, so this should suffice
        now = now + TimeSpan::FromSeconds(400);
        fm_->RefreshPLB(now);

        // Check that nothing has scaled (average load is below limit).
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;

        // Return the load above average, timeout passes now.
        instanceLoads[CreateNodeId(0)] = 50;
        instanceLoads[CreateNodeId(1)] = 41;
        instanceLoads[CreateNodeId(2)] = 59;
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"Metric1", 0, instanceLoads, false));
        plb.ProcessPendingUpdatesPeriodicTask();

        // 300s is auto-scaling interval, so this should suffice
        now = now + TimeSpan::FromSeconds(400);
        fm_->RefreshPLB(now);

        // Check that nothing has scaled (average load is below limit).
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
    }

    void Cases::AutoScalingServiceUpdateTest()
    {
        // Test cases:
        //  - Create service with AS, change load to trigger, then update service to remove AS.
        //  - Create service without AS, change load to trigger, then update service to add AS.
        std::wstring testName = L"AutoScalingServiceUpdateTest";
        Trace.WriteInfo("PLBAutoscalingTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);        // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>()));
        // Test service 1 has auto-scale.
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType1",
            false,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        // Test service 1 does not have auto-scale.
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType1",
            false,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(),
            CreateMetrics(L"Metric1/1.0/0/0")));

        // FT 0: 3 instances, target is 3, avg load > 40
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"Metric1", 300));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", L"Metric1", 300));

        plb.ProcessPendingUpdatesPeriodicTask();

        // Update services: remove AS from TestService1, add AS to TestService2
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType1",
            false,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(),
            CreateMetrics(L"Metric1/1.0/0/0")));

        // Test service 1 does not have auto-scale.
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType1",
            false,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(1))) << fatal;
    }

    void Cases::AutoScalingDefaultLoadTest()
    {
        // Test case:
        //  - Default load is above maximum, so we scale up immediately.
        //  - Default load changes to be below minimum, so we scale down.
        //  - Go over average, and increase.
        std::wstring testName = L"AutoScalingDefaultLoadTest";
        Trace.WriteInfo("PLBAutoscalingTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 4; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            40,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);        // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType1",
            false,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/100/100")));

        // FT 0: 3 instances, target is 3
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));
        plb.ProcessPendingUpdatesPeriodicTask();

        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(400);
        fm_->RefreshPLB(now);

        // Default load is 100: it's > 40 so scale up.
        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType1",
            false,
            4,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/5/5")));

        // FT 0: 4 instances, target is 4
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 1, CreateReplicas(L"S/0, S/1, S/2, S/3"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 4));

        now = now + TimeSpan::FromSeconds(400);
        fm_->RefreshPLB(now);

        // Scale down based on default load.
        expect(3 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
    }

    void Cases::AutoScalingTriggeringMechanismTest()
    {
        // Test case:
        //  - Partition's target replica count is 4, which is equal to MaxInstanceCount.
        //  - Partition has only 3 up replicas.
        //  - Sanity check: partition should not be scaled (we care only about target, not up replica count).
        std::wstring testName = L"AutoScalingTriggeringMechanismTest";
        Trace.WriteInfo("PLBAutoscalingTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);        // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService",
            L"TestType",
            false,
            3,
            std::move(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 4));

        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", L"Metric1", 90));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should not set new target replica count for this partition.
        expect(-1 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;
    }

    void Cases::AutoScalingWithQuorumLogicTest()
    {
        // Test case:
        //  - Partition will be in FD and UD violation if we are respecting +-1 logic.
        //  - Quorum-based switches are off, but auto-scaling should force PLB to use quorum-based logic.
        //  - No violation should be reported.
        std::wstring testName = L"AutoScalingDefaultLoadTest";
        Trace.WriteInfo("PLBAutoscalingTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        // All Quorum-based logic is turned off.
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerUpgradeDomains, bool, false);
        PLBConfigScopeChange(QuorumBasedReplicaDistributionPerFaultDomains, bool, false);
        PLBConfigScopeChange(QuorumBasedLogicAutoSwitch, bool, false);

        plb.UpdateNode(CreateNodeDescription(0, L"fd:/0", L"0"));
        plb.UpdateNode(CreateNodeDescription(1, L"fd:/0", L"0"));
        plb.UpdateNode(CreateNodeDescription(2, L"fd:/1", L"1"));
        plb.UpdateNode(CreateNodeDescription(3, L"fd:/1", L"1"));
        plb.UpdateNode(CreateNodeDescription(4, L"fd:/2", L"2"));
        plb.UpdateNode(CreateNodeDescription(5, L"fd:/2", L"2"));
        plb.UpdateNode(CreateNodeDescription(6, L"fd:/3", L"3"));
        plb.UpdateNode(CreateNodeDescription(7, L"fd:/3", L"3"));

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            40,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            8,          // Maximum Instance Count
            1);        // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType1"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType1",
            false,
            6,
            std::move(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0")));

        // FT 0: 6 instances, target is 6, all instances on nodes 0-5 (2 per FD and UD for domains 0, 1, 2).
        // Domain 3 is empty, but this is not a problem because auto-scale should force quorum logic.
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(0),
            std::wstring(L"TestService1"),
            0,
            CreateReplicas(L"S/0, S/1, S/2, S/3, S/4, S/5"),
            0,
            Reliability::FailoverUnitFlags::Flags::None,
            false,
            false,
            6));
        plb.ProcessPendingUpdatesPeriodicTask();

        auto now = Stopwatch::Now();
        fm_->RefreshPLB(now);
        VerifyPLBAction(plb, L"NoActionNeeded");
    }

    void Cases::AutoScalingResourceLoadTestBasic()
    {
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingResourceLoadTestBasic");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        std::wstring metricName = *ServiceModel::Constants::SystemMetricNameMemoryInMB;

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForPartition(
            metricName, // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Instance Count
            4,          // Maximum Instance Count
            1);        // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));

        std::vector<ServiceMetric> metricList;
        std::wstring metricNameBackup = metricName;

        metricList.push_back(ServiceMetric(std::move(metricNameBackup), 1.0, 0, 0));

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(L"TestService", L"TestType", false, 3, std::move(scalingPolicy), std::move(metricList)));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 0, CreateReplicas(L"S/1, S/2, S/3"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 3));

        std::map<Federation::NodeId, unsigned int> loads;
        loads.insert({ CreateNodeId(1), 30 });
        loads.insert({ CreateNodeId(2), 30 });
        loads.insert({ CreateNodeId(3), 30 });
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService", metricName, 0, loads, false));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now() + TimeSpan::FromSeconds(3));

        expect(4 == fm_->GetTargetReplicaCountForPartition(CreateGuid(0))) << fatal;

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService"), 1, CreateReplicas(L"S/1, S/2, S/3"), 1, Reliability::FailoverUnitFlags::Flags::None, false, false, 4));

        fm_->RefreshPLB(Stopwatch::Now() + TimeSpan::FromSeconds(3));

        std::vector<std::wstring> actionList = GetActionListString(fm_->MoveActions);

        expect(1u == actionList.size()) << fatal;
        expect(1 == CountIf(actionList, ActionMatch(L"0 add instance 0|4", value))) << fatal;
    }

    void Cases::AutoScalingPartitionsBasicTest()
    {
        // Test case: average load for two services is over maximum and below minimum
        //      --> expect target count increase and decrease.
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionsBasicTest");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForService(
            L"Metric1", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0"),
            3));

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType",
            true,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0"),
            3));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Average primary load is 120 / 3 = 40 --> Increase partition count
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"Metric1", 90, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", L"Metric1", 15, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService1", L"Metric1", 15, 0));

        // Second service
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Average primary load is 21 / 3 = 7 --> Decrease partition count
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(3, L"TestService2", L"Metric1", 19, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService2", L"Metric1", 1, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(5, L"TestService2", L"Metric1", 1, 0));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
        expect(-1 == fm_->GetPartitionCountChangeForService(L"TestService2")) << fatal;
    }

    void Cases::AutoScalingNoReplicasBuilt()
    {
        //Here we are checking that when no replicas are available no scaling will happen
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingNoReplicasBuilt");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }

        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForService(
            L"servicefabric:/_CpuCores", // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0"),
            3));


        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(INT_MAX == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
    }

    void Cases::AutoScalingPartitionsUpThenDownTest()
    {
        // Test case: average load for one service is above the upper threshold.
        //          Service is scaled up by adding one partition.
        //          Service is updated so that load is below lower threshold.
        //          Service is scaled down by removin gone partition.
        //          Second service does exactly the opposite.
        //  Purpose: Basic test for update of auto scaling properties.
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionsUpThenDownTest");
        PartitionsScalingTestHelper(L"Metric1");
    }

    void Cases::AutoScalingPartitionsWithMemoryResourceTest()
    {
        // Same as AutoScalingPartitionsUpThenDownTest, only with memory resource
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionsWithMemoryResourceTest");
        PartitionsScalingTestHelper(*ServiceModel::Constants::SystemMetricNameMemoryInMB);
    }

    void Cases::AutoScalingPartitionsWithCPUResourceTest()
    {
        // Same as AutoScalingPartitionsUpThenDownTest, only with CPU resource
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionsWithCPUResourceTest");
        PartitionsScalingTestHelper(*ServiceModel::Constants::SystemMetricNameCpuCores);
    }

    void Cases::AutoScalingPartitionsLimitsRespectedTest()
    {
        // Check that both upper and lower limits are respected.
        // Scale increment will be 100, but we can add or remove only 1 partition due to limits.
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionsLimitsRespectedTest");
        std::wstring metricName = L"Metric1";
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));

        plb.UpdateNode(CreateNodeDescription(1));

        plb.UpdateNode(CreateNodeDescription(2));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::vector<ServiceMetric> defaultMetrics;
        std::wstring metricNameBackup = metricName;

        defaultMetrics.push_back(ServiceMetric(std::move(metricNameBackup), 1.0, 0, 0));

        auto scalingPolicy1 = CreateAutoScalingPolicyForService(
            metricName, // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            100,        // Scale Increment
            true);      // UseOnlyPrimaryLoad

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy1),
            std::vector<ServiceMetric>(defaultMetrics),
            3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Average primary load is 120 / 3 = 40 --> Increase partition count
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", metricName, 90, 150));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", metricName, 15, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService1", metricName, 15, 0));


        auto scalingPolicy2 = CreateAutoScalingPolicyForService(
            metricName, // metricName
            100,        // Lower Load Threshold
            200,        // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            100);       // Scale Increment

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType",
            false,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy2),
            std::vector<ServiceMetric>(defaultMetrics),
            3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Average load is 12 / 3 = 40 --> Decrease partition count
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(3, L"TestService2", metricName, 90));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService2", metricName, 15));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(5, L"TestService2", metricName, 15));

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
        expect(-1 == fm_->GetPartitionCountChangeForService(L"TestService2")) << fatal;
    }

    void Cases::AutoScalingPartitionOnAverageAndPrimaryReplicaLoad()
    {
        // Check that stateful services can scale by average and by primary replica load only.
        // 2 services scales different due to UseOnlyPrimaryLoad flag.
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionOnAverageAndPrimaryReplicaLoad");

        std::wstring metricName = L"Metric1";

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));

        PLBConfigScopeChange(UseSeparateSecondaryLoad, bool, false);

        plb.ProcessPendingUpdatesPeriodicTask();
        auto now = Stopwatch::Now();
        fm_->RefreshPLB(now);

        std::vector<ServiceMetric> defaultMetrics;
        std::wstring metricNameBackup = metricName;

        defaultMetrics.push_back(ServiceMetric(std::move(metricNameBackup), 1.0, 0, 0));

        auto scalingPolicy1 = CreateAutoScalingPolicyForService(
            metricName, // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            100,        // Scale Increment
            true);      // UseOnlyPrimaryLoad

        auto scalingPolicy2 = CreateAutoScalingPolicyForService(
            metricName, // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            100,        // Scale Increment
            false);     // UseOnlyPrimaryLoad
        
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy1),
            std::vector<ServiceMetric>(defaultMetrics),
            3));

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType",
            true,
            3,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy2),
            std::vector<ServiceMetric>(defaultMetrics),
            3));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/1, S/2, S/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/2, S/0, S/1"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Use load of only primary replicas
        // Average primary load is 18 < 20 there should be no repartitioning
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"Metric1", 18, 24));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", L"Metric1", 18, 24));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService1", L"Metric1", 18, 24));

        // Second service
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/0, S/1, S/2"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/1, S/2, S/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L"P/2, S/0, S/1"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Use average load of all replicas
        // Average load is (18+24*2)/3=22 > 20, new partition should be added
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(3, L"TestService2", L"Metric1", 18, 24));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService2", L"Metric1", 18, 24));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(5, L"TestService2", L"Metric1", 18, 24));

        plb.ProcessPendingUpdatesPeriodicTask();
        now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target partition count for service2
        expect(INT_MAX == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService2")) << fatal;

        // Now average primary load is 22 > 20, so service1 should also be scaled up
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"Metric1", 22, 2));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", L"Metric1", 22, 2));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService1", L"Metric1", 22, 2));

        plb.ProcessPendingUpdatesPeriodicTask();
        now = Stopwatch::Now() + TimeSpan::FromSeconds(20);
        fm_->RefreshPLB(now);

        // PLB should set new target partition count for service1
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
    }

    void Cases::AutoScalingPartitionsIntervalsTest()
    {
        // Check that scaling interval is respected. check it also with service update.
        // Test case:
        //      PLB auto scales the service.
        //      Service is updated to reflect the new partition count and scale interval increased.
        //      Call refresh before interval has passed - nothing should happen.
        //      One more refresh after the interval has passed.
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionsScaleFailureTest");
        std::wstring metricName = L"Metric1";
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::vector<ServiceMetric> defaultMetrics;
        std::wstring metricNameBackup = metricName;

        defaultMetrics.push_back(ServiceMetric(std::move(metricNameBackup), 1.0, 0, 0));

        auto scalingPolicy = CreateAutoScalingPolicyForService(
            metricName, // metricName
            1,          // Lower Load Threshold
            5,          // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            5,          // Maximum Partition Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            1,
            std::move(scalingPolicy),
            std::vector<ServiceMetric>(defaultMetrics),
            3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Average primary load is 120 / 3 = 40 --> Increase partition count
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", metricName, 90, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", metricName, 15, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService1", metricName, 15, 0));

        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
        fm_->PLBTestHelper.ClearPendingRepartitions();

        // Update service, increase scale interval and add one more partition.
        scalingPolicy = CreateAutoScalingPolicyForService(
            metricName, // metricName
            1,          // Lower Load Threshold
            5,          // Upper Load Threshold
            100,        // Scale Interval In Seconds
            2,          // Minimum Partition Count
            5,          // Maximum Partition Count
            1);         // Scale Increment
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            1,
            std::move(scalingPolicy),
            std::vector<ServiceMetric>(defaultMetrics),
            4));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Average load is above the threshold, but interval did not pass
        now = now + TimeSpan::FromSeconds(50);
        fm_->RefreshPLB(now);
        expect(INT_MAX == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;

        // Now the interval has passed. One more partition should be added.

        now = now + TimeSpan::FromSeconds(120);
        fm_->RefreshPLB(now);
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
    }

    void Cases::AutoScalingPartitionsDomainMergeTest()
    {
        // Check that auto scaling is preserved on domain merge.
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionsDomainMergeTest");
        PartitionsScalingTestHelper(L"Metric1", 1);
    }

    void Cases::AutoScalingPartitionsDomainSplitTest()
    {
        // Check that auto scaling is preserved on domain split.
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionsDomainSplitTest");
        PartitionsScalingTestHelper(L"Metric1", 2);
    }

    void Cases::AutoScalingPartitionsScaleFailureTest()
    {
        // Check that auto scaling reacts well on failure in repartitioning.
        // Test case:
        //      PLB should attempt to auto scale the service.
        //      No update from FM - AutoScaler should hold on.
        //      Update that auto scaling has failed
        //      PLB should retry auto scaling operation
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingPartitionsScaleFailureTest");
        std::wstring metricName = L"Metric1";
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::vector<ServiceMetric> defaultMetrics;
        std::wstring metricNameBackup = metricName;

        defaultMetrics.push_back(ServiceMetric(std::move(metricNameBackup), 1.0, 0, 0));

        auto scalingPolicy1 = CreateAutoScalingPolicyForService(
            metricName, // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            1);       // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy1),
            std::vector<ServiceMetric>(defaultMetrics),
            3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Average primary load is 120 / 3 = 40 --> Increase partition count
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", metricName, 90, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", metricName, 15, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService1", metricName, 15, 0));

        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
        fm_->PLBTestHelper.ClearPendingRepartitions();

        // After 20 seconds still not update from FM. PLB should not attempt auto scaling.
        now = now + TimeSpan::FromSeconds(20);
        fm_->RefreshPLB(now);
        expect(INT_MAX == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;

        // Repartition has failed, PLB should attempt again.
        fm_->PLBTestHelper.InduceRepartitioningFailure(L"TestService1", Common::ErrorCodeValue::Timeout);

        now = now + TimeSpan::FromSeconds(20);
        fm_->RefreshPLB(now);
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
    }

    void Cases::AutoScalingStatefulServiceUpdateLoadWithoutPrimary()
    {
        // This test is updating load for partition that doesn't have primary replica
        // and checks that we'll guard from asserting
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingStatefulServiceUpdateLoadWithoutPrimary");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        plb.ProcessPendingUpdatesPeriodicTask();

       auto scalingPolicy = CreateAutoScalingPolicyForService(
            L"servicefabric:/_CpuCores", // metricName
            1,         // Lower Load Threshold
            3,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy),
            CreateMetrics(L""),
            3));

        // Create a failoverUnit without primary replica
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L""),0));
        plb.Refresh(Stopwatch::Now());

        // Update load for CPU metric although there is no primary
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"servicefabric:/_CpuCores", 2, 0));
        plb.Refresh(Stopwatch::Now());
    }

    void Cases::AutoScalingStatelessServiceUpdateLoadWithoutInstances()
    {
        // This test is updating load for partition that doesn't have instances
        // and checks that no asserts will happen
        Trace.WriteInfo("PLBAutoscalingTestSource", "AutoScalingStatelessServiceUpdateLoadWithoutInstances");
        PlacementAndLoadBalancing & plb = fm_->PLB;

        for (int i = 0; i < 5; i++)
        {
            plb.UpdateNode(CreateNodeDescription(i));
        }
        plb.ProcessPendingUpdatesPeriodicTask();

        auto scalingPolicy = CreateAutoScalingPolicyForService(
            L"servicefabric:/_CpuCores", // metricName
            1,         // Lower Load Threshold
            3,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            false,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy),
            CreateMetrics(L"Metric1/1.0/0/0"),
            3));

        // Create a failoverUnit without instances
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L""), 0));
        plb.Refresh(Stopwatch::Now());

        // Update load for Memory metric although there are no instances
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", L"servicefabric:/_MemoryInMB", 2000));
        plb.Refresh(Stopwatch::Now());
    }

    static const boost::ut::suite<"TestPLBAutoscalingSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestPLBAutoscalingSuite/AutoScalingBasicTest"_test = [] { Cases().AutoScalingBasicTest(); };
        "TestPLBAutoscalingSuite/AutoScalingInvalidPolicyTest"_test = [] { Cases().AutoScalingInvalidPolicyTest(); };
        "TestPLBAutoscalingSuite/AutoScalingEdgeCaseScaling"_test = [] { Cases().AutoScalingEdgeCaseScaling(); };
        "TestPLBAutoscalingSuite/AutoScalingMultiPartitionTest"_test = [] { Cases().AutoScalingMultiPartitionTest(); };
        "TestPLBAutoscalingSuite/AutoScalingMultipleServices"_test = [] { Cases().AutoScalingMultipleServices(); };
        "TestPLBAutoscalingSuite/AutoScalingMaxUnlimited"_test = [] { Cases().AutoScalingMaxUnlimited(); };
        "TestPLBAutoscalingSuite/AutoScalingTelemetryTest"_test = [] { Cases().AutoScalingTelemetryTest(); };
        "TestPLBAutoscalingSuite/AutoScalingSplitMerge1"_test = [] { Cases().AutoScalingSplitMerge1(); };
        "TestPLBAutoscalingSuite/AutoScalingSplitMerge2"_test = [] { Cases().AutoScalingSplitMerge2(); };
        "TestPLBAutoscalingSuite/AutoScalingLimitsEnforcedTest"_test = [] { Cases().AutoScalingLimitsEnforcedTest(); };
        "TestPLBAutoscalingSuite/AutoScalingIntervalsTest"_test = [] { Cases().AutoScalingIntervalsTest(); };
        "TestPLBAutoscalingSuite/AutoScalingServiceUpdateTest"_test = [] { Cases().AutoScalingServiceUpdateTest(); };
        "TestPLBAutoscalingSuite/AutoScalingDefaultLoadTest"_test = [] { Cases().AutoScalingDefaultLoadTest(); };
        "TestPLBAutoscalingSuite/AutoScalingTriggeringMechanismTest"_test = [] { Cases().AutoScalingTriggeringMechanismTest(); };
        "TestPLBAutoscalingSuite/AutoScalingWithQuorumLogicTest"_test = [] { Cases().AutoScalingWithQuorumLogicTest(); };
        "TestPLBAutoscalingSuite/AutoScalingResourceLoadTestBasic"_test = [] { Cases().AutoScalingResourceLoadTestBasic(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionsBasicTest"_test = [] { Cases().AutoScalingPartitionsBasicTest(); };
        "TestPLBAutoscalingSuite/AutoScalingNoReplicasBuilt"_test = [] { Cases().AutoScalingNoReplicasBuilt(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionsUpThenDownTest"_test = [] { Cases().AutoScalingPartitionsUpThenDownTest(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionsWithMemoryResourceTest"_test = [] { Cases().AutoScalingPartitionsWithMemoryResourceTest(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionsWithCPUResourceTest"_test = [] { Cases().AutoScalingPartitionsWithCPUResourceTest(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionsLimitsRespectedTest"_test = [] { Cases().AutoScalingPartitionsLimitsRespectedTest(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionOnAverageAndPrimaryReplicaLoad"_test = [] { Cases().AutoScalingPartitionOnAverageAndPrimaryReplicaLoad(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionsIntervalsTest"_test = [] { Cases().AutoScalingPartitionsIntervalsTest(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionsDomainMergeTest"_test = [] { Cases().AutoScalingPartitionsDomainMergeTest(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionsDomainSplitTest"_test = [] { Cases().AutoScalingPartitionsDomainSplitTest(); };
        "TestPLBAutoscalingSuite/AutoScalingPartitionsScaleFailureTest"_test = [] { Cases().AutoScalingPartitionsScaleFailureTest(); };
        "TestPLBAutoscalingSuite/AutoScalingStatefulServiceUpdateLoadWithoutPrimary"_test = [] { Cases().AutoScalingStatefulServiceUpdateLoadWithoutPrimary(); };
        "TestPLBAutoscalingSuite/AutoScalingStatelessServiceUpdateLoadWithoutInstances"_test = [] { Cases().AutoScalingStatelessServiceUpdateLoadWithoutInstances(); };
    };
    }

    void TestPLBAutoscaling::PartitionsScalingTestHelper(std::wstring const& metricName, unsigned int mergeSplit)
    {
        PLBConfigScopeChange(SplitDomainEnabled, bool, true);
        // mergeSplit == 0: Do nothing, all services have the same metrics.
        // mergeSplit == 1: Two services will have different metrics, third service will merge them.
        // mergeSplit == 2: Two services will have different metrics, one service will first merge them and then split them.
        PlacementAndLoadBalancing & plb = fm_->PLB;

        unsigned int loadMultiplier = 1;

        if (metricName == *ServiceModel::Constants::SystemMetricNameCpuCores)
        {
            loadMultiplier = ServiceModel::Constants::ResourceGovernanceCpuCorrectionFactor;
        }

        plb.UpdateNode(CreateNodeDescription(0));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring metricName2 = metricName;

        if (mergeSplit > 0)
        {
            metricName2 = L"SecondMetric";
        }

        std::vector<ServiceMetric> defaultMetrics1;
        defaultMetrics1.push_back(ServiceMetric(std::wstring(metricName), 1.0, 0, 0));

        std::vector<ServiceMetric> defaultMetrics2;
        defaultMetrics2.push_back(ServiceMetric(std::wstring(metricName2), 1.0, 0, 0));

        std::vector<ServiceMetric> defaultMetrics3;
        defaultMetrics3.push_back(ServiceMetric(std::wstring(metricName), 1.0, 0, 0));
        defaultMetrics3.push_back(ServiceMetric(std::wstring(metricName2), 1.0, 0, 0));

        auto scalingPolicy1 = CreateAutoScalingPolicyForService(
            metricName, // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            1);         // Scale Increment

        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"TestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy1),
            std::vector<ServiceMetric>(defaultMetrics1),
            3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Average primary load is 120 / 3 = 40 --> Increase partition count
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, L"TestService1", metricName, 90 * loadMultiplier, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, L"TestService1", metricName, 15 * loadMultiplier, 0));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(2, L"TestService1", metricName, 15 * loadMultiplier, 0));


        auto scalingPolicy2 = CreateAutoScalingPolicyForService(
            metricName2,// metricName
            100,        // Lower Load Threshold
            200,        // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            2);         // Scale Increment

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType",
            false,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy2),
            std::vector<ServiceMetric>(defaultMetrics2),
            3));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), std::wstring(L"TestService2"), 0, CreateReplicas(L"S/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        // Average load is 12 / 3 = 40 --> Decrease partition count
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(3, L"TestService2", metricName2, 90 * loadMultiplier));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(4, L"TestService2", metricName2, 15 * loadMultiplier));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(5, L"TestService2", metricName2, 15 * loadMultiplier));

        plb.ProcessPendingUpdatesPeriodicTask();

        if (mergeSplit > 0)
        {
            expect(2 == plb.GetServiceDomains().size()) << fatal;
            // Merge domains.
            plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
                L"AnnoyingService",
                L"TestType",
                false,
                1,
                std::vector<Reliability::ServiceScalingPolicyDescription>(),
                std::vector<ServiceMetric>(defaultMetrics3),
                3));
            expect(1 == plb.GetServiceDomains().size()) << fatal;
        }

        if (mergeSplit == 2)
        {
            // Split the domain now
            plb.DeleteService(L"AnnoyingService");
            plb.ProcessPendingUpdatesPeriodicTask();
            expect(2 == plb.GetServiceDomains().size()) << fatal;
        }

        auto now = Stopwatch::Now() + TimeSpan::FromSeconds(10);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
        expect(-1 == fm_->GetPartitionCountChangeForService(L"TestService2")) << fatal;
        fm_->PLBTestHelper.ClearPendingRepartitions();

        // Change scaling policies so that TS1 scales down, and TS2 scales up

        scalingPolicy1 = CreateAutoScalingPolicyForService(
            metricName,// metricName
            100,        // Lower Load Threshold
            200,        // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            2);         // Scale Increment

        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService1",
            L"TestType",
            true,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy1),
            std::vector<ServiceMetric>(defaultMetrics1),
            4));

        // Average primary load is 120 / 4 = 30 --> Decrease partition count
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(10), std::wstring(L"TestService1"), 0, CreateReplicas(L"P/0"), 0, Reliability::FailoverUnitFlags::Flags::None, false, false, 1));

        scalingPolicy2 = CreateAutoScalingPolicyForService(
            metricName2, // metricName
            10,         // Lower Load Threshold
            20,         // Upper Load Threshold
            1,          // Scale Interval In Seconds
            2,          // Minimum Partition Count
            4,          // Maximum Partition Count
            1);         // Scale Increment
        plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
            L"TestService2",
            L"TestType",
            false,
            1,
            std::vector<Reliability::ServiceScalingPolicyDescription>(scalingPolicy2),
            std::vector<ServiceMetric>(defaultMetrics2),
            2));

        // Average load is 105 / 2 = 52.5 --> Increase partition count.
        plb.DeleteFailoverUnit(L"TestService2", CreateGuid(5));

        plb.ProcessPendingUpdatesPeriodicTask();

        if (mergeSplit == 2)
        {
            expect(2 == plb.GetServiceDomains().size()) << fatal;
            // Again: Merge domains.
            plb.UpdateService(CreateServiceDescriptionWithAutoscalingPolicy(
                L"AnnoyingService",
                L"TestType",
                false,
                1,
                std::vector<Reliability::ServiceScalingPolicyDescription>(),
                std::vector<ServiceMetric>(defaultMetrics3),
                3));
            expect(1 == plb.GetServiceDomains().size()) << fatal;
            // Split the domain now
            plb.DeleteService(L"AnnoyingService");
            plb.ProcessPendingUpdatesPeriodicTask();
            expect(2 == plb.GetServiceDomains().size()) << fatal;
        }

        // Make sure that interval has passed.
        now = now + TimeSpan::FromSeconds(100);
        fm_->RefreshPLB(now);

        // PLB should set new target replica count for this partition.
        expect(-2 == fm_->GetPartitionCountChangeForService(L"TestService1")) << fatal;
        expect(1 == fm_->GetPartitionCountChangeForService(L"TestService2")) << fatal;
    }

    bool TestPLBAutoscaling::ClassSetup()
    {
        Trace.WriteInfo("TestPLBAutoscalingTestSource", "Random seed: {0}", PLBConfig::GetConfig().InitialRandomSeed);

        fm_ = std::make_shared<TestFM>();

        return true;
    }

    bool TestPLBAutoscaling::TestSetup()
    {
        fm_->Load();

        return true;
    }
}
