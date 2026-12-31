// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ConfigEntry.h"
#include "Common/EnumTrace.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.failover.ra.scenarios;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateItemHelper;

namespace
{
    std::wstring const Persisted = L"SP1";
    std::wstring const Volatile = L"SV1";
    std::wstring const Stateless = L"SL1";
    std::wstring const FM = L"FM";
}

class TestStateMachine_FailoverUnitInitialization : public StateMachineTestBase
{
protected:
    FailoverUnit & Run(std::wstring const & shortName, std::wstring const & initial)
    {
        Test.AddFT(shortName, initial);

        Test.RestartRA();

        return Test.GetFT(shortName);
    }

    void RunAndVerify(std::wstring const & shortName, std::wstring const & initial, std::wstring const & expected)
    {
        Run(shortName, initial);

        Test.ValidateFT(shortName, expected);
    }

    void ServiceDescriptionIsFixedForBackwardCompatibilityTest(
        std::function<void(FailoverUnit&)> modifier)
    {
        std::wstring const shortName = L"SP1";
        std::wstring const initial = L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]";

        auto & test = Test;

        test.AddFT(shortName, initial);

        auto * ft = &test.GetFT(shortName);
        modifier(*ft);

        auto nodeInstanceCopy = Default::GetInstance().NodeInstance;
        nodeInstanceCopy.IncrementInstanceId();

        test.ExecuteUpdateStateOnLfumLoad(shortName, nodeInstanceCopy);

        ft = &test.GetFT(shortName);
        if (ft->IsOpen)
        {
            Verify::AreEqualLogOnError(ft->ServiceDescription.PackageVersionInstance, ft->LocalReplica.PackageVersionInstance, L"PackageVersionInstance");
        }
    }

    ServiceModel::ServicePackageVersionInstance MakeHigher(ServiceModel::ServicePackageVersionInstance const & input)
    {
        return ServiceModel::ServicePackageVersionInstance(input.Version, input.InstanceId + 1);
    }

    void VerifyFMMessageRetrySet(std::wstring const& shortName, FailoverManagerId const& expectedFMId)
    {        
        auto actual = Test.GetFT(shortName).FMMessageStateObj.FMMessageRetryPending.Id;
        auto expected = EntitySetIdentifier(EntitySetName::FailoverManagerMessageRetry, expectedFMId);
        Verify::AreEqual(expected, actual, wformatString("FM Set id for {0}. {1}. {2}", shortName, expected, actual));
    }

    void VerifyReplicaUploadPendingSet(std::wstring const& shortName, FailoverManagerId const& expectedFMId)
    {
        auto actual = Test.GetFT(shortName).ReplicaUploadStateObj.ReplicaUploadPending.Id;
        auto expected = EntitySetIdentifier(EntitySetName::ReplicaUploadPending, expectedFMId);
        Verify::AreEqual(expected, actual, wformatString("FM Set id for {0}. {1}. {2}", shortName, expected, actual));
    }

    void RunAndVerifySet(std::wstring const & shortName, FailoverManagerId const & expectedFMId)
    {
        Recreate();

        Run(shortName, L"C None 000/000/411 1:1 -");

        VerifyFMMessageRetrySet(shortName, expectedFMId);
        VerifyReplicaUploadPendingSet(shortName, expectedFMId);
    }

    void RunInsertNewFTAndVerifySet(std::wstring const & shortName, FailoverManagerId const & expectedFMId)
    {
        Recreate();

        if (shortName == Stateless)
        {
            Test.ProcessFMMessageAndDrain<MessageType::AddInstance>(shortName, L"000/411 [N/N IB U 1:1]");
        }
        else
        {
            Test.ProcessFMMessageAndDrain<MessageType::AddPrimary>(shortName, L"411/422 [N/P IB U 1:1]");
        }

        VerifyFMMessageRetrySet(shortName, expectedFMId);
        VerifyReplicaUploadPendingSet(shortName, expectedFMId);
    }
};

