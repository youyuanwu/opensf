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

class TestStateMachine_PartitionEnabledDisabled
{
protected:
    TestStateMachine_PartitionEnabledDisabled() { expect(TestSetup()) << fatal; }
    bool TestSetup(); ;
    ~TestStateMachine_PartitionEnabledDisabled() { expect(TestCleanup()) << fatal; }
    bool TestCleanup(); ;

    void PerformAddPrimary(std::wstring const & shortName) const;

    void ProcessPartitionEnabled(std::wstring const& shortName, std::uint64_t sequenceNumber) const;
    void ProcessPartitionDisabled(std::wstring const& shortName, std::uint64_t sequenceNumber) const;

    void ValidateNoPartitionMessage() const;
    void ValidateNoEnabledMessage() const;
    void ValidateNoDisabledMessage() const;

    void ValidateEmptyDisabledMessage(std::uint64_t sequenceNumber) const;
    void ValidatePartitionMesssage(std::wstring const& shortName, std::uint64_t sequenceNumber) const;
    void ValidatePartitionMesssage(std::vector<std::wstring> const& shortName, std::uint64_t sequenceNumber) const;
    void ValidateEnabledMessage(std::wstring const& shortName, std::uint64_t sequenceNumber) const;
    void ValidateDisabledMessage(std::wstring const& shortName, std::uint64_t sequenceNumber) const;

    void ProcessReply(std::uint64_t sequenceNumber) const;
    void ProcessEnabledReply(std::uint64_t sequenceNumber) const;
    void ProcessDisabledReply(std::uint64_t sequenceNumber) const;

    void ResetAll() const;
    void RequestWork() const;
    void Drain() const;
    void RequestAndDrain() const;

