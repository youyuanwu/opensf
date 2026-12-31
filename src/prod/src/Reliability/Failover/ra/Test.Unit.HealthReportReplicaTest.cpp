// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ReplicaStateTypes.h"
#include <cstdint>

import std;
import boost.ut;
import opensf.common.formatting;
import opensf.failover.ra.testing;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

class TestHealthReportReplica : public TestBase
{
protected:
    TestHealthReportReplica()
    {
    }


    bool TestSetup();
    bool TestCleanup();

    HealthReportReplica GenerateHealthReportReplica(
        ReplicaRole::Enum previousRole,
        ReplicaRole::Enum currentRole,
        bool isUp,
        ReconfigurationAgentComponent::ReplicaStates::Enum state,
        std::int64_t replicaId,
        std::int64_t nodeId)
    {
        NodeInstance nodeInstance(NodeId(LargeInteger(0, nodeId)), 1);
        auto rv = Replica(nodeInstance, replicaId, 1);
        rv.PreviousConfigurationRole = previousRole;
        rv.CurrentConfigurationRole = currentRole;
        rv.IsUp = isUp;
        rv.State = state;

        return HealthReportReplica(rv);
    }
};

namespace Unit
{

namespace TestHealthReportReplicaSuite
{
struct Cases : TestHealthReportReplica
{
    void HealthReportReplicaStringRepresentationTest();
    void HealthReportReplicaStringRepresentation2Test();
    void HealthReportReplicaStringRepresentation3Test();
    void EqualityOperatorTest();
};

void Cases::HealthReportReplicaStringRepresentationTest()
{
    //NodeId is 14 in string because its a hex value
    std::wstring expected = L"S/P InBuild 14 2";
    auto hrp = GenerateHealthReportReplica(ReplicaRole::Secondary, ReplicaRole::Primary, true, ReconfigurationAgentComponent::ReplicaStates::InBuild, 2, 20);

    Verify::AreEqual(expected, hrp.GetStringRepresentation());
}

void Cases::HealthReportReplicaStringRepresentation2Test()
{
    //NodeId is f in string because its a hex value
    std::wstring expected = L"I/S Down f 6";
    auto hrp = GenerateHealthReportReplica(ReplicaRole::Idle, ReplicaRole::Secondary, false, ReconfigurationAgentComponent::ReplicaStates::Ready, 6, 15);

    Verify::AreEqual(expected, hrp.GetStringRepresentation());
}

void Cases::HealthReportReplicaStringRepresentation3Test()
{
    //NodeId is f in string because its a hex value
    std::wstring expected = L"P/S Dropped 10 3";
    auto hrp = GenerateHealthReportReplica(ReplicaRole::Primary, ReplicaRole::Secondary, false, ReconfigurationAgentComponent::ReplicaStates::Dropped, 3, 16);

    Verify::AreEqual(expected, hrp.GetStringRepresentation());
}

void Cases::EqualityOperatorTest()
{
    auto baseHrp = GenerateHealthReportReplica(ReplicaRole::Secondary, ReplicaRole::Primary, true, ReconfigurationAgentComponent::ReplicaStates::InBuild, 2, 20);
    auto equalHrp = GenerateHealthReportReplica(ReplicaRole::Secondary, ReplicaRole::Primary, true, ReconfigurationAgentComponent::ReplicaStates::InBuild, 2, 20);
    Verify::IsTrue(baseHrp == equalHrp, L"Difference found in equal HealthReportReplicas");

    auto difPCRole = GenerateHealthReportReplica(ReplicaRole::Primary, ReplicaRole::Primary, true, ReconfigurationAgentComponent::ReplicaStates::InBuild, 2, 20);
    Verify::IsTrue(baseHrp != difPCRole, L"PC Role");

    auto difCCRole = GenerateHealthReportReplica(ReplicaRole::Secondary, ReplicaRole::Secondary, true, ReconfigurationAgentComponent::ReplicaStates::InBuild, 2, 20);
    Verify::IsTrue(baseHrp != difCCRole, L"CC Role");

    auto downReplica = GenerateHealthReportReplica(ReplicaRole::Secondary, ReplicaRole::Primary, false, ReconfigurationAgentComponent::ReplicaStates::InBuild, 2, 20);
    Verify::IsTrue(baseHrp != downReplica, L"Up/Down difference");

    auto difStateReplica = GenerateHealthReportReplica(ReplicaRole::Secondary, ReplicaRole::Primary, true, ReconfigurationAgentComponent::ReplicaStates::Ready, 2, 20);
    Verify::IsTrue(baseHrp != difStateReplica, L"Replica State");

    auto difReplicaId = GenerateHealthReportReplica(ReplicaRole::Secondary, ReplicaRole::Primary, true, ReconfigurationAgentComponent::ReplicaStates::InBuild, 3, 20);
    Verify::IsTrue(baseHrp != difReplicaId, L"ReplicaId");

    auto difNodeId = GenerateHealthReportReplica(ReplicaRole::Secondary, ReplicaRole::Primary, true, ReconfigurationAgentComponent::ReplicaStates::InBuild, 2, 21);
    Verify::IsTrue(baseHrp != difNodeId, L"NodeId");
}


static const boost::ut::suite<"Unit/TestHealthReportReplicaSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestHealthReportReplicaSuite/HealthReportReplicaStringRepresentationTest"_test = [] { Cases().HealthReportReplicaStringRepresentationTest(); };
    "Unit/TestHealthReportReplicaSuite/HealthReportReplicaStringRepresentation2Test"_test = [] { Cases().HealthReportReplicaStringRepresentation2Test(); };
    "Unit/TestHealthReportReplicaSuite/HealthReportReplicaStringRepresentation3Test"_test = [] { Cases().HealthReportReplicaStringRepresentation3Test(); };
    "Unit/TestHealthReportReplicaSuite/EqualityOperatorTest"_test = [] { Cases().EqualityOperatorTest(); };
};
}

}
