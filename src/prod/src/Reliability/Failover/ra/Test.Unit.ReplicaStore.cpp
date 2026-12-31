// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ReaderTypes.h"
#include <cstdint>

import std;
import boost.ut;
import opensf.common.tracing;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

class TestReplicaStore
{
protected:
    void AddReplicas(std::wstring const & s)
    {
        std::vector<Replica> v;
        Reader r(s, ReadContext()); 
        bool check = r.ReadVector(L'[', L']', v);
        Verify::IsTrueLogOnError(check, L"Failed to read vector");

        holder_ = ReplicaStoreHolder(std::move(v));
    }

    void AddReplica(int replicaId)
    {
        AddReplica(replicaId, ReplicaRole::Primary, ReplicaRole::Primary);
    }

    void AddReplica(int replicaId, ReplicaRole::Enum pcRole, ReplicaRole::Enum ccRole)
    {
        NodeInstance ni(CreateNodeId(replicaId), 1);
        ReplicaDescription d(ni, replicaId, pcRole, ccRole);
        holder_.ReplicaStoreObj.AddReplica(d, pcRole, ccRole);
    }

    void RemoveReplica(std::int64_t replicaId)
    {
        holder_.ReplicaStoreObj.RemoveReplica(replicaId);
    }

    void Remove(std::initializer_list<std::int64_t> replicas)
    {
        std::vector<std::int64_t> v(replicas.begin(), replicas.end());

        holder_.ReplicaStoreObj.Remove(v);
    }

    void VerifyReplica(int replicaIdExpected, Replica const & actual)
    {
        Verify::AreEqual(replicaIdExpected, actual.ReplicaId, L"ReplicaId");
    }

    void VerifyInvalid(Replica const & actual)
    {
        Verify::IsTrue(actual.IsInvalid, L"Must be invalid");
    }

    NodeId CreateNodeId(int nodeId)
    {
        return NodeId(LargeInteger(0, nodeId));
    }

    void GetAndVerifyExists(int node)
    {
        auto & replica = holder_.ReplicaStoreObj.GetReplica(CreateNodeId(node));
        VerifyReplica(node, replica);
    }

    void GetAndVerifyInvalid(int node)
    {
        auto & replica = holder_.ReplicaStoreObj.GetReplica(CreateNodeId(node));
        VerifyInvalid(replica);
    }

    template<typename T>
    void Verify(std::initializer_list<int> expectedE, T && t)
    {
        std::vector<int> expected(expectedE.begin(), expectedE.end());

        std::vector<int> actual;
        for (auto const & it : t)
        {
            actual.push_back(static_cast<int>(it.ReplicaId));
        }

        Verify::VectorStrict(expected, actual);
    }

    void VerifyConfigurationReplicas(std::initializer_list<int> expectedE)
    {
        Verify(expectedE, holder_.ReplicaStoreObj.ConfigurationReplicas());
    }

    void VerifyConfigurationRemoteReplicas(std::initializer_list<int> expectedE)
    {
        Verify(expectedE, holder_.ReplicaStoreObj.ConfigurationRemoteReplicas());
    }

    void VerifyIdleReplicas(std::initializer_list<int> idleE)
    {
        Verify(idleE, holder_.ReplicaStoreObj.IdleReplicas());
    }

    void VerifyIsLocalReplica(int id, bool expected)
    {
        Verify::AreEqualLogOnError(expected, holder_.ReplicaStoreObj.IsLocalReplica(holder_.ReplicaStoreObj.GetReplica(CreateNodeId(id))), L"IsLocal");
    }

protected:
    ReplicaStoreHolder holder_;
};