    Infrastructure::BackgroundWorkManagerWithRetry & GetBGMR() const
    {
        return GetScenarioTest().RA.ServiceTypeUpdateProcessorObj.MessageRetryWorkManager;
    }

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

bool TestStateMachine_PartitionEnabledDisabled::TestSetup()
{
    holder_ = ScenarioTestHolder::Create();

    GetConfig().PerServiceTypeMinimumIntervalBetweenMessageToFM = TimeSpan::FromMinutes(1);
    GetConfig().PerNodeMinimumIntervalBetweenServiceTypeMessageToFM = TimeSpan::FromMinutes(1);

    return true;
}

bool TestStateMachine_PartitionEnabledDisabled::TestCleanup()
{
    holder_.reset();
    return true;
}

void TestStateMachine_PartitionEnabledDisabled::PerformAddPrimary(std::wstring const & shortName) const
{
    auto & test = holder_->ScenarioTestObj;
    test.ProcessFMMessageAndDrain<MessageType::AddPrimary>(shortName, L"311/422 [P/P IB U 1:1]");
}

void TestStateMachine_PartitionEnabledDisabled::ProcessPartitionEnabled(std::wstring const & shortName, std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ProcessServiceTypeEnabled(
        shortName,
        sequenceNumber,
        ServiceModel::ServicePackageActivationMode::ExclusiveProcess);
}

void TestStateMachine_PartitionEnabledDisabled::ProcessPartitionDisabled(std::wstring const & shortName, std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ProcessServiceTypeDisabled(
        shortName,
        sequenceNumber,
        ServiceModel::ServicePackageActivationMode::ExclusiveProcess);
}

void TestStateMachine_PartitionEnabledDisabled::ValidateNoPartitionMessage() const
{
    GetScenarioTest().ValidateNoFMMessagesOfType<MessageType::PartitionNotification>();
}

void TestStateMachine_PartitionEnabledDisabled::ValidateEmptyDisabledMessage(std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ValidateFMMessage<MessageType::PartitionNotification>(wformatString("{0}", sequenceNumber));
}

void TestStateMachine_PartitionEnabledDisabled::ValidateNoEnabledMessage() const
{
    GetScenarioTest().ValidateNoFMMessagesOfType<MessageType::ServiceTypeEnabled>();
}

void TestStateMachine_PartitionEnabledDisabled::ValidateNoDisabledMessage() const
{
    GetScenarioTest().ValidateNoFMMessagesOfType<MessageType::ServiceTypeDisabled>();
}

void TestStateMachine_PartitionEnabledDisabled::ValidatePartitionMesssage(std::wstring const& shortName, std::uint64_t sequenceNumber) const
{
    std::vector<std::wstring> shortNames;
    shortNames.push_back(shortName);
    ValidatePartitionMesssage(shortNames, sequenceNumber);
}

void TestStateMachine_PartitionEnabledDisabled::ValidateEnabledMessage(std::wstring const & shortName, std::uint64_t sequenceNumber) const
{
    auto serviceTypeId = GetScenarioTest().GetSingleFTContext(shortName).STInfo.ServiceTypeId;

    auto body = wformatString(
        "[{0}] {1}",
        shortName,
        sequenceNumber);

    GetScenarioTest().ValidateFMMessage<MessageType::ServiceTypeEnabled>(body);
}

void TestStateMachine_PartitionEnabledDisabled::ValidateDisabledMessage(std::wstring const & shortName, std::uint64_t sequenceNumber) const
{
    auto serviceTypeId = GetScenarioTest().GetSingleFTContext(shortName).STInfo.ServiceTypeId;

    auto body = wformatString(
        "[{0}] {1}",
        shortName,
        sequenceNumber);

    GetScenarioTest().ValidateFMMessage<MessageType::ServiceTypeDisabled>(body);
}

void TestStateMachine_PartitionEnabledDisabled::ValidatePartitionMesssage(std::vector<std::wstring> const& shortNames, std::uint64_t sequenceNumber) const
{
    std::wstring partitionList;
    for (auto it = shortNames.begin(); it != shortNames.end(); ++it)
    {
        partitionList += GetScenarioTest().GetSingleFTContext(*it).FUID.Guid.ToString();

        if (it != shortNames.end())
        {
            partitionList += L" ";
        }
    }

    auto body = wformatString(
        "[{0}] {1}",
        partitionList,
        sequenceNumber);

     GetScenarioTest().ValidateFMMessage<MessageType::PartitionNotification>(body);
}

void TestStateMachine_PartitionEnabledDisabled::ProcessReply(std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ProcessFMMessageAndDrain<MessageType::PartitionNotificationReply>(wformatString("{0}", sequenceNumber));
}

void TestStateMachine_PartitionEnabledDisabled::ProcessEnabledReply(std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ProcessFMMessage<MessageType::ServiceTypeEnabledReply>(wformatString("{0}", sequenceNumber));
}

void TestStateMachine_PartitionEnabledDisabled::ProcessDisabledReply(std::uint64_t sequenceNumber) const
{
    GetScenarioTest().ProcessFMMessage<MessageType::ServiceTypeDisabledReply>(wformatString("{0}", sequenceNumber));
}

void TestStateMachine_PartitionEnabledDisabled::ResetAll() const
{
    GetScenarioTest().ResetAll();
}

void TestStateMachine_PartitionEnabledDisabled::RequestWork() const
{
    GetScenarioTest().StateItemHelpers.MessageRetryHelper.RequestWork();
}

void TestStateMachine_PartitionEnabledDisabled::Drain() const
{
    GetScenarioTest().DrainJobQueues();
}

void TestStateMachine_PartitionEnabledDisabled::RequestAndDrain() const
{
    RequestWork();
    Drain();
}

namespace StateMachine
{

namespace TestStateMachine_PartitionEnabledDisabledSuite
{
struct Cases : TestStateMachine_PartitionEnabledDisabled
{
    void PartitionEnabled_MessageIsSent();
    void PartitionDisabled_MessageIsSent();
    void PartitionEnabled_HigherSequenceNumDisable();
    void PartitionDisabled_HigherSequenceNumEnable();
    void PartitionEnabled_LowerSequenceNumDisable();
    void PartitionDisabled_LowerSequenceNumEnable();
    void PartitionDisabled_ReplyClearsPending();
    void PartitionDisabled_LowerSequenceNumReplyIgnored();
    void PartitionDisabled_RetriesMessage();
};

void Cases::PartitionEnabled_MessageIsSent()
{
    ProcessPartitionEnabled(L"SP1", 1); // msg sn: 1

    Drain();                            // msg sn: 2
    ValidateEnabledMessage(L"SP1", 2);
    ValidateNoDisabledMessage();
    ValidateNoPartitionMessage();
}

void Cases::PartitionDisabled_MessageIsSent()
{
    ProcessPartitionDisabled(L"SP1", 1); // msg sn: 1

    Drain();                             // msg sn: 2
    ValidateDisabledMessage(L"SP1", 2);
    ValidateNoEnabledMessage();
    ValidateNoPartitionMessage();
}

void Cases::PartitionEnabled_HigherSequenceNumDisable()
{
    ProcessPartitionEnabled(L"SP1", 1);  // msg sn: 1
    ProcessPartitionDisabled(L"SP1", 2); // msg sn: 2

    Drain();                             // msg sn: 3
    ValidateDisabledMessage(L"SP1", 3);
    ValidateNoEnabledMessage();
    ValidateNoPartitionMessage();
}

void Cases::PartitionDisabled_HigherSequenceNumEnable()
{
    ProcessPartitionDisabled(L"SP1", 1); // msg sn: 1
    ProcessPartitionEnabled(L"SP1", 2);  // msg sn: 2

    Drain();                             // msg sn: 3
    ValidateEnabledMessage(L"SP1", 3);
    ValidateNoDisabledMessage();
    ValidateNoPartitionMessage();
}

void Cases::PartitionEnabled_LowerSequenceNumDisable()
{
    ProcessPartitionEnabled(L"SP1", 2);  // msg sn: 1
    ProcessPartitionDisabled(L"SP1", 1); // msg sn: 1

    Drain();                             // msg sn: 2
    ValidateEnabledMessage(L"SP1", 2);
    ValidateNoDisabledMessage();
    ValidateNoPartitionMessage();
}

void Cases::PartitionDisabled_LowerSequenceNumEnable()
{
    ProcessPartitionDisabled(L"SP1", 2); // msg sn: 1
    ProcessPartitionEnabled(L"SP1", 1);  // msg sn: 1

    Drain();                             // msg sn: 2
    ValidateDisabledMessage(L"SP1", 2);
    ValidateNoEnabledMessage();
    ValidateNoPartitionMessage();
}

void Cases::PartitionDisabled_ReplyClearsPending()
{
    ProcessPartitionDisabled(L"SP1", 1); // msg sn: 1
    ProcessDisabledReply(1);

    RequestAndDrain();
    ValidateNoDisabledMessage();
    ValidateNoEnabledMessage();
    ValidateNoPartitionMessage();
}

void Cases::PartitionDisabled_LowerSequenceNumReplyIgnored()
{
    ProcessPartitionDisabled(L"SP1", 1); // msg sn: 1
    ProcessDisabledReply(0);

    RequestAndDrain();                   // msg sn: 2
    ValidateDisabledMessage(L"SP1", 2);
    ValidateNoEnabledMessage();
    ValidateNoPartitionMessage();
}

void Cases::PartitionDisabled_RetriesMessage()
{
    GetConfig().PerServiceTypeMinimumIntervalBetweenMessageToFM = TimeSpan::Zero;
    GetConfig().PerNodeMinimumIntervalBetweenServiceTypeMessageToFM = TimeSpan::Zero;

    ProcessPartitionDisabled(L"SP1", 1); // msg sn: 1
    Drain();                             // msg sn: 2
    
    ResetAll();
    RequestAndDrain();                   // msg sn: 3

    ValidateDisabledMessage(L"SP1", 3);
    ValidateNoEnabledMessage();
    ValidateNoPartitionMessage();
}

static const boost::ut::suite<"StateMachine/TestStateMachine_PartitionEnabledDisabledSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_PartitionEnabledDisabledSuite/PartitionEnabled_MessageIsSent"_test = [] { Cases().PartitionEnabled_MessageIsSent(); };
    "StateMachine/TestStateMachine_PartitionEnabledDisabledSuite/PartitionDisabled_MessageIsSent"_test = [] { Cases().PartitionDisabled_MessageIsSent(); };
    "StateMachine/TestStateMachine_PartitionEnabledDisabledSuite/PartitionEnabled_HigherSequenceNumDisable"_test = [] { Cases().PartitionEnabled_HigherSequenceNumDisable(); };
    "StateMachine/TestStateMachine_PartitionEnabledDisabledSuite/PartitionDisabled_HigherSequenceNumEnable"_test = [] { Cases().PartitionDisabled_HigherSequenceNumEnable(); };
    "StateMachine/TestStateMachine_PartitionEnabledDisabledSuite/PartitionEnabled_LowerSequenceNumDisable"_test = [] { Cases().PartitionEnabled_LowerSequenceNumDisable(); };
    "StateMachine/TestStateMachine_PartitionEnabledDisabledSuite/PartitionDisabled_LowerSequenceNumEnable"_test = [] { Cases().PartitionDisabled_LowerSequenceNumEnable(); };
    "StateMachine/TestStateMachine_PartitionEnabledDisabledSuite/PartitionDisabled_ReplyClearsPending"_test = [] { Cases().PartitionDisabled_ReplyClearsPending(); };
    "StateMachine/TestStateMachine_PartitionEnabledDisabledSuite/PartitionDisabled_LowerSequenceNumReplyIgnored"_test = [] { Cases().PartitionDisabled_LowerSequenceNumReplyIgnored(); };
    "StateMachine/TestStateMachine_PartitionEnabledDisabledSuite/PartitionDisabled_RetriesMessage"_test = [] { Cases().PartitionDisabled_RetriesMessage(); };
};
}

}
