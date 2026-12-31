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


    class TestPLBQuery
    {
    protected:
        TestPLBQuery() {
            expect(ClassSetup()) << fatal;
            expect(TestSetup()) << fatal;
        }

        ~TestPLBQuery()
        {
            expect(ClassCleanup()) << fatal;
        }

        bool ClassSetup();
        bool ClassCleanup();
        bool TestSetup();

        std::shared_ptr<TestFM> fm_;
    };





    namespace TestPLBQuerySuite
    {
    struct Cases : TestPLBQuery
    {
        void QueryingBeforeRefresh();
        void LoadQueriesBasicTest();
        void LoadQueriesDownNodes();
        void LoadQueriesWithoutServices();
        void LoadQueriesMultipleNodeAndServiceTypes();
        void LoadQueriesAfterConstraintCheck();
        void LoadQueriesAfterPlacement();
        void ApplicationLoadClusterWideMultipleDomainsNoMetricsTest();
        void PLBApplicationLoadTest();
        void PLBApplicationClusterLoadTest();
        void ApplicationLoadBasicTest();
        void ApplicationLoadWithMetricsTest();
        void ApplicationLoadAfterUpdate();
        void AccountReservationInTotalLoad();
        void AccountReservationInTotalLoadNodeBufferedCapacity();
        void AccountReservationInTotalLoadMovePrimaryCommand();
    };

    void Cases::QueryingBeforeRefresh()
    {
        // We do not do anything in this test, just make sure that PLB returns an error if it is not ready
        PlacementAndLoadBalancing & plb = fm_->PLB;
        ServiceModel::ClusterLoadInformationQueryResult queryResult;

        ErrorCode result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::PLBNotReady == result.ReadValue()) << fatal;

        // Now, refresh the PLB
        fm_->RefreshPLB(Stopwatch::Now());
        result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
    }

    void Cases::LoadQueriesBasicTest()
    {
        std::wstring testName = L"LoadQueriesBasicTest";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"Metric1/100"));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        // First, put 50 of Metric2 to each node
        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"Metric1/1.0/100/50")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,S/2"), 0));

        // Then, 50 of Metric2
        serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"Metric2/1.0/20/10")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/1,S/0,S/2"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ClusterLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        VerifyLoad(queryResult, L"Metric1", 200, false);
        VerifyLoad(queryResult, L"Metric2", 40, false);

        VerifyNodeLoadQuery(plb, 0, L"Metric1", 100);
        VerifyNodeLoadQuery(plb, 1, L"Metric1", 50);
        VerifyNodeLoadQuery(plb, 2, L"Metric1", 50);

        VerifyNodeLoadQuery(plb, 0, L"Metric2", 10);
        VerifyNodeLoadQuery(plb, 1, L"Metric2", 20);
        VerifyNodeLoadQuery(plb, 2, L"Metric2", 10);
    }

    void Cases::LoadQueriesDownNodes()
    {
        std::wstring testName = L"LoadQueriesDownNodes";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"Metric1/100"));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        // Create a service (query won't return any load if metric load is 0)
        std::wstring serviceName = wformatString("{0}_0", testName);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"Metric1/1.0/100/50")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ClusterLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        VerifyCapacity(queryResult, L"Metric1", 400);

        // Take one node down
        plb.UpdateNode(NodeDescription(CreateNodeInstance(2, 0),
            false,
            Reliability::NodeDeactivationIntent::None,
            Reliability::NodeDeactivationStatus::None,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"Metric1/100")));

        // Deactivate one node and leave it UP
        plb.UpdateNode(NodeDescription(CreateNodeInstance(3, 0),
            true,
            Reliability::NodeDeactivationIntent::RemoveData,
            Reliability::NodeDeactivationStatus::DeactivationComplete,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"Metric1/100")));

        fm_->RefreshPLB(Stopwatch::Now());

        result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        VerifyCapacity(queryResult, L"Metric1", 200);

        // Down and deactivated nodes should still list their capacities
        VerifyNodeCapacity(plb, 2, L"Metric1", 100);
        VerifyNodeCapacity(plb, 3, L"Metric1", 100);
    }

    void Cases::LoadQueriesWithoutServices()
    {
        // Metrics do have capacity, but do not belong to any service domain.
        std::wstring testName = L"LoadQueriesWithoutServices";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithResources(0, 2, 1024));
        plb.UpdateNode(CreateNodeDescriptionWithResources(1, 4, 512));;

        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ClusterLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        VerifyCapacity(queryResult, *ServiceModel::Constants::SystemMetricNameCpuCores, 6);
        VerifyCapacity(queryResult, *ServiceModel::Constants::SystemMetricNameMemoryInMB, 1536);

        VerifyNodeCapacity(plb, 0, *ServiceModel::Constants::SystemMetricNameCpuCores, 2);
        VerifyNodeCapacity(plb, 1, *ServiceModel::Constants::SystemMetricNameCpuCores, 4);
        VerifyNodeCapacity(plb, 0, *ServiceModel::Constants::SystemMetricNameMemoryInMB, 1024);
        VerifyNodeCapacity(plb, 1, *ServiceModel::Constants::SystemMetricNameMemoryInMB, 512);
    }

    void Cases::LoadQueriesMultipleNodeAndServiceTypes()
    {
        std::wstring testName = L"LoadQueriesMultipleNodeAndServiceTypes";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        std::map<std::wstring, std::wstring> node0Properties;
        node0Properties.insert(std::make_pair(L"NodeType", L"DB"));
        std::map<std::wstring, std::wstring> node1Properties;
        node1Properties.insert(std::make_pair(L"NodeType", L"DB"));
        std::map<std::wstring, std::wstring> node2Properties;
        node2Properties.insert(std::make_pair(L"NodeType", L"DB"));
        std::map<std::wstring, std::wstring> node3Properties;
        node3Properties.insert(std::make_pair(L"NodeType", L"WF"));
        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(0, L"Metric1/150,Metric2/100", std::move(node0Properties)));
        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(1, L"Metric1/150,Metric2/100", std::move(node1Properties)));

        // One down DB node
        plb.UpdateNode(NodeDescription(CreateNodeInstance(2, 0),
            false,
            Reliability::NodeDeactivationIntent::None,
            Reliability::NodeDeactivationStatus::None,
            std::map<std::wstring, std::wstring>(),
            NodeDescription::DomainId(),
            std::wstring(),
            std::map<std::wstring, unsigned int>(),
            CreateCapacities(L"Metric1/150,Metric2/100")));

        plb.UpdateNode(CreateNodeDescriptionWithPlacementConstraintAndCapacity(3, L"Metric1/150", std::move(node3Properties)));

        fm_->RefreshPLB(Stopwatch::Now());

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        // On every node
        std::wstring serviceName1 = wformatString("{0}_0", testName);
        plb.UpdateService(CreateServiceDescription(serviceName1, testType, false, CreateMetrics(L"Metric1/1.0/15/15"), FABRIC_MOVE_COST_LOW, true, -1));

        std::wstring serviceName2 = wformatString("{0}_DB", testName);
        plb.UpdateService(ServiceDescription(
            std::wstring(serviceName2),
            std::wstring(testType),
            std::wstring(L""),
            true,                                                  //bool isStateful,
            std::wstring(L"NodeType==DB"),                              //placementConstraints,
            std::wstring(),                                             //affinitizedService,
            false,                                                 //alignedAffinity,
            CreateMetrics(L"Metric1/1.0/100/50,Metric2/1.0/40/30"),//metrics
            FABRIC_MOVE_COST_ZERO,
            false,
            1,                                                     // partition count
            3,                                                     // target replica set size
            false));                                               // persisted

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName1), 0, CreateReplicas(L"I/0,I/1,I/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName2), 0, CreateReplicas(L"P/0,S/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ClusterLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        VerifyCapacity(queryResult, L"Metric1", 450);
        VerifyCapacity(queryResult, L"Metric2", 200);
        VerifyLoad(queryResult, L"Metric1", 195, false);
        VerifyLoad(queryResult, L"Metric2", 70, false);

        // Down node should still list its capacity
        VerifyNodeCapacity(plb, 2, L"Metric1", 150);
        VerifyNodeCapacity(plb, 2, L"Metric2", 100);
    }

    void Cases::LoadQueriesAfterConstraintCheck()
    {
        std::wstring testName = L"LoadQueriesAfterNoActionNeeded";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"Metric1/100"));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        // One FailoverUnit, loads: Node0: 100, Node1: 10, Node2: 10, Node 3: 0
        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"Metric1/1.0/100/10")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,S/2"), 0));

        // With second FailoverUnit, loads: Node0: 100 + 10, Node1: 10 + 100, Node2: 10 + 10, Node 3: 0
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/1,S/0,S/2"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ClusterLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        VerifyLoad(queryResult, L"Metric1", 240);

        VerifyNodeLoadQuery(plb, 0, L"Metric1", 110);
        VerifyNodeLoadQuery(plb, 1, L"Metric1", 110);
        VerifyNodeLoadQuery(plb, 2, L"Metric1", 20);
        VerifyNodeLoadQuery(plb, 3, L"Metric1", 0);
    }

    void Cases::LoadQueriesAfterPlacement()
    {
        std::wstring testName = L"LoadQueriesAfterNoActionNeeded";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfigScopeChange(MinConstraintCheckInterval, TimeSpan, TimeSpan::MaxValue);
        PLBConfigScopeChange(MinLoadBalancingInterval, TimeSpan, TimeSpan::MaxValue);

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"Metric1/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"Metric1/100"));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        // One FailoverUnit, loads: Node0: 10, Node1: 10, Node2: 10, Node 3: 10
        int index = 0;
        std::wstring serviceName = wformatString("{0}{1}", testName, index);
        plb.UpdateService(CreateServiceDescription(serviceName, testType, true, CreateMetrics(L"Metric1/1.0/10/10")));
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3"), 1));

        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ClusterLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        VerifyLoad(queryResult, L"Metric1", 40);

        VerifyNodeLoadQuery(plb, 0, L"Metric1", 10);
        VerifyNodeLoadQuery(plb, 1, L"Metric1", 10);
        VerifyNodeLoadQuery(plb, 2, L"Metric1", 10);
        VerifyNodeLoadQuery(plb, 3, L"Metric1", 10);

        // With second FailoverUnit, loads: Node0: 10 + 10, Node1: 10 + 10, Node2: 10 + 10, Node 3: 10 + 10
        plb.UpdateFailoverUnit(FailoverUnitDescription(
            CreateGuid(index++), std::wstring(serviceName), 0, CreateReplicas(L"P/0,S/1,S/2,S/3"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        result = plb.GetClusterLoadInformationQueryResult(queryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        VerifyLoad(queryResult, L"Metric1", 80);

        VerifyNodeLoadQuery(plb, 0, L"Metric1", 20);
        VerifyNodeLoadQuery(plb, 1, L"Metric1", 20);
        VerifyNodeLoadQuery(plb, 2, L"Metric1", 20);
        VerifyNodeLoadQuery(plb, 3, L"Metric1", 20);
    }

    void Cases::ApplicationLoadClusterWideMultipleDomainsNoMetricsTest()
    {
        std::wstring testName = L"ApplicationLoadClusterWideMultipleDomainsNoMetricsTest";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(CreateNodeDescription(3));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Create dummy service that will just be there
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"DummyTestType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"DummyTestService", L"DummyTestType", true, CreateMetrics(L"MyMetric/1.0/0/0")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(L"DummyTestService"), 0, CreateReplicas(L"P/1, S/0"), 0)); // P/2, S/0 is optimal placement


        std::wstring applicationName = wformatString("{0}Application", testName);
        unsigned int maxNodes = 3;
        unsigned int minNodes = 0;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            std::map<std::wstring, ApplicationCapacitiesDescription> (),
            minNodes,
            maxNodes));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}Service", testName);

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

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L"I/0, I/1, I/2"), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ApplicationLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Basic verification steps.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(applicationName == queryResult.ApplicationName) << fatal;
        expect(minNodes == queryResult.MinimumNodes) << fatal;
        expect(maxNodes == queryResult.MaximumNodes) << fatal;
        expect(3 == queryResult.NodeCount) << fatal;
    }

    void Cases::PLBApplicationLoadTest()
    {
        std::wstring testName = L"PLBApplicationLoadTest";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        int fuIndex = 0;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(CreateNodeDescription(3));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Create our services
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"NamingStoreService"), std::set<NodeId>()));
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(L"ClusterManagerServiceType"), std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"NamingService", L"NamingStoreService", true, CreateMetrics(L"__NamingServicePrimaryCount__/1/1/0,__NamingServiceReplicaCount__/0.3/1/1")));
        plb.UpdateService(CreateServiceDescription(L"ClusterManagerServiceName", L"ClusterManagerServiceType", true, CreateMetrics(L"__ClusterManagerServicePrimaryCount__/1/1/0,__ClusterManagerServiceReplicaCount__/0.3/1/1")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(fuIndex++), std::wstring(L"NamingService"), 0, CreateReplicas(L"P/0,S/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(fuIndex++), std::wstring(L"NamingService"), 0, CreateReplicas(L"P/3,S/0,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(fuIndex++), std::wstring(L"ClusterManagerServiceName"), 0, CreateReplicas(L"P/0,S/1,S/2"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}Application", testName);
        unsigned int maxNodes = 3;
        unsigned int minNodes = 0;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            std::map<std::wstring, ApplicationCapacitiesDescription>(),
            minNodes,
            maxNodes));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}Service", testName);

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

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(fuIndex++), std::wstring(serviceName), 0, CreateReplicas(L"I/0, I/1, I/2"), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ApplicationLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Basic verification steps.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(applicationName == queryResult.ApplicationName) << fatal;
        expect(minNodes == queryResult.MinimumNodes) << fatal;
        expect(maxNodes == queryResult.MaximumNodes) << fatal;
        expect(3 == queryResult.NodeCount) << fatal;
    }

    void Cases::PLBApplicationClusterLoadTest()
    {
        std::wstring testName = L"PLBApplicationClusterLoadTest";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;
        int fuIndex = 0;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(CreateNodeDescription(3));
        plb.ProcessPendingUpdatesPeriodicTask();

        std::wstring applicationName = wformatString("{0}Application", testName);
        unsigned int maxNodes = 3;
        unsigned int minNodes = 2;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName),
            std::map<std::wstring, ApplicationCapacitiesDescription>(),
            minNodes,
            maxNodes));
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(applicationName), minNodes, maxNodes, CreateApplicationCapacities(L"Memory/1000/100/50")));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}Service", testName);

        plb.UpdateService(ServiceDescription(
            std::wstring(serviceName),
            std::wstring(testType),
            std::wstring(applicationName),
            false,          // isStateful
            std::wstring(L""),   // placementConstraints
            std::wstring(L""),   // affinitizedService
            true,           // alignedAffinity
            CreateMetrics(L"Memory/10/10/0"),
            FABRIC_MOVE_COST_LOW,
            true,           // onEveryNode
            1,              // partitionCount
            -1));           // targetReplicaSetSize

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(fuIndex++), std::wstring(serviceName), 0, CreateReplicas(L"I/0, I/1, I/2"), INT_MAX));

        fm_->RefreshPLB(Stopwatch::Now());

        //Initial placement (Memory)
        //Nodes:        N0      N1      N2      N3
        //S1,Par0       I(20)   I(20)   I(20)
        //--------------  RESERVATION ------------------
        // App1:        (30)    (30)    (30)    -
        //--------------- EXPECTED TOTAL LOADS ---------
        // Nodes:      (50)    (50)     (50)    (0)
        // Cluster:   (150)

        ServiceModel::ApplicationLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Basic verification steps.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(applicationName == queryResult.ApplicationName) << fatal;
        expect(minNodes == queryResult.MinimumNodes) << fatal;
        expect(maxNodes == queryResult.MaximumNodes) << fatal;
        expect(3 == queryResult.NodeCount) << fatal;

        ServiceModel::ClusterLoadInformationQueryResult queryResult2;
        ErrorCode result2 = plb.GetClusterLoadInformationQueryResult(queryResult2);
        expect(ErrorCodeValue::Success == result2.ReadValue()) << fatal;

        VerifyLoad(queryResult2, L"Memory", 150);
    }

    void Cases::ApplicationLoadBasicTest()
    {
        std::wstring testName = L"ApplicationLoadBasicTest";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(CreateNodeDescription(3));
        plb.UpdateNode(CreateNodeDescription(4));

        std::wstring applicationName = wformatString("{0}Application", testName);
        unsigned int maxNodes = 3;
        plb.UpdateApplication(ApplicationDescription(std::wstring(applicationName), std::map<std::wstring, ApplicationCapacitiesDescription>(), maxNodes));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}Service", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceName, testType, applicationName, true));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0, S/1"), 0));

        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ApplicationLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Basic verification steps.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(applicationName == queryResult.ApplicationName) << fatal;
        expect(maxNodes == queryResult.MaximumNodes) << fatal;
        expect(2 == queryResult.NodeCount) << fatal;

        // Now expand to 1 more node
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L"P/0, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());

        result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Basic verification steps.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(maxNodes == queryResult.MaximumNodes) << fatal;
        expect(3 == queryResult.NodeCount) << fatal;

        // And now scaleout violation
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), std::wstring(serviceName), 0, CreateReplicas(L"P/3, S/2"), 0));
        plb.ProcessPendingUpdatesPeriodicTask();

        fm_->RefreshPLB(Stopwatch::Now());
        fm_->RefreshPLB(Stopwatch::Now());

        result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Basic verification steps.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(maxNodes == queryResult.MaximumNodes) << fatal;
        expect(4 == queryResult.NodeCount) << fatal;
    }

    void Cases::ApplicationLoadWithMetricsTest()
    {
        std::wstring testName = L"ApplicationLoadWithMetricsTest";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(CreateNodeDescription(3));
        plb.UpdateNode(CreateNodeDescription(4));

        std::wstring applicationName = wformatString("{0}Application", testName);
        unsigned int maxNodes = 3;

        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(applicationName), maxNodes, CreateApplicationCapacities(L"CPU/30/10/0,Memory/6000/1000/0")));

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}Service", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceName, testType, applicationName, true, CreateMetrics(L"CPU/1.0/2/1,Memory/1.0/1000/500")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L"P/1, S/2"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ApplicationLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Basic verification steps.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(applicationName == queryResult.ApplicationName) << fatal;
        expect(maxNodes == queryResult.MaximumNodes) << fatal;
        expect(3 == queryResult.NodeCount) << fatal;
        VerifyApplicationLoadQuery(queryResult, L"CPU", 6);
        VerifyApplicationLoadQuery(queryResult, L"Memory", 3000);

        // Report load for two of two primaries
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(0, serviceName, L"CPU", 7, std::map<Federation::NodeId, unsigned int>()));
        plb.UpdateLoadOrMoveCost(CreateLoadOrMoveCost(1, serviceName, L"Memory", 999, std::map<Federation::NodeId, unsigned int>()));
        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());
        fm_->RefreshPLB(Stopwatch::Now());

        result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Basic verification steps.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(maxNodes == queryResult.MaximumNodes) << fatal;
        expect(3 == queryResult.NodeCount) << fatal;
        VerifyApplicationLoadQuery(queryResult, L"CPU", 11);
        VerifyApplicationLoadQuery(queryResult, L"Memory", 2999);
    }

    void Cases::ApplicationLoadAfterUpdate()
    {
        // Start without application in PLB, but services do have non-empty application name.
        // Then update scaleout counts and capacities and verify load.
        std::wstring testName = L"ApplicationLoadAfterUpdate";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);

        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescription(0));
        plb.UpdateNode(CreateNodeDescription(1));
        plb.UpdateNode(CreateNodeDescription(2));
        plb.UpdateNode(CreateNodeDescription(3));
        plb.UpdateNode(CreateNodeDescription(4));

        std::wstring applicationName = wformatString("{0}Application", testName);
        unsigned int maxNodes = 3;
        // There is no application at the beginning.

        std::wstring testType = wformatString("{0}Type", testName);
        plb.UpdateServiceType(ServiceTypeDescription(std::wstring(testType), std::set<NodeId>()));

        std::wstring serviceName = wformatString("{0}Service", testName);

        plb.UpdateService(CreateServiceDescriptionWithApplication(serviceName, testType, applicationName, true, CreateMetrics(L"CPU/1.0/2/1,Memory/1.0/1000/500")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), std::wstring(serviceName), 0, CreateReplicas(L"P/0, S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), std::wstring(serviceName), 0, CreateReplicas(L"P/1, S/2"), 0));

        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());

        ServiceModel::ApplicationLoadInformationQueryResult queryResult;
        ErrorCode result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Basic verification steps. Application Load should be empty.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(applicationName == queryResult.ApplicationName) << fatal;
        expect(0 == queryResult.MaximumNodes) << fatal;
        expect(0 == queryResult.MinimumNodes) << fatal;
        expect(0 == queryResult.NodeCount) << fatal;

        // Now update the application, so that it does exist.
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(std::wstring(applicationName), maxNodes, CreateApplicationCapacities(L"CPU/30/10/0,Memory/6000/1000/0")));

        // Report load for two of two primaries
        plb.ProcessPendingUpdatesPeriodicTask();
        fm_->RefreshPLB(Stopwatch::Now());

        result = plb.GetApplicationLoadInformationResult(applicationName, queryResult);
        Trace.WriteInfo("PLBQueryTestSource", "Error = {0}, QueryResult = {1}", result, queryResult);

        // Application should be returning load now.
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        expect(applicationName == queryResult.ApplicationName) << fatal;
        expect(maxNodes == queryResult.MaximumNodes) << fatal;
        expect(3 == queryResult.NodeCount) << fatal;
        VerifyApplicationLoadQuery(queryResult, L"CPU", 6);
        VerifyApplicationLoadQuery(queryResult, L"Memory", 3000);
    }

    void Cases::AccountReservationInTotalLoad()
    {
        // Check that Application reservation is accounted in Node and Cluster PLB load info queries
        // Test stress following scenarios:
        //   - Application which reports load for one metric which have reservation on it,
        //     and metric which doesn't have active load but only reservation
        //   - Application that contains explicit zero reservation metric
        //   - Application that contains reservation on metric for which node capacity is not specified
        //   - Service without application name and reported loads for metrics which have reservations in cluster.
        std::wstring testName = L"AccountReservationInTotalLoad";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;
        
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/100,M2/100,M3/100,M4/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/100,M2/100,M3/100,M4/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/100,M2/100,M3/100,M4/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/100,M2/100,M3/100,M4/100"));
        plb.ProcessPendingUpdatesPeriodicTask();
        
        // Application which contains reservation for metric M1 and metric M2 that is not reported from service replicas
        // Also, first service has two partitions, hence local load balancing domain is created
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp1",
            1,
            4,
            CreateApplicationCapacities(wformatString(L"M1/400/100/40,M2/400/100/40"))));
        plb.UpdateServiceType(ServiceTypeDescription(L"TestServiceType1", std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestServiceType1", L"TestApp1", true, CreateMetrics(L"M1/1.0/20/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestServiceType1", L"TestApp1", true, CreateMetrics(L"M1/1.0/20/10")));

        // Application which contains reservation for metric M3 and report zero reservation for metric M4
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp2",
            1,
            4,
            CreateApplicationCapacities(wformatString(L"M3/400/100/20,M4/400/100/0"))));
        plb.UpdateServiceType(ServiceTypeDescription(L"TestServiceType2", std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestServiceType2", L"TestApp2", true, CreateMetrics(L"M3/1.0/20/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService4", L"TestServiceType2", L"TestApp2", true, CreateMetrics(L"M4/1.0/20/10")));

        // Application which contains reservation for metric M1 and M5 (M5 has no node capacity).
        // Metrics M1 and M3 are shared with first two applications
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp3",
            1,
            4,
            CreateApplicationCapacities(wformatString(L"M1/400/100/20,M3/400/100/10,M5/400/100/20"))));
        plb.UpdateServiceType(ServiceTypeDescription(L"TestServiceType3", std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService5", L"TestServiceType3", L"TestApp3", true, CreateMetrics(L"M1/1.0/10/5,M5/1.0/20/10")));

        // Service without application
        plb.UpdateServiceType(ServiceTypeDescription(L"TestServiceType4", std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService6", L"TestServiceType4", true, CreateMetrics(L"M1/1.0/5/5")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), L"TestService1", 0, CreateReplicas(L"P/0,S/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), L"TestService1", 0, CreateReplicas(L"P/0,S/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), L"TestService2", 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), L"TestService3", 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), L"TestService4", 0, CreateReplicas(L"P/2,S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), L"TestService4", 0, CreateReplicas(L"P/2,S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(6), L"TestService5", 0, CreateReplicas(L"P/1,S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(7), L"TestService5", 0, CreateReplicas(L"P/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(8), L"TestService6", 0, CreateReplicas(L"P/0,S/2"), 0));
        fm_->RefreshPLB(Stopwatch::Now());
        
        //Initial placement
        //Nodes:        N0(cap:100)         N1(cap:100)         N2(cap:100)         N3(cap:100)
        //S1,Par0       P(M1:20)            S(M1:10)            S(M1:10)
        //S1,Par1       P(M1:20)            S(M1:10)            S(M1:10)
        //S2,Par2       P(M1:20)            S(M1:10)
        //S3,Par3       P(M3:20)            S(M3:10)
        //S4,Par4                                               P(M4:20)            S(M4:10)
        //S4,Par5                                               P(M4:20)            S(M4:10)
        //S5,Par6                           P(M1:10,M5:20)                          S(M1:5,M5:10)
        //S5,Par7                           P(M1:10,M5:20)      S(M1:5,M5:10)                    
        //S6,Par8      P(M1:5)                                  S(M1:5)
        //----------------------------------  RESERVATION ----------------------------------------
        // App1:      (M1:0,M2:40)          (M1:10,M2:40)       (M1:20,M2:40)       (M1:0,M2:0)
        // App2:      (M3:0,M4:0)           (M3:10,M4:0)        (M3:20,M4:0)        (M3:20,M4:0)
        // App3:      (M1:0,M3:0,M5:0)      (M1:0,M3:10,M5:0)   (M1:15,M3:10,M5:10) (M1:15,M3:10,M5:10)
        // Total:     (M1:0,M2:40,M3:0,     (M1:10,M2:40,M3:20, (M1:35,M2:40,M3:30, (M1:15,M2:0,M3:30,
        //             M4:0,M5:0)           M4:0,M5:0)          M4:0,M5:10)         M4:0,M5:10)
        //------------------------------- EXPECTED TOTAL LOADS ------------------------------------
        // Nodes:     (M1:65,M2:40,M3:20,   (M1:60,M2:40,M3:30, (M1:65,M2:40,M3:30, (M1:20,M2:0,M3:30,
        //            M4:0,M5:0)            M4:0,M5:40)         M4:40,M5:20)        M4:20,M5:20)
        // Cluster:   (M1:210,M2:120,M3:110,M4:60,M5:80)
        // App1:      (M1:140,M2:120)
        // App2:      (M3:80,M4:60)
        // App3:      (M1:60,M3:30,M5:80)

        ServiceModel::ClusterLoadInformationQueryResult clusterLoadQueryResult;
        ServiceModel::ApplicationLoadInformationQueryResult appLoadQueryResult;
        
        // Cluster total load check
        ErrorCode result = plb.GetClusterLoadInformationQueryResult(clusterLoadQueryResult);
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;
        VerifyLoad(clusterLoadQueryResult, L"M1", 210, false);
        expect(clusterLoadQueryResult.LoadMetric[0].MinNodeLoadValue == 20) << fatal;
        expect(clusterLoadQueryResult.LoadMetric[0].MaxNodeLoadValue == 65) << fatal;
        VerifyLoad(clusterLoadQueryResult, L"M2", 120, false);
        expect(clusterLoadQueryResult.LoadMetric[1].MinNodeLoadValue == 0) << fatal;
        expect(clusterLoadQueryResult.LoadMetric[1].MaxNodeLoadValue == 40) << fatal;
        VerifyLoad(clusterLoadQueryResult, L"M3", 110, false);
        expect(clusterLoadQueryResult.LoadMetric[2].MinNodeLoadValue == 20) << fatal;
        expect(clusterLoadQueryResult.LoadMetric[2].MaxNodeLoadValue == 30) << fatal;
        VerifyLoad(clusterLoadQueryResult, L"M4", 60, false);
        expect(clusterLoadQueryResult.LoadMetric[3].MinNodeLoadValue == 0) << fatal;
        expect(clusterLoadQueryResult.LoadMetric[3].MaxNodeLoadValue == 40) << fatal;
        VerifyLoad(clusterLoadQueryResult, L"M5", 80, false);
        expect(clusterLoadQueryResult.LoadMetric[4].MinNodeLoadValue == 0) << fatal;
        expect(clusterLoadQueryResult.LoadMetric[4].MaxNodeLoadValue == 40) << fatal;
        
        // Per node total load check
        // Node 0
        VerifyNodeLoadQuery(plb, 0, L"M1", 65);
        VerifyNodeLoadQuery(plb, 0, L"M2", 40);
        VerifyNodeLoadQuery(plb, 0, L"M3", 20);
        VerifyNodeLoadQuery(plb, 0, L"M4", 0);
        VerifyNodeLoadQuery(plb, 0, L"M5", 0);

        // Node 1
        VerifyNodeLoadQuery(plb, 1, L"M1", 60);
        VerifyNodeLoadQuery(plb, 1, L"M2", 40);
        VerifyNodeLoadQuery(plb, 1, L"M3", 30);
        VerifyNodeLoadQuery(plb, 1, L"M4", 0);
        VerifyNodeLoadQuery(plb, 1, L"M5", 40);

        // Node 2
        VerifyNodeLoadQuery(plb, 2, L"M1", 65);
        VerifyNodeLoadQuery(plb, 2, L"M2", 40);
        VerifyNodeLoadQuery(plb, 2, L"M3", 30);
        VerifyNodeLoadQuery(plb, 2, L"M4", 40);
        VerifyNodeLoadQuery(plb, 2, L"M5", 20);

        // Node 3
        VerifyNodeLoadQuery(plb, 3, L"M1", 20);
        VerifyNodeLoadQuery(plb, 3, L"M2", 0);
        VerifyNodeLoadQuery(plb, 3, L"M3", 30);
        VerifyNodeLoadQuery(plb, 3, L"M4", 20);
        VerifyNodeLoadQuery(plb, 3, L"M5", 20);

        // Swap primary is called, 
        // hence full partition closure is created
        Federation::NodeId newPrimaryDest = CreateNodeId(1);
        result = plb.TriggerSwapPrimary(
            L"TestService3",
            CreateGuid(3),      // partition GUID
            CreateNodeId(0),    // source node
            newPrimaryDest);    // target node
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        // Cluster total load consistency check after swap primary move
        ServiceModel::LoadMetricInformation metricLoadInfo;
        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M1");
        expect(metricLoadInfo.ClusterLoad == 210) << fatal;
        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M2");
        expect(metricLoadInfo.ClusterLoad == 120) << fatal;
        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M3");
        expect(metricLoadInfo.ClusterLoad == 110) << fatal;
        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M4");
        expect(metricLoadInfo.ClusterLoad == 60) << fatal;
        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M5");
        expect(metricLoadInfo.ClusterLoad == 80) << fatal;

        // Node total load consistency check after swap primary move
        ServiceModel::NodeLoadMetricInformation nodeMetricLoadInfo;
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 0, L"M1");
        expect(nodeMetricLoadInfo.NodeLoad == 65) << fatal;
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 1, L"M2");
        expect(nodeMetricLoadInfo.NodeLoad == 40) << fatal;
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 2, L"M3");
        expect(nodeMetricLoadInfo.NodeLoad == 30) << fatal;
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 3, L"M4");
        expect(nodeMetricLoadInfo.NodeLoad == 20) << fatal;
    }

    void Cases::AccountReservationInTotalLoadNodeBufferedCapacity()
    {
        // Check that Application reservation is accounted in Node and Cluster PLB load info queries,
        // when there is node buffered capacity specified
        // Test stress following scenarios:
        //   - Application which have only reservation (no active load is reported)
        //   - Two service domains for M1 and M2 metrics
        //   - Specific percentage of cluster is reserved as buffered capacity
        std::wstring testName = L"AccountReservationInTotalLoadNodeBufferedCapacity";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        PLBConfig::KeyDoubleValueMap nodeBufferPercentageMap;
        nodeBufferPercentageMap.insert(std::make_pair(L"M1", 0.2));
        nodeBufferPercentageMap.insert(std::make_pair(L"M2", 0.2));
        PLBConfigScopeChange(NodeBufferPercentage, PLBConfig::KeyDoubleValueMap, nodeBufferPercentageMap);

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/100,M2/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/100,M2/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/100,M2/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(3, L"M1/100,M2/100"));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Application which only contains reservation load for metric M1
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp1",
            1,
            4,
            CreateApplicationCapacities(wformatString(L"M1/400/100/40"))));
        plb.UpdateServiceType(ServiceTypeDescription(L"TestServiceType1", std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestServiceType1", L"TestApp1", true, CreateMetrics(L"")));

        // Application which contains active loads and reservation for metric M1
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp2",
            1,
            4,
            CreateApplicationCapacities(wformatString(L"M1/400/100/20"))));
        plb.UpdateServiceType(ServiceTypeDescription(L"TestServiceType2", std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestServiceType2", L"TestApp2", true, CreateMetrics(L"M1/1.0/20/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService3", L"TestServiceType2", L"TestApp2", true, CreateMetrics(L"M1/1.0/20/10")));

        // Application which contains active loads and reservation for metric M2
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp3",
            1,
            4,
            CreateApplicationCapacities(wformatString(L"M2/400/100/60"))));
        plb.UpdateServiceType(ServiceTypeDescription(L"TestServiceType3", std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService4", L"TestServiceType3", L"TestApp3", true, CreateMetrics(L"M2/1.0/45/20")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService5", L"TestServiceType3", L"TestApp3", true, CreateMetrics(L"M2/1.0/45/20")));

        // Service without application reporting metric M1
        plb.UpdateServiceType(ServiceTypeDescription(L"TestServiceType4", std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescription(L"TestService6", L"TestServiceType4", true, CreateMetrics(L"M1/1.0/30/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), L"TestService1", 0, CreateReplicas(L"P/0,S/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), L"TestService2", 0, CreateReplicas(L"P/0,S/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), L"TestService3", 0, CreateReplicas(L"P/0,S/2,S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), L"TestService4", 0, CreateReplicas(L"P/0,S/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(4), L"TestService5", 0, CreateReplicas(L"P/0,S/2,S/3"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(5), L"TestService6", 0, CreateReplicas(L"P/2,S/3"), 0));
        fm_->RefreshPLB(Stopwatch::Now());

        //Initial placement
        //Nodes:        N0(cap:100)         N1(cap:100)         N2(cap:100)         N3(cap:100)
        //S1,Par0       P                   S                   S
        //S2,Par1       P(M1:20)            S(M1:10)            S(M1:10)
        //S3,Par2       P(M1:20)                                S(M1:10)            S(M1:10)
        //S4,Par3       P(M2:45)            S(M2:20)            S(M2:20)
        //S5,Par4       P(M2:45)                                S(M2:20)            S(M2:20)
        //S6,Par5                                               P(M1:30)            S(M1:10)
        //----------------------------------  RESERVATION ----------------------------------------
        // App1:      (M1:40)               (M1:40)             (M1:40)
        // App2:      (M1:0)                (M1:10)             (M1:0)              (M1:10)
        // App3:      (M2:0)                (M2:40)             (M2:20)             (M2:40)
        // Total:     (M1:40,M2:0)          (M1:50,M2:40)       (M1:40,M2:20)       (M1:10,M2:40)
        //------------------------------- EXPECTED TOTAL LOADS ------------------------------------
        // Nodes:     (M1:80,M2:90)         (M1:60,M2:60)       (M1:90,M2:60)       (M1:30,M2:60)
        // Cluster:   (M1:260,M2:270)

        // Cluster total load check
        ServiceModel::LoadMetricInformation metricLoadInfo;
        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M1");
        expect(metricLoadInfo.ClusterLoad == 260) << fatal;
        expect(metricLoadInfo.RemainingUnbufferedCapacity == 140) << fatal;
        expect(metricLoadInfo.NodeBufferPercentage == 0.2) << fatal;
        expect(metricLoadInfo.BufferedCapacity == 320) << fatal;
        expect(metricLoadInfo.RemainingBufferedCapacity == 60) << fatal;

        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M2");
        expect(metricLoadInfo.ClusterLoad == 270) << fatal;
        expect(metricLoadInfo.RemainingUnbufferedCapacity == 130) << fatal;
        expect(metricLoadInfo.NodeBufferPercentage == 0.2) << fatal;
        expect(metricLoadInfo.BufferedCapacity == 320) << fatal;
        expect(metricLoadInfo.RemainingBufferedCapacity == 50) << fatal;

        // Per node total load check
        // Node 0
        ServiceModel::NodeLoadMetricInformation nodeMetricLoadInfo;
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 0, L"M1");
        expect(nodeMetricLoadInfo.NodeLoad == 80) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingCapacity == 20) << fatal;
        expect(nodeMetricLoadInfo.NodeBufferedCapacity == 80) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingBufferedCapacity == 0) << fatal;
        expect(nodeMetricLoadInfo.IsCapacityViolation == false) << fatal;
        
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 0, L"M2");
        expect(nodeMetricLoadInfo.NodeLoad == 90) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingCapacity == 10) << fatal;
        expect(nodeMetricLoadInfo.NodeBufferedCapacity == 80) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingBufferedCapacity == 0) << fatal;
        expect(nodeMetricLoadInfo.IsCapacityViolation == true) << fatal;

        // Node 1
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 1, L"M1");
        expect(nodeMetricLoadInfo.NodeLoad == 60) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingCapacity == 40) << fatal;
        expect(nodeMetricLoadInfo.NodeBufferedCapacity == 80) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingBufferedCapacity == 20) << fatal;
        expect(nodeMetricLoadInfo.IsCapacityViolation == false) << fatal;

        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 1, L"M2");
        expect(nodeMetricLoadInfo.NodeLoad == 60) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingCapacity == 40) << fatal;
        expect(nodeMetricLoadInfo.NodeBufferedCapacity == 80) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingBufferedCapacity == 20) << fatal;
        expect(nodeMetricLoadInfo.IsCapacityViolation == false) << fatal;

        // Node 2
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 2, L"M1");
        expect(nodeMetricLoadInfo.NodeLoad == 90) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingCapacity == 10) << fatal;
        expect(nodeMetricLoadInfo.NodeBufferedCapacity == 80) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingBufferedCapacity == 0) << fatal;
        expect(nodeMetricLoadInfo.IsCapacityViolation == true) << fatal;

        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 2, L"M2");
        expect(nodeMetricLoadInfo.NodeLoad == 60) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingCapacity == 40) << fatal;
        expect(nodeMetricLoadInfo.NodeBufferedCapacity == 80) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingBufferedCapacity == 20) << fatal;
        expect(nodeMetricLoadInfo.IsCapacityViolation == false) << fatal;

        // Node 3
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 3, L"M1");
        expect(nodeMetricLoadInfo.NodeLoad == 30) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingCapacity == 70) << fatal;
        expect(nodeMetricLoadInfo.NodeBufferedCapacity == 80) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingBufferedCapacity == 50) << fatal;
        expect(nodeMetricLoadInfo.IsCapacityViolation == false) << fatal;

        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 3, L"M2");
        expect(nodeMetricLoadInfo.NodeLoad == 60) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingCapacity == 40) << fatal;
        expect(nodeMetricLoadInfo.NodeBufferedCapacity == 80) << fatal;
        expect(nodeMetricLoadInfo.NodeRemainingBufferedCapacity == 20) << fatal;
        expect(nodeMetricLoadInfo.IsCapacityViolation == false) << fatal;

        // Swap primary is called, 
        // hence full partition closure is created
        Federation::NodeId newPrimaryDest = CreateNodeId(3);
        Common::ErrorCode result = plb.TriggerSwapPrimary(
            L"TestService6",
            CreateGuid(5),      // partition GUID
            CreateNodeId(2),    // source node
            newPrimaryDest);    // target node
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        // Cluster total load consistency check after swap primary move
        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M1");
        expect(metricLoadInfo.ClusterLoad == 260) << fatal;
        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M2");
        expect(metricLoadInfo.ClusterLoad == 270) << fatal;

        // Node total load consistency check after swap primary move
        // (load distribution should be the same, as PLB only proposed move to FM)
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 0, L"M1");
        expect(nodeMetricLoadInfo.NodeLoad == 80) << fatal;
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 1, L"M2");
        expect(nodeMetricLoadInfo.NodeLoad == 60) << fatal;
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 2, L"M1");
        expect(nodeMetricLoadInfo.NodeLoad == 90) << fatal;
        GetNodeLoadMetricInformation(plb, nodeMetricLoadInfo, 3, L"M1");
        expect(nodeMetricLoadInfo.NodeLoad == 30) << fatal;
    }

    void Cases::AccountReservationInTotalLoadMovePrimaryCommand()
    {
        // Check that Application reservation is accounted in Cluster capacity,
        // and it is consisted after move primary command is issued
        std::wstring testName = L"AccountReservationInTotalLoadMovePrimaryCommand";
        Trace.WriteInfo("PLBQueryTestSource", "{0}", testName);
        PlacementAndLoadBalancing & plb = fm_->PLB;

        plb.UpdateNode(CreateNodeDescriptionWithCapacity(0, L"M1/100,M2/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(1, L"M1/100,M2/100"));
        plb.UpdateNode(CreateNodeDescriptionWithCapacity(2, L"M1/100,M2/100"));
        plb.ProcessPendingUpdatesPeriodicTask();

        // Application which only contains reservation load for metric M1
        plb.UpdateApplication(CreateApplicationDescriptionWithCapacities(
            L"TestApp1",
            1,
            4,
            CreateApplicationCapacities(wformatString(L"M1/300/100/40,M2/300/100/40"))));
        plb.UpdateServiceType(ServiceTypeDescription(L"TestServiceType1", std::set<NodeId>()));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService1", L"TestServiceType1", L"TestApp1", true, CreateMetrics(L"M1/1.0/20/10")));
        plb.UpdateService(CreateServiceDescriptionWithApplication(L"TestService2", L"TestServiceType1", L"TestApp1", true, CreateMetrics(L"M2/1.0/20/10")));

        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(0), L"TestService1", 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(1), L"TestService1", 0, CreateReplicas(L"P/0,S/1"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(2), L"TestService2", 0, CreateReplicas(L"P/1,S/2"), 0));
        plb.UpdateFailoverUnit(FailoverUnitDescription(CreateGuid(3), L"TestService2", 0, CreateReplicas(L"P/0,S/1"), 0));
        fm_->RefreshPLB(Stopwatch::Now());

        //Initial placement
        //Nodes:        N0(cap:100)         N1(cap:100)         N2(cap:100)
        //S1,Par0       P(M1:20)            S(M1:10)
        //S1,Par1       P(M1:20)            S(M1:10)
        //S2,Par2                           P(M1:20)            S(M1:10)
        //S2,Par3       P(M2:20)            S(M2:20)
        //----------------------------------  RESERVATION ----------------------------------------
        // Total:      (M1:0,M2:20)         (M1:20,M2:0)       (M1:40,M2:30)
        //------------------------------- EXPECTED TOTAL LOADS ------------------------------------
        // Nodes:      (M1:40,M2:40)        (M1:40,M2:40)      (M1:40,M2:40)
        // Cluster:    (M1:120,M2:120)

        // Swap primary is called
        Federation::NodeId newPrimaryDest = CreateNodeId(1);
        Common::ErrorCode result = plb.TriggerSwapPrimary(
            L"TestService1",
            CreateGuid(0),  // partition GUID
            CreateNodeId(0),  // source node
            newPrimaryDest); // target node
        expect(ErrorCodeValue::Success == result.ReadValue()) << fatal;

        // Cluster total load check
        ServiceModel::LoadMetricInformation metricLoadInfo;
        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M1");
        expect(metricLoadInfo.ClusterLoad == 120) << fatal;

        GetClusterLoadMetricInformation(plb, metricLoadInfo, L"M2");
        expect(metricLoadInfo.ClusterLoad == 120) << fatal;
    }

    static const boost::ut::suite<"TestPLBQuerySuite"> tests = []
    {
        using boost::ut::operator""_test;
        "TestPLBQuerySuite/QueryingBeforeRefresh"_test = [] { Cases().QueryingBeforeRefresh(); };
        "TestPLBQuerySuite/LoadQueriesBasicTest"_test = [] { Cases().LoadQueriesBasicTest(); };
        "TestPLBQuerySuite/LoadQueriesDownNodes"_test = [] { Cases().LoadQueriesDownNodes(); };
        "TestPLBQuerySuite/LoadQueriesWithoutServices"_test = [] { Cases().LoadQueriesWithoutServices(); };
        "TestPLBQuerySuite/LoadQueriesMultipleNodeAndServiceTypes"_test = [] { Cases().LoadQueriesMultipleNodeAndServiceTypes(); };
        "TestPLBQuerySuite/LoadQueriesAfterConstraintCheck"_test = [] { Cases().LoadQueriesAfterConstraintCheck(); };
        "TestPLBQuerySuite/LoadQueriesAfterPlacement"_test = [] { Cases().LoadQueriesAfterPlacement(); };
        "TestPLBQuerySuite/ApplicationLoadClusterWideMultipleDomainsNoMetricsTest"_test = [] { Cases().ApplicationLoadClusterWideMultipleDomainsNoMetricsTest(); };
        "TestPLBQuerySuite/PLBApplicationLoadTest"_test = [] { Cases().PLBApplicationLoadTest(); };
        "TestPLBQuerySuite/PLBApplicationClusterLoadTest"_test = [] { Cases().PLBApplicationClusterLoadTest(); };
        "TestPLBQuerySuite/ApplicationLoadBasicTest"_test = [] { Cases().ApplicationLoadBasicTest(); };
        "TestPLBQuerySuite/ApplicationLoadWithMetricsTest"_test = [] { Cases().ApplicationLoadWithMetricsTest(); };
        "TestPLBQuerySuite/ApplicationLoadAfterUpdate"_test = [] { Cases().ApplicationLoadAfterUpdate(); };
        "TestPLBQuerySuite/AccountReservationInTotalLoad"_test = [] { Cases().AccountReservationInTotalLoad(); };
        "TestPLBQuerySuite/AccountReservationInTotalLoadNodeBufferedCapacity"_test = [] { Cases().AccountReservationInTotalLoadNodeBufferedCapacity(); };
        "TestPLBQuerySuite/AccountReservationInTotalLoadMovePrimaryCommand"_test = [] { Cases().AccountReservationInTotalLoadMovePrimaryCommand(); };
    };
    }

    bool TestPLBQuery::ClassSetup()
    {
        Trace.WriteInfo("PLBQueryTestSource", "Random seed: {0}", PLBConfig::GetConfig().InitialRandomSeed);

        fm_ = std::make_shared<TestFM>();

        return true;
    }

    bool TestPLBQuery::TestSetup()
    {
        fm_->Load();

        return true;
    }

    bool TestPLBQuery::ClassCleanup()
    {
        Trace.WriteInfo("PLBQueryTestSource", "Cleaning up the class.");

        // Dispose PLB
        fm_->PLBTestHelper.Dispose();

        return true;
    }
}
