// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>
#include "Common/Config.h"
#include "Common/ConfigEntry.h"
#include "Common/FormatHandler.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.failover.ra.scenarios;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

class TestStateMachine_ServiceTypeEnabledDisabled
{
protected:
    TestStateMachine_ServiceTypeEnabledDisabled() { expect(TestSetup()) << fatal; }
    bool TestSetup(); ;
    ~TestStateMachine_ServiceTypeEnabledDisabled() { expect(TestCleanup()) << fatal; }
    bool TestCleanup(); ;

    void PerformAddPrimary(std::wstring const & shortName) const;

    void ProcessServiceTypeEnabled(std::wstring const& shortName, std::uint64_t sequenceNumber) const;
    void ProcessServiceTypeDisabled(std::wstring const& shortName, std::uint64_t sequenceNumber) const;

    void ValidateNoEnabledMessage() const;
    void ValidateNoDisabledMessage() const;

    void ValidateEnabledMessage(std::wstring const& shortName, std::uint64_t sequenceNumber) const;
    void ValidateDisabledMessage(std::wstring const& shortName, std::uint64_t sequenceNumber) const;

    void ProcessEnabledReply(std::uint64_t sequenceNumber) const;
    void ProcessDisabledReply(std::uint64_t sequenceNumber) const;

    void ResetAll() const;
    void RequestWork() const;
    void Drain() const;
    void RequestAndDrain() const;

    ScenarioTest & GetScenarioTest() const
    {
        return holder_->ScenarioTestObj;
    }

    FailoverConfig & GetConfig() const
    {
        return GetScenarioTest().UTContext.Config;
    }

    ScenarioTestHolderUPtr holder_;
};

bool TestStateMachine_ServiceTypeEnabledDisabled::TestSetup()
{
    holder_ = ScenarioTestHolder::Create();

    GetConfig().PerServiceTypeMinimumIntervalBetweenMessageToFM = TimeSpan::FromMinutes(1);
    GetConfig().PerNodeMinimumIntervalBetweenServiceTypeMessageToFM = TimeSpan::FromMinutes(1);

    return true;
}

bool TestStateMachine_ServiceTypeEnabledDisabled::TestCleanup()
{
    holder_.reset();
    return true;
}

void TestStateMachine_ServiceTypeEnabledDisabled::PerformAddPrimary(std::wstring const & shortName) const
{
    auto & test = GetScenarioTest();
    test.ProcessFMMessageAndDrain<MessageType::AddPrimary>(shortName, L"311/422 [P/P IB U 1:1]");
}

void TestStateMachine_ServiceTypeEnabledDisabled::ProcessServiceTypeEnabled(std::wstring const & shortName, std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ProcessServiceTypeEnabled(shortName, sequenceNumber);
}

void TestStateMachine_ServiceTypeEnabledDisabled::ProcessServiceTypeDisabled(std::wstring const & shortName, std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ProcessServiceTypeDisabled(shortName, sequenceNumber);
}

void TestStateMachine_ServiceTypeEnabledDisabled::ValidateNoEnabledMessage() const
{
    GetScenarioTest().ValidateNoFMMessagesOfType<MessageType::ServiceTypeEnabled>();
}

void TestStateMachine_ServiceTypeEnabledDisabled::ValidateNoDisabledMessage() const
{
    GetScenarioTest().ValidateNoFMMessagesOfType<MessageType::ServiceTypeDisabled>();
}

void TestStateMachine_ServiceTypeEnabledDisabled::ValidateEnabledMessage(std::wstring const & shortName, std::uint64_t sequenceNumber) const
{
    auto serviceTypeId = GetScenarioTest().GetSingleFTContext(shortName).STInfo.ServiceTypeId;

    auto body = wformatString(
        "[{0}] {1}",
        shortName,
        sequenceNumber);

     GetScenarioTest().ValidateFMMessage<MessageType::ServiceTypeEnabled>(body);
}

void TestStateMachine_ServiceTypeEnabledDisabled::ValidateDisabledMessage(std::wstring const & shortName, std::uint64_t sequenceNumber) const
{
    auto serviceTypeId = GetScenarioTest().GetSingleFTContext(shortName).STInfo.ServiceTypeId;

    auto body = wformatString(
        "[{0}] {1}",
        shortName,
        sequenceNumber);

    GetScenarioTest().ValidateFMMessage<MessageType::ServiceTypeDisabled>(body);
}