namespace StateMachine
{

namespace TestStateMachine_FailoverUnitInitializationSuite
{
struct Cases : TestStateMachine_FailoverUnitInitialization
{
    void SanityTest();
    void LocalReplicaDeletedIsPreserved();
    void IDStaysID();
    void RDGoesToSB();
    void NodeInstanceIsUpdated();
    void DownReplicaInstanceIdIsSet();
    void StatelessIsClosed();
    void VolatileIsClosed();
    void VolatileIsDeleted();
    void SetIdentifierVerifier_LfumLoad();
    void SetIdentifierVerifier_Insert();
    void ServiceDesc_BackwardCompatibility_SP_SDIsLower();
    void ServiceDesc_BackwardCompatibility_SP_VersionIsLower();
    void ServiceDesc_BackwardCompatibility_SP_BothAreEqual();
};

void Cases::SanityTest()
{
    RunAndVerify(
        Persisted, 
        L"O Phase2_Catchup 022/033/044 1:1 BJ [N/N/P RD U N F 1:1]",
        L"O None 022/033/044 1:1 1 - [N/N/P SB D N F 1:2:1:1]");
}

void Cases::LocalReplicaDeletedIsPreserved()
{
    auto & ft = Run(Persisted, L"O Phase2_Catchup 022/033/044 1:1 BJHlL [N/N/P ID U N F 1:1]");
    Verify::IsTrue(ft.LocalReplicaDeleted, L"LocalReplicaDeleted");
}

void Cases::IDStaysID()
{
    auto & ft = Run(Persisted, L"O Phase2_Catchup 022/033/044 1:1 BJ [N/N/P ID U N F 1:1]");
    Verify::AreEqual(ReconfigurationAgentComponent::ReplicaStates::InDrop, ft.LocalReplica.State, L"State");
}

void Cases::RDGoesToSB()
{
    auto & ft = Run(Persisted, L"O None 000/000/411 1:1 CM [N/N/P RD U N F 1:1]");
    Verify::AreEqual(ReconfigurationAgentComponent::ReplicaStates::StandBy, ft.LocalReplica.State, L"State");
}

void Cases::NodeInstanceIsUpdated()
{
    auto & ft = Run(Persisted, L"O Phase2_Catchup 022/033/044 1:1 BJ [N/N/P ID U N F 1:1]");
    Verify::AreEqual(2, ft.LocalReplica.FederationNodeInstance.InstanceId, L"Node Instance");
}

void Cases::DownReplicaInstanceIdIsSet()
{
    auto & ft = Run(Persisted, L"O None 000/000/411 1:1 - [N/N/P RD U N F 1:1]");
    Verify::AreEqual(1, ft.FMMessageStateObj.DownReplicaInstanceId, L"DownReplicaInstance");
}

void Cases::StatelessIsClosed()
{
    RunAndVerify(
        Stateless, 
        L"O None 000/000/411 1:1 - [N/N/N RD U N F 1:1]",
        L"C None 000/000/411 1:1 -");
}

void Cases::VolatileIsClosed()
{
    RunAndVerify(
        Volatile,
        L"O None 000/000/411 1:1 - [N/N/P RD U N F 1:1]",
        L"C None 000/000/411 1:1 -");
}

void Cases::VolatileIsDeleted()
{
    RunAndVerify(
        Volatile,
        L"O None 000/000/411 1:1 CMHlL [N/N/P ID U N F 1:1]",
        L"C None 000/000/411 1:1 LP");
}

void Cases::SetIdentifierVerifier_LfumLoad()
{
    RunAndVerifySet(Stateless, *FailoverManagerId::Fm);
    RunAndVerifySet(Volatile, *FailoverManagerId::Fm);
    RunAndVerifySet(Persisted, *FailoverManagerId::Fm);
    RunAndVerifySet(FM, *FailoverManagerId::Fmm);
}

void Cases::SetIdentifierVerifier_Insert()
{
    RunInsertNewFTAndVerifySet(Stateless, *FailoverManagerId::Fm);
    RunInsertNewFTAndVerifySet(Volatile, *FailoverManagerId::Fm);
    RunInsertNewFTAndVerifySet(Persisted, *FailoverManagerId::Fm);
    RunInsertNewFTAndVerifySet(FM, *FailoverManagerId::Fmm);
}

void Cases::ServiceDesc_BackwardCompatibility_SP_SDIsLower()
{
    ServiceDescriptionIsFixedForBackwardCompatibilityTest(
        [&](FailoverUnit & ft)
    {
        ft.LocalReplica.PackageVersionInstance = MakeHigher(ft.LocalReplica.PackageVersionInstance);
    });
}

void Cases::ServiceDesc_BackwardCompatibility_SP_VersionIsLower()
{
    ServiceDescriptionIsFixedForBackwardCompatibilityTest(
        [&](FailoverUnit & ft)
    {
        ft.Test_GetServiceDescription().PackageVersionInstance = MakeHigher(ft.LocalReplica.PackageVersionInstance);
    });
}

void Cases::ServiceDesc_BackwardCompatibility_SP_BothAreEqual()
{
    ServiceDescriptionIsFixedForBackwardCompatibilityTest([&](FailoverUnit &){});
}

static const boost::ut::suite<"StateMachine/TestStateMachine_FailoverUnitInitializationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/SanityTest"_test = [] { Cases().SanityTest(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/LocalReplicaDeletedIsPreserved"_test = [] { Cases().LocalReplicaDeletedIsPreserved(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/IDStaysID"_test = [] { Cases().IDStaysID(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/RDGoesToSB"_test = [] { Cases().RDGoesToSB(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/NodeInstanceIsUpdated"_test = [] { Cases().NodeInstanceIsUpdated(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/DownReplicaInstanceIdIsSet"_test = [] { Cases().DownReplicaInstanceIdIsSet(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/StatelessIsClosed"_test = [] { Cases().StatelessIsClosed(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/VolatileIsClosed"_test = [] { Cases().VolatileIsClosed(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/VolatileIsDeleted"_test = [] { Cases().VolatileIsDeleted(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/SetIdentifierVerifier_LfumLoad"_test = [] { Cases().SetIdentifierVerifier_LfumLoad(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/SetIdentifierVerifier_Insert"_test = [] { Cases().SetIdentifierVerifier_Insert(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/ServiceDesc_BackwardCompatibility_SP_SDIsLower"_test = [] { Cases().ServiceDesc_BackwardCompatibility_SP_SDIsLower(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/ServiceDesc_BackwardCompatibility_SP_VersionIsLower"_test = [] { Cases().ServiceDesc_BackwardCompatibility_SP_VersionIsLower(); };
    "StateMachine/TestStateMachine_FailoverUnitInitializationSuite/ServiceDesc_BackwardCompatibility_SP_BothAreEqual"_test = [] { Cases().ServiceDesc_BackwardCompatibility_SP_BothAreEqual(); };
};
}

}