namespace Unit
{

namespace TestReplicaStoreSuite
{
struct Cases : TestReplicaStore
{
    void GetReplicaByNodeIdReturnsReplica();
    void GetReplicaByNodeIdNegativeTest();
    void RemoveReplicaMakingVectorEmpty();
    void RemoveMiddleReplica();
    void RemoveManyReplicas();
    void IsLocalReplica();
    void ConfigurationReplicas_IS();
    void ConfigurationReplicas_SN();
    void ConfigurationReplicas_Swap();
    void ConfigurationReplicas_IP();
    void ConfigurationReplicas_SI();
    void ConfigurationReplicas_PI();
    void IdleReplica_Empty();
    void IdleReplica_LocalReplicaIsIdle();
    void IdleReplica_LocalReplicaIsP();
    void IdleReplica_LocalReplicaWIthIdle();
    void IdleReplica_LocalReplicaWIthMultipleIdle();
    void IdleReplica_LocalReplicaWIthConfiguration();
    void IdleReplica_LocalReplicaDuringReconfiguration();
    void Enumeration();
    void ClearTest();
};

void Cases::GetReplicaByNodeIdReturnsReplica()
{
    AddReplica(1);
    AddReplica(2);
    AddReplica(3);

    auto const & constStore = holder_.ReplicaStoreObj;

    {
        auto & replica = holder_.ReplicaStoreObj.GetReplica(CreateNodeId(1));
        VerifyReplica(1, replica);
    }

    {
        auto & replica = constStore.GetReplica(CreateNodeId(1));
        VerifyReplica(1, replica);
    }

    {
        auto & replica = holder_.ReplicaStoreObj.GetReplica(CreateNodeId(2));
        VerifyReplica(2, replica);
    }

    {
        auto & replica = constStore.GetReplica(CreateNodeId(2));
        VerifyReplica(2, replica);
    }
}

void Cases::GetReplicaByNodeIdNegativeTest()
{
    auto const & constStore = holder_.ReplicaStoreObj;

    {
        auto & replica = holder_.ReplicaStoreObj.GetReplica(CreateNodeId(1));
        VerifyInvalid(replica);
    }

    {
        auto const & replica = constStore.GetReplica(CreateNodeId(1));
        VerifyInvalid(replica);
    }

    AddReplica(1);

    {
        auto & replica = holder_.ReplicaStoreObj.GetReplica(CreateNodeId(2));
        VerifyInvalid(replica);
    }

    {
        auto const & replica = constStore.GetReplica(CreateNodeId(2));
        VerifyInvalid(replica);
    }
}

void Cases::RemoveReplicaMakingVectorEmpty()
{
    AddReplica(1);

    RemoveReplica(1);

    GetAndVerifyInvalid(1);
}

void Cases::RemoveMiddleReplica()
{
    AddReplica(1);
    AddReplica(2);
    AddReplica(3);

    RemoveReplica(2);

    GetAndVerifyExists(1);
    GetAndVerifyInvalid(2);
    GetAndVerifyExists(3);
}

void Cases::RemoveManyReplicas()
{
    AddReplicas(L"[P/P 1] [I/S 2] [N/I 3]");

    Remove({ 2, 3 });
    GetAndVerifyExists(1);
    GetAndVerifyInvalid(2);
    GetAndVerifyInvalid(3);
}

void Cases::IsLocalReplica()
{
    AddReplicas(L"[P/P 1] [I/S 2] [N/I 3]");

    VerifyIsLocalReplica(1, true);
    VerifyIsLocalReplica(2, false);
    VerifyIsLocalReplica(3, false);
    VerifyIsLocalReplica(4, false);
}

void Cases::ConfigurationReplicas_IS()
{
    AddReplicas(L"[P/P 1] [I/S 2] [S/S 3] [N/I 4]");

    VerifyConfigurationReplicas({ 1, 2, 3 });
    VerifyConfigurationRemoteReplicas({ 2, 3 });
}

void Cases::ConfigurationReplicas_SN()
{
    AddReplicas(L"[P/P 1] [I/S 2] [S/N 3] [N/I 4]");

    VerifyConfigurationReplicas({ 1, 2, 3 });
    VerifyConfigurationRemoteReplicas({ 2, 3 });
}

void Cases::ConfigurationReplicas_Swap()
{
    AddReplicas(L"[P/S 1] [S/P 2]");

    VerifyConfigurationReplicas({ 1, 2});
    VerifyConfigurationRemoteReplicas({ 2});
}

void Cases::ConfigurationReplicas_IP()
{
    AddReplicas(L"[I/P 1] [S/S 2] [P/S 3]");

    VerifyConfigurationReplicas({ 1, 2, 3 });
    VerifyConfigurationRemoteReplicas({ 2, 3 });
}

void Cases::ConfigurationReplicas_SI()
{
    AddReplicas(L"[S/P 1] [S/S 2] [S/I 3]");

    VerifyConfigurationReplicas({ 1, 2, 3 });
    VerifyConfigurationRemoteReplicas({ 2, 3 });
}

void Cases::ConfigurationReplicas_PI()
{
    AddReplicas(L"[S/P 1] [S/S 2] [P/I 3] [I/S 4]");

    VerifyConfigurationReplicas({ 1, 2, 3, 4 });
    VerifyConfigurationRemoteReplicas({ 2, 3, 4 });
}

void Cases::IdleReplica_Empty()
{
    VerifyIdleReplicas({});
}

void Cases::IdleReplica_LocalReplicaIsIdle()
{
    AddReplicas(L"[N/I 1]");
    VerifyIdleReplicas({});
}

void Cases::IdleReplica_LocalReplicaIsP()
{
    AddReplicas(L"[N/P 1]");
    VerifyIdleReplicas({});
}

void Cases::IdleReplica_LocalReplicaWIthIdle()
{
    AddReplicas(L"[N/P 1] [N/I 2]");
    VerifyIdleReplicas({2});
}

void Cases::IdleReplica_LocalReplicaWIthMultipleIdle()
{
    AddReplicas(L"[N/P 1] [N/I 2] [N/I 3]");
    VerifyIdleReplicas({ 2, 3 });
}

void Cases::IdleReplica_LocalReplicaWIthConfiguration()
{
    AddReplicas(L"[N/P 1] [N/S 2] [N/I 3]");
    VerifyIdleReplicas({ 3 });
}

void Cases::IdleReplica_LocalReplicaDuringReconfiguration()
{
    AddReplicas(L"[P/P 1] [S/S 2] [S/I 3] [S/N 4] [I/S 5] [N/I 6]");
    VerifyIdleReplicas({ 6 });
}

void Cases::Enumeration()
{
    AddReplicas(L"[P/P 1] [S/S 2]");

    Verify({ 1, 2 }, holder_.ReplicaStoreObj);

    auto const & store = holder_.ReplicaStoreObj;
    Verify({ 1, 2 }, store);
}

void Cases::ClearTest()
{
    AddReplicas(L"[P/P 1] [S/S 2]");

    holder_.ReplicaStoreObj.Clear();

    Verify({}, holder_.ReplicaStoreObj);
}
static const boost::ut::suite<"Unit/TestReplicaStoreSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestReplicaStoreSuite/GetReplicaByNodeIdReturnsReplica"_test = [] { Cases().GetReplicaByNodeIdReturnsReplica(); };
    "Unit/TestReplicaStoreSuite/GetReplicaByNodeIdNegativeTest"_test = [] { Cases().GetReplicaByNodeIdNegativeTest(); };
    "Unit/TestReplicaStoreSuite/RemoveReplicaMakingVectorEmpty"_test = [] { Cases().RemoveReplicaMakingVectorEmpty(); };
    "Unit/TestReplicaStoreSuite/RemoveMiddleReplica"_test = [] { Cases().RemoveMiddleReplica(); };
    "Unit/TestReplicaStoreSuite/RemoveManyReplicas"_test = [] { Cases().RemoveManyReplicas(); };
    "Unit/TestReplicaStoreSuite/IsLocalReplica"_test = [] { Cases().IsLocalReplica(); };
    "Unit/TestReplicaStoreSuite/ConfigurationReplicas_IS"_test = [] { Cases().ConfigurationReplicas_IS(); };
    "Unit/TestReplicaStoreSuite/ConfigurationReplicas_SN"_test = [] { Cases().ConfigurationReplicas_SN(); };
    "Unit/TestReplicaStoreSuite/ConfigurationReplicas_Swap"_test = [] { Cases().ConfigurationReplicas_Swap(); };
    "Unit/TestReplicaStoreSuite/ConfigurationReplicas_IP"_test = [] { Cases().ConfigurationReplicas_IP(); };
    "Unit/TestReplicaStoreSuite/ConfigurationReplicas_SI"_test = [] { Cases().ConfigurationReplicas_SI(); };
    "Unit/TestReplicaStoreSuite/ConfigurationReplicas_PI"_test = [] { Cases().ConfigurationReplicas_PI(); };
    "Unit/TestReplicaStoreSuite/IdleReplica_Empty"_test = [] { Cases().IdleReplica_Empty(); };
    "Unit/TestReplicaStoreSuite/IdleReplica_LocalReplicaIsIdle"_test = [] { Cases().IdleReplica_LocalReplicaIsIdle(); };
    "Unit/TestReplicaStoreSuite/IdleReplica_LocalReplicaIsP"_test = [] { Cases().IdleReplica_LocalReplicaIsP(); };
    "Unit/TestReplicaStoreSuite/IdleReplica_LocalReplicaWIthIdle"_test = [] { Cases().IdleReplica_LocalReplicaWIthIdle(); };
    "Unit/TestReplicaStoreSuite/IdleReplica_LocalReplicaWIthMultipleIdle"_test = [] { Cases().IdleReplica_LocalReplicaWIthMultipleIdle(); };
    "Unit/TestReplicaStoreSuite/IdleReplica_LocalReplicaWIthConfiguration"_test = [] { Cases().IdleReplica_LocalReplicaWIthConfiguration(); };
    "Unit/TestReplicaStoreSuite/IdleReplica_LocalReplicaDuringReconfiguration"_test = [] { Cases().IdleReplica_LocalReplicaDuringReconfiguration(); };
    "Unit/TestReplicaStoreSuite/Enumeration"_test = [] { Cases().Enumeration(); };
    "Unit/TestReplicaStoreSuite/ClearTest"_test = [] { Cases().ClearTest(); };
};
}


}