void TestStateMachine_ServiceTypeEnabledDisabled::ProcessEnabledReply(std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ProcessFMMessage<MessageType::ServiceTypeEnabledReply>(wformatString("{0}", sequenceNumber));
}

void TestStateMachine_ServiceTypeEnabledDisabled::ProcessDisabledReply(std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ProcessFMMessage<MessageType::ServiceTypeDisabledReply>(wformatString("{0}", sequenceNumber));
}

void TestStateMachine_ServiceTypeEnabledDisabled::ResetAll() const
{
    GetScenarioTest().ResetAll();
}

void TestStateMachine_ServiceTypeEnabledDisabled::RequestWork() const
{
    GetScenarioTest().StateItemHelpers.MessageRetryHelper.RequestWork();
}

void TestStateMachine_ServiceTypeEnabledDisabled::Drain() const
{
    GetScenarioTest().DrainJobQueues();
}

void TestStateMachine_ServiceTypeEnabledDisabled::RequestAndDrain() const
{
    RequestWork();
    Drain();
}

namespace StateMachine
{

namespace TestStateMachine_ServiceTypeEnabledDisabledSuite
{
struct Cases : TestStateMachine_ServiceTypeEnabledDisabled
{
    void ServiceTypeUpdate_MessageIsSent_Disabled();
    void ServiceTypeUpdate_MessageIsSent_Enabled();
    void ServiceTypeUpdate_EnabledMessageNotSent_Disabled();
    void ServiceTypeUpdate_DisabledMessageNotSent_Enabled();
    void ServiceTypeUpdate_HigherSequenceNumEnable_Disabled();
    void ServiceTypeUpdate_HigherSequenceNumDisable_Enabled();
    void ServiceTypeUpdate_LowerSequenceNumEnable_Disabled();
    void ServiceTypeUpdate_LowerSequenceNumDisable_Enabled();
    void ServiceTypeUpdate_RetriesMessage_Disabled();
    void ServiceTypeUpdate_RetriesMessage_Enabled();
    void ServiceTypeUpdate_ClearsPendingAfterReply_Disabled();
    void ServiceTypeUpdate_ClearsPendingAfterReply_Enabled();
    void ServiceTypeUpdate_LowerSequenceNumberReplyIgnored_Disabled();
    void ServiceTypeUpdate_LowerSequenceNumberReplyIgnored_Enabled();
    void ServiceTypeUpdate_MessageShortCircuit_SendsOnlyDisabledMessageFirst();
    void ServiceTypeUpdate_MessageShortCircuit_SendsOnlyDisabledMessageFirst2();
    void ServiceTypeUpdate_MessageShortCircuit_SendsEnabledAfterDisabledCleared();
    void ServiceTypeUpdate_MessageShortCircuit_SendsDisabledAfterEnabledUpdate();
    void ServiceTypeUpdate_MessageShortCircuit_DoesNotIncrementWhenUnnecessary();
};

/*
    Test messages are/aren't sent
*/

void Cases::ServiceTypeUpdate_MessageIsSent_Disabled()
{
    ProcessServiceTypeDisabled(L"SP1", 1); // msg sn: 1
    Drain();

    ValidateDisabledMessage(L"SP1", 2);
}

void Cases::ServiceTypeUpdate_MessageIsSent_Enabled()
{
    ProcessServiceTypeEnabled(L"SP1", 1); // msg sn: 1
    Drain();

    ValidateEnabledMessage(L"SP1", 2);
}

void Cases::ServiceTypeUpdate_EnabledMessageNotSent_Disabled()
{
    ProcessServiceTypeDisabled(L"SP1", 1);
    Drain();

    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_DisabledMessageNotSent_Enabled()
{
    ProcessServiceTypeEnabled(L"SP1", 1);
    Drain();

    ValidateNoDisabledMessage();
}

/*
    Test for handling of updates with different sequence numbers
*/

void Cases::ServiceTypeUpdate_HigherSequenceNumEnable_Disabled()
{
    ProcessServiceTypeDisabled(L"SP1", 1); // msg sn: 1
    ProcessServiceTypeEnabled(L"SP1", 2);  // msg sn: 2
    Drain();

    ValidateEnabledMessage(L"SP1", 3);
    ValidateNoDisabledMessage();
}

void Cases::ServiceTypeUpdate_HigherSequenceNumDisable_Enabled()
{
    ProcessServiceTypeEnabled(L"SP1", 1);  // msg sn: 1
    ProcessServiceTypeDisabled(L"SP1", 2); // msg sn: 2
    Drain();

    ValidateDisabledMessage(L"SP1", 3);
    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_LowerSequenceNumEnable_Disabled()
{
    ProcessServiceTypeDisabled(L"SP1", 2); // msg sn: 1
    ProcessServiceTypeEnabled(L"SP1", 1);  // msg sn: 1
    Drain();

    ValidateDisabledMessage(L"SP1", 2);
    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_LowerSequenceNumDisable_Enabled()
{
    ProcessServiceTypeEnabled(L"SP1", 2);  // msg sn: 1
    ProcessServiceTypeDisabled(L"SP1", 1); // msg sn: 1
    Drain();

    ValidateEnabledMessage(L"SP1", 2);
    ValidateNoDisabledMessage();
}

/*
    Tests for message retries
*/

void Cases::ServiceTypeUpdate_RetriesMessage_Disabled()
{
    ProcessServiceTypeDisabled(L"SP1", 1); // msg sn: 1

    ResetAll();
    RequestAndDrain();

    ValidateDisabledMessage(L"SP1", 2);
    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_RetriesMessage_Enabled()
{
    ProcessServiceTypeEnabled(L"SP1", 1); // msg sn: 1

    ResetAll();
    RequestAndDrain();

    ValidateEnabledMessage(L"SP1", 2);
    ValidateNoDisabledMessage();
}

/*
    Tests for reply handling
*/

void Cases::ServiceTypeUpdate_ClearsPendingAfterReply_Disabled()
{
    ProcessServiceTypeDisabled(L"SP1", 1); // msg sn: 1
    ProcessDisabledReply(1);

    ResetAll();
    RequestAndDrain();

    ValidateNoDisabledMessage();
    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_ClearsPendingAfterReply_Enabled()
{
    ProcessServiceTypeEnabled(L"SP1", 1); // msg sn: 1
    ProcessEnabledReply(1);

    ResetAll();
    RequestAndDrain();

    ValidateNoDisabledMessage();
    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_LowerSequenceNumberReplyIgnored_Disabled()
{
    ProcessServiceTypeDisabled(L"SP1", 1); // msg sn: 1
    ProcessDisabledReply(0);
    Drain();

    ValidateDisabledMessage(L"SP1", 2);
    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_LowerSequenceNumberReplyIgnored_Enabled()
{
    ProcessServiceTypeEnabled(L"SP1", 1);  // msg sn: 1
    ProcessEnabledReply(0);
    Drain();

    ValidateEnabledMessage(L"SP1", 2);
    ValidateNoDisabledMessage();
}

/*
    Tests for message short-circuiting
*/

void Cases::ServiceTypeUpdate_MessageShortCircuit_SendsOnlyDisabledMessageFirst()
{
    ProcessServiceTypeEnabled(L"SP2", 1);  // msg sn: 1
    ProcessServiceTypeDisabled(L"SP1", 2); // msg sn: 2
    Drain();

    ValidateDisabledMessage(L"SP1", 3);
    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_MessageShortCircuit_SendsOnlyDisabledMessageFirst2()
{
    ProcessServiceTypeDisabled(L"SP1", 1); // msg sn: 1
    ProcessServiceTypeEnabled(L"SP2", 2);  // msg sn: 1
    Drain();

    ValidateDisabledMessage(L"SP1", 2);
    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_MessageShortCircuit_SendsEnabledAfterDisabledCleared()
{
    GetConfig().PerServiceTypeMinimumIntervalBetweenMessageToFM = TimeSpan::FromSeconds(0);
    GetConfig().PerNodeMinimumIntervalBetweenServiceTypeMessageToFM = TimeSpan::FromSeconds(0);

    ProcessServiceTypeEnabled(L"SP1", 1);  // msg sn: 1
    ProcessServiceTypeDisabled(L"SP2", 2); // msg sn: 2
    ResetAll();

    ProcessDisabledReply(2);               // msg sn: 2

    ResetAll();
    RequestAndDrain();                     // msg sn: 3

    ValidateEnabledMessage(L"SP1", 3);
    ValidateNoDisabledMessage();
}

void Cases::ServiceTypeUpdate_MessageShortCircuit_SendsDisabledAfterEnabledUpdate()
{

    ProcessServiceTypeDisabled(L"SP1", 1); // msg sn: 1
    ProcessServiceTypeEnabled(L"SP2", 2);  // msg sn: 1
    ResetAll();

    GetConfig().PerServiceTypeMinimumIntervalBetweenMessageToFM = TimeSpan::FromSeconds(0);
    GetConfig().PerNodeMinimumIntervalBetweenServiceTypeMessageToFM = TimeSpan::FromSeconds(0);

    RequestAndDrain();                     // msg sn: 2

    ValidateDisabledMessage(L"SP1", 2);
    ValidateNoEnabledMessage();
}

void Cases::ServiceTypeUpdate_MessageShortCircuit_DoesNotIncrementWhenUnnecessary()
{
    GetConfig().PerServiceTypeMinimumIntervalBetweenMessageToFM = TimeSpan::FromSeconds(0);
    GetConfig().PerNodeMinimumIntervalBetweenServiceTypeMessageToFM = TimeSpan::FromSeconds(0);

    ProcessServiceTypeDisabled(L"SP1", 1); // msg sn: 1
    Drain();                               // msg sn: 2

    ValidateDisabledMessage(L"SP1", 2);
    ValidateNoEnabledMessage();

    ResetAll();

    // The Enabled update should not increment the seq num on enqueue and
    // should not request work (so the seq num should not increment).
    ProcessServiceTypeEnabled(L"SP2", 2);  // msg sn: 2
    Drain();                               // msg sn: 2

    ValidateNoDisabledMessage();
    ValidateNoEnabledMessage();

    ProcessDisabledReply(2);

    RequestAndDrain();                     // msg sn: 3

    ValidateEnabledMessage(L"SP2", 3);
    ValidateNoDisabledMessage();
}

static const boost::ut::suite<"StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_MessageIsSent_Disabled"_test = [] { Cases().ServiceTypeUpdate_MessageIsSent_Disabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_MessageIsSent_Enabled"_test = [] { Cases().ServiceTypeUpdate_MessageIsSent_Enabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_EnabledMessageNotSent_Disabled"_test = [] { Cases().ServiceTypeUpdate_EnabledMessageNotSent_Disabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_DisabledMessageNotSent_Enabled"_test = [] { Cases().ServiceTypeUpdate_DisabledMessageNotSent_Enabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_HigherSequenceNumEnable_Disabled"_test = [] { Cases().ServiceTypeUpdate_HigherSequenceNumEnable_Disabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_HigherSequenceNumDisable_Enabled"_test = [] { Cases().ServiceTypeUpdate_HigherSequenceNumDisable_Enabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_LowerSequenceNumEnable_Disabled"_test = [] { Cases().ServiceTypeUpdate_LowerSequenceNumEnable_Disabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_LowerSequenceNumDisable_Enabled"_test = [] { Cases().ServiceTypeUpdate_LowerSequenceNumDisable_Enabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_RetriesMessage_Disabled"_test = [] { Cases().ServiceTypeUpdate_RetriesMessage_Disabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_RetriesMessage_Enabled"_test = [] { Cases().ServiceTypeUpdate_RetriesMessage_Enabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_ClearsPendingAfterReply_Disabled"_test = [] { Cases().ServiceTypeUpdate_ClearsPendingAfterReply_Disabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_ClearsPendingAfterReply_Enabled"_test = [] { Cases().ServiceTypeUpdate_ClearsPendingAfterReply_Enabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_LowerSequenceNumberReplyIgnored_Disabled"_test = [] { Cases().ServiceTypeUpdate_LowerSequenceNumberReplyIgnored_Disabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_LowerSequenceNumberReplyIgnored_Enabled"_test = [] { Cases().ServiceTypeUpdate_LowerSequenceNumberReplyIgnored_Enabled(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_MessageShortCircuit_SendsOnlyDisabledMessageFirst"_test = [] { Cases().ServiceTypeUpdate_MessageShortCircuit_SendsOnlyDisabledMessageFirst(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_MessageShortCircuit_SendsOnlyDisabledMessageFirst2"_test = [] { Cases().ServiceTypeUpdate_MessageShortCircuit_SendsOnlyDisabledMessageFirst2(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_MessageShortCircuit_SendsEnabledAfterDisabledCleared"_test = [] { Cases().ServiceTypeUpdate_MessageShortCircuit_SendsEnabledAfterDisabledCleared(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_MessageShortCircuit_SendsDisabledAfterEnabledUpdate"_test = [] { Cases().ServiceTypeUpdate_MessageShortCircuit_SendsDisabledAfterEnabledUpdate(); };
    "StateMachine/TestStateMachine_ServiceTypeEnabledDisabledSuite/ServiceTypeUpdate_MessageShortCircuit_DoesNotIncrementWhenUnnecessary"_test = [] { Cases().ServiceTypeUpdate_MessageShortCircuit_DoesNotIncrementWhenUnnecessary(); };
};
}

}
