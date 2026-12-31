// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Node.ServiceTypeUpdateTypes.h"
#include <cstdint>

import std;
import boost.ut;
import opensf.common.strings;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Reliability::ReconfigurationAgentComponent::Node;
using namespace ServiceModel;
using namespace Common;

class TestServiceTypeUpdatePendingLists
{
protected:
    typedef ServiceTypeUpdateKind::Enum Kind;
    typedef ServiceTypeUpdatePendingLists::ProcessReplyResult ProcessReplyResult;
    typedef ServiceTypeUpdatePendingLists::MessageDescription MessageDescription;

    TestServiceTypeUpdatePendingLists() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestServiceTypeUpdatePendingLists() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    bool TryUpdateLists(
        ServiceTypeUpdateKind::Enum updateEvent,
        ServiceTypeIdentifier& serviceTypeId);

    void UpdateSequence(std::wstring events);

    ServiceTypeUpdatePendingLists::ProcessReplyResult TryProcessReply(
        ServiceTypeUpdateKind::Enum updateEvent,
        std::uint64_t sequenceNumber);

    bool TryGetMessage(/* [out] */ MessageDescription & updateEvent);

    void TestServiceTypeUpdatePendingLists::VerifyNextMessage(
        bool expectedHasNext,
        ServiceTypeUpdateKind::Enum updateEvent,
        std::size_t pendingItemsCount,
        std::uint64_t sequenceNumber);
    void VerifyNoNextMessage();

    void VerifyHasPendingUpdates(bool expected) const;

    std::unique_ptr<ServiceTypeUpdatePendingLists> pendingLists_;

    ServiceTypeIdentifier SP1;
    ServiceTypeIdentifier SL1;
    ServiceTypeIdentifier SV1;
    std::map<ServiceTypeIdentifier, PartitionId> FUIDs;
};

bool TestServiceTypeUpdatePendingLists::TestSetup()
{
    ServicePackageIdentifier package(ApplicationIdentifier(L"AppType", 0), L"SP1");
    SP1 = ServiceTypeIdentifier(package, L"SP1_ST");
    SL1 = ServiceTypeIdentifier(package, L"SL1_ST");
    SV1 = ServiceTypeIdentifier(package, L"SV1_ST");
    FUIDs.try_emplace(SP1);
    FUIDs.try_emplace(SL1);
    FUIDs.try_emplace(SV1);

    // Initialize
    pendingLists_ = std::make_unique<ServiceTypeUpdatePendingLists>();

    return true;
}

bool TestServiceTypeUpdatePendingLists::TryUpdateLists(
    ServiceTypeUpdateKind::Enum updateEvent,
    ServiceTypeIdentifier & serviceTypeId)
{
    if (updateEvent == Kind::PartitionDisabled || updateEvent == Kind::PartitionEnabled)
    {
        return pendingLists_->TryUpdatePartitionLists(updateEvent, FUIDs[serviceTypeId]);
    }

    return pendingLists_->TryUpdateServiceTypeLists(updateEvent, serviceTypeId);
}

void TestServiceTypeUpdatePendingLists::UpdateSequence(std::wstring events)
{
    // Usage:    Takes a string consisting of tokens separated by spaces.
    //           Tokens should be in the format [Action][ServiceType], 
    //           where Action can be E (Enabled), D (Disabled),
    //           PD (Partition Disabled), or PE (Partition Enabled)
    //           and ServiceType can be 1, 2, or 3, where each corresponds
    //           to a different ServiceType.
    //
    // Example:  UpdateSequence("E1 D2 D1 PD3")
    std::vector<std::wstring> tokens;
    std::wstring delimiter(L" ");
    StringUtility::SplitOnString(events, tokens, delimiter);

    for (auto it = tokens.cbegin(); it != tokens.cend(); it++)
    {
        auto const& token = *it;

        auto const& serviceTypeId = token.back();
        ServiceTypeIdentifier serviceType;
        switch (serviceTypeId)
        {
        case L'1':
            serviceType = SP1;
            break;
        case L'2':
            serviceType = SL1;
            break;
        case L'3':
            serviceType = SV1;
            break;
        default:
            Assert::TestAssert("Invalid update sequence service type id");
            break;
        }

        auto const& action = token.front();
        auto const& actionPart = token.at(1);
        switch (action)
        {
        case L'D':
            TryUpdateLists(Kind::Disabled, serviceType);
            break;
        case L'E':
            TryUpdateLists(Kind::Enabled, serviceType);
            break;
        case L'P':
            switch (actionPart)
            {
            case L'D':
                TryUpdateLists(Kind::PartitionDisabled, serviceType);
                break;
            case L'E':
                TryUpdateLists(Kind::PartitionEnabled, serviceType);
                break;
            default:
                Assert::TestAssert("Invalid update sequence partition action");
                break;
            }
            break;
        default:
            Assert::TestAssert("Invalid update sequence action");
            break;
        }
    }
}

ServiceTypeUpdatePendingLists::ProcessReplyResult TestServiceTypeUpdatePendingLists::TryProcessReply(
    ServiceTypeUpdateKind::Enum updateEvent,
    std::uint64_t sequenceNumber)
{
    return pendingLists_->TryProcessReply(updateEvent, sequenceNumber);
}

bool TestServiceTypeUpdatePendingLists::TryGetMessage(/* [out] */ MessageDescription & updateEvent)
{
    return pendingLists_->TryGetMessage(updateEvent);
}

void TestServiceTypeUpdatePendingLists::VerifyNextMessage(
    bool expectedHasNext,
    ServiceTypeUpdateKind::Enum updateEvent,
    std::size_t pendingItemsCount,
    std::uint64_t sequenceNumber)
{
    MessageDescription description;
    bool hasNext = TryGetMessage(description);

    expect(expectedHasNext == hasNext) << fatal;
    expect(updateEvent == description.UpdateEvent) << fatal;
    expect(sequenceNumber == description.SequenceNumber) << fatal;

    if (description.UpdateEvent == Kind::Disabled ||
        description.UpdateEvent == Kind::Enabled)
    {
        expect(pendingItemsCount == description.ServiceTypes.size()) << fatal;
    }
    else if (description.UpdateEvent == Kind::PartitionDisabled ||
             description.UpdateEvent == Kind::PartitionEnabled)
    {
        expect(pendingItemsCount == description.Partitions.size()) << fatal;
    }
}

void TestServiceTypeUpdatePendingLists::VerifyNoNextMessage()
{
    MessageDescription description;
    bool hasNext = TryGetMessage(description);
    expect(false == hasNext) << fatal;
}

void TestServiceTypeUpdatePendingLists::VerifyHasPendingUpdates(bool expected) const
{
    bool hasPending = pendingLists_->HasPendingUpdates();
    expect(expected == hasPending) << fatal;
}

bool TestServiceTypeUpdatePendingLists::TestCleanup()
{
    pendingLists_.reset();
    return true;
}

namespace Unit
{

namespace TestServiceTypeUpdatePendingListsSuite
{
struct Cases : TestServiceTypeUpdatePendingLists
{
    void TryUpdate_ShouldSend_ServiceType_Disabled();
    void TryUpdate_ShouldSend_ServiceType_Enabled();
    void TryUpdate_ShouldSend_Partition_Disabled();
    void TryUpdate_ShouldSend_Partition_Enabled();
    void TryUpdate_ShouldSend_ServiceType_DisabledEnabled();
    void TryUpdate_ShouldSend_ServiceType_EnabledDisabled();
    void TryUpdate_ShouldSend_Partition_DisabledEnabled();
    void TryUpdate_ShouldSend_Partition_EnabledDisabled();
    void TryUpdate_ShouldSend_ServiceType_DisabledDisabled();
    void TryUpdate_ShouldSend_ServiceType_EnabledEnabled();
    void TryUpdate_ShouldSend_Partition_DisabledDisabled();
    void TryUpdate_ShouldSend_Partition_EnabledEnabled();
    void HasPending_ServiceType_Disabled();
    void HasPending_ServiceType_Enabled();
    void HasPending_Partition_Disabled();
    void HasPending_Partition_Enabled();
    void HasPending_ServiceType_DisabledEnabled();
    void HasPending_ServiceType_EnabledDisabled();
    void HasPending_Partition_DisabledEnabled();
    void HasPending_Partition_EnabledDisabled();
    void ProcessReply_ServiceType_Disabled_EqualSeqNum();
    void ProcessReply_ServiceType_Enabled_EqualSeqNum();
    void ProcessReply_Partition_Disabled_EqualSeqNum();
    void ProcessReply_ServiceType_Disabled_HigherSeqNum();
    void ProcessReply_ServiceType_Enabled_HigherSeqNum();
    void ProcessReply_Partition_Disabled_HigherSeqNum();
    void ProcessReply_ServiceType_Disabled_LowerSeqNum();
    void ProcessReply_ServiceType_Enabled_LowerSeqNum();
    void ProcessReply_Partition_Disabled_LowerSeqNum();
    void ProcessReply_ServiceType_Disabled_HasOtherPending();
    void ProcessReply_ServiceType_Enabled_HasOtherPending();
    void ProcessReply_Partition_Disabled_HasOtherPending();
    void GetMessage_HasNext_NoUpdates();
    void GetMessage_HasNext_ServiceType_Disabled();
    void GetMessage_HasNext_ServiceType_Enabled();
    void GetMessage_HasNext_Partition_Disabled();
    void GetMessage_HasNext_Partition_Enabled();
    void GetMessage_HasNext_ServiceType_DisabledEnabled();
    void GetMessage_HasNext_ServiceType_EnabledDisabled();
    void GetMessage_HasNext_Partition_DisabledEnabled();
    void GetMessage_HasNext_Partition_EnabledDisabled();
    void GetMessage_Order_D1E2();
    void GetMessage_Order_D1PD2();
    void GetMessage_Order_E1D2();
    void GetMessage_Order_E1PD2();
    void GetMessage_Order_PD1D2();
    void GetMessage_Order_PD1E2();
    void GetMessage_Replies_D1E2();
    void GetMessage_Replies_E1D2();
    void GetMessage_Replies_D1E2PD3();
    void GetMessage_Replies_PD1E2D3();
};

/*
    Tests for TryUpdateLists shouldSend return value
*/

void Cases::TryUpdate_ShouldSend_ServiceType_Disabled()
{
    bool shouldSend = TryUpdateLists(Kind::Disabled, SP1);
    expect(shouldSend) << fatal;
}

void Cases::TryUpdate_ShouldSend_ServiceType_Enabled()
{
    bool shouldSend = TryUpdateLists(Kind::Enabled, SP1);
    expect(shouldSend) << fatal;
}

void Cases::TryUpdate_ShouldSend_Partition_Disabled()
{
    bool shouldSend = TryUpdateLists(Kind::PartitionDisabled, SP1);
    expect(shouldSend) << fatal;
}

void Cases::TryUpdate_ShouldSend_Partition_Enabled()
{
    bool shouldSend = TryUpdateLists(Kind::PartitionEnabled, SP1);
    expect(!(shouldSend)) << fatal;
}

void Cases::TryUpdate_ShouldSend_ServiceType_DisabledEnabled()
{
    TryUpdateLists(Kind::Disabled, SP1);
    bool shouldSend = TryUpdateLists(Kind::Enabled, SP1);
    expect(shouldSend) << fatal;
}

void Cases::TryUpdate_ShouldSend_ServiceType_EnabledDisabled()
{
    TryUpdateLists(Kind::Enabled, SP1);
    bool shouldSend = TryUpdateLists(Kind::Disabled, SP1);
    expect(shouldSend) << fatal;
}

void Cases::TryUpdate_ShouldSend_Partition_DisabledEnabled()
{
    TryUpdateLists(Kind::PartitionDisabled, SP1);
    bool shouldSend = TryUpdateLists(Kind::PartitionEnabled, SP1);
    expect(shouldSend) << fatal;
}

void Cases::TryUpdate_ShouldSend_Partition_EnabledDisabled()
{
    TryUpdateLists(Kind::PartitionEnabled, SP1);
    bool shouldSend = TryUpdateLists(Kind::PartitionDisabled, SP1);
    expect(shouldSend) << fatal;
}

void Cases::TryUpdate_ShouldSend_ServiceType_DisabledDisabled()
{
    TryUpdateLists(Kind::Disabled, SP1);
    bool shouldSend = TryUpdateLists(Kind::Disabled, SP1);
    expect(!(shouldSend)) << fatal;
}

void Cases::TryUpdate_ShouldSend_ServiceType_EnabledEnabled()
{
    TryUpdateLists(Kind::Enabled, SP1);
    bool shouldSend = TryUpdateLists(Kind::Enabled, SP1);
    expect(!(shouldSend)) << fatal;
}

void Cases::TryUpdate_ShouldSend_Partition_DisabledDisabled()
{
    TryUpdateLists(Kind::PartitionDisabled, SP1);
    bool shouldSend = TryUpdateLists(Kind::PartitionDisabled, SP1);
    expect(!(shouldSend)) << fatal;
}

void Cases::TryUpdate_ShouldSend_Partition_EnabledEnabled()
{
    TryUpdateLists(Kind::PartitionEnabled, SP1);
    bool shouldSend = TryUpdateLists(Kind::PartitionEnabled, SP1);
    expect(!(shouldSend)) << fatal;
}

/*
    Tests for HasPending
*/

void Cases::HasPending_ServiceType_Disabled()
{
    TryUpdateLists(Kind::Disabled, SP1);

    VerifyHasPendingUpdates(true);
}

void Cases::HasPending_ServiceType_Enabled()
{
    TryUpdateLists(Kind::Enabled, SP1);

    VerifyHasPendingUpdates(true);
}

void Cases::HasPending_Partition_Disabled()
{
    TryUpdateLists(Kind::PartitionDisabled, SP1);

    VerifyHasPendingUpdates(true);
}

void Cases::HasPending_Partition_Enabled()
{
    TryUpdateLists(Kind::PartitionEnabled, SP1);

    VerifyHasPendingUpdates(false);
}

void Cases::HasPending_ServiceType_DisabledEnabled()
{
    TryUpdateLists(Kind::Disabled, SP1);
    TryUpdateLists(Kind::Enabled, SP1);

    VerifyHasPendingUpdates(true);
}

void Cases::HasPending_ServiceType_EnabledDisabled()
{
    TryUpdateLists(Kind::Enabled, SP1);
    TryUpdateLists(Kind::Disabled, SP1);

    VerifyHasPendingUpdates(true);
}

void Cases::HasPending_Partition_DisabledEnabled()
{
    TryUpdateLists(Kind::PartitionDisabled, SP1);
    TryUpdateLists(Kind::PartitionEnabled, SP1);

    VerifyHasPendingUpdates(true);
}

void Cases::HasPending_Partition_EnabledDisabled()
{
    TryUpdateLists(Kind::PartitionEnabled, SP1);
    TryUpdateLists(Kind::PartitionDisabled, SP1);

    VerifyHasPendingUpdates(true);
}

/*
    Tests for ProcessReply result
*/

void Cases::ProcessReply_ServiceType_Disabled_EqualSeqNum()
{
    TryUpdateLists(Kind::Disabled, SP1); // msg sn: 1

    auto res = TryProcessReply(Kind::Disabled, 1);
    expect(res == ProcessReplyResult::NoPending) << fatal;
}

void Cases::ProcessReply_ServiceType_Enabled_EqualSeqNum()
{
    TryUpdateLists(Kind::Enabled, SP1); // msg sn: 1

    auto res = TryProcessReply(Kind::Enabled, 1);
    expect(res == ProcessReplyResult::NoPending) << fatal;
}

void Cases::ProcessReply_Partition_Disabled_EqualSeqNum()
{
    TryUpdateLists(Kind::PartitionDisabled, SP1); // msg sn: 1

    auto res = TryProcessReply(Kind::PartitionDisabled, 1);
    expect(res == ProcessReplyResult::NoPending) << fatal;
}

void Cases::ProcessReply_ServiceType_Disabled_HigherSeqNum()
{
    TryUpdateLists(Kind::Disabled, SP1); // msg sn: 1

    auto res = TryProcessReply(Kind::Disabled, 10);
    expect(res == ProcessReplyResult::Stale) << fatal;
}

void Cases::ProcessReply_ServiceType_Enabled_HigherSeqNum()
{
    TryUpdateLists(Kind::Enabled, SP1); // msg sn: 1

    auto res = TryProcessReply(Kind::Enabled, 10);
    expect(res == ProcessReplyResult::Stale) << fatal;
}

void Cases::ProcessReply_Partition_Disabled_HigherSeqNum()
{
    TryUpdateLists(Kind::PartitionDisabled, SP1); // msg sn: 1

    auto res = TryProcessReply(Kind::PartitionDisabled, 10);
    expect(res == ProcessReplyResult::Stale) << fatal;
}

void Cases::ProcessReply_ServiceType_Disabled_LowerSeqNum()
{
    TryUpdateLists(Kind::Disabled, SP1); // msg sn: 1

    auto res = TryProcessReply(Kind::Disabled, 0);
    expect(res == ProcessReplyResult::Stale) << fatal;
}

void Cases::ProcessReply_ServiceType_Enabled_LowerSeqNum()
{
    TryUpdateLists(Kind::Enabled, SP1); // msg sn: 1

    auto res = TryProcessReply(Kind::Enabled, 0);
    expect(res == ProcessReplyResult::Stale) << fatal;
}

void Cases::ProcessReply_Partition_Disabled_LowerSeqNum()
{
    TryUpdateLists(Kind::PartitionDisabled, SP1); // msg sn: 1

    auto res = TryProcessReply(Kind::PartitionDisabled, 0);
    expect(res == ProcessReplyResult::Stale) << fatal;
}

void Cases::ProcessReply_ServiceType_Disabled_HasOtherPending()
{
    TryUpdateLists(Kind::Disabled, SP1); // msg sn: 1
    TryUpdateLists(Kind::Enabled, SL1);  // msg sn: 1

    auto res = TryProcessReply(Kind::Disabled, 1);
    expect(res == ProcessReplyResult::HasPending) << fatal;
}

void Cases::ProcessReply_ServiceType_Enabled_HasOtherPending()
{
    TryUpdateLists(Kind::Enabled, SP1);  // msg sn: 1
    TryUpdateLists(Kind::Disabled, SL1); // msg sn: 2

    auto res = TryProcessReply(Kind::Enabled, 2);
    expect(res == ProcessReplyResult::HasPending) << fatal;
}

void Cases::ProcessReply_Partition_Disabled_HasOtherPending()
{
    TryUpdateLists(Kind::PartitionDisabled, SP1); // msg sn: 1
    TryUpdateLists(Kind::Disabled, SL1);          // msg sn: 2

    auto res = TryProcessReply(Kind::PartitionDisabled, 2);
    expect(res == ProcessReplyResult::HasPending) << fatal;
}

/*
    Test TryGetMessage has next
*/

void Cases::GetMessage_HasNext_NoUpdates()
{
    VerifyNoNextMessage();
}

void Cases::GetMessage_HasNext_ServiceType_Disabled()
{
    UpdateSequence(L"D1"); // msg sn: 1

    VerifyNextMessage(true, Kind::Disabled, 1, 2);
}

void Cases::GetMessage_HasNext_ServiceType_Enabled()
{
    UpdateSequence(L"E1"); // msg sn: 1

    VerifyNextMessage(true, Kind::Enabled, 1, 2);
}

void Cases::GetMessage_HasNext_Partition_Disabled()
{
    UpdateSequence(L"PD1"); // msg sn: 1

    VerifyNextMessage(true, Kind::PartitionDisabled, 1, 2);
}

void Cases::GetMessage_HasNext_Partition_Enabled()
{
    UpdateSequence(L"PE1"); // msg sn: 1

    VerifyNoNextMessage();
}

void Cases::GetMessage_HasNext_ServiceType_DisabledEnabled()
{
    UpdateSequence(L"D1 E1"); // msg sn: 2

    VerifyNextMessage(true, Kind::Enabled, 1, 3);
}

void Cases::GetMessage_HasNext_ServiceType_EnabledDisabled()
{
    UpdateSequence(L"E1 D1"); // msg sn: 2

    VerifyNextMessage(true, Kind::Disabled, 1, 3);
}

void Cases::GetMessage_HasNext_Partition_DisabledEnabled()
{
    UpdateSequence(L"PD1 PE1"); // msg sn: 2

    VerifyNextMessage(true, Kind::PartitionDisabled, 0, 3);
}

void Cases::GetMessage_HasNext_Partition_EnabledDisabled()
{
    UpdateSequence(L"PE1 PD1"); // msg sn: 1

    VerifyNextMessage(true, Kind::PartitionDisabled, 1, 2);
}

/*
    Test TryGetMessage next event kind and sequence number
*/

void Cases::GetMessage_Order_D1E2()
{
    UpdateSequence(L"D1 E2"); // msg sn: 1

    VerifyNextMessage(true, Kind::Disabled, 1, 2);
}

void Cases::GetMessage_Order_D1PD2()
{
    UpdateSequence(L"D1 PD2"); // msg sn: 1

    VerifyNextMessage(true, Kind::Disabled, 1, 2);
}

void Cases::GetMessage_Order_E1D2()
{
    UpdateSequence(L"E1 D2"); // msg sn: 2

    VerifyNextMessage(true, Kind::Disabled, 1, 3);
}

void Cases::GetMessage_Order_E1PD2()
{
    UpdateSequence(L"E1 PD2"); // msg sn: 1

    VerifyNextMessage(true, Kind::Enabled, 1, 2);
}

void Cases::GetMessage_Order_PD1D2()
{
    UpdateSequence(L"PD1 D2"); // msg sn: 2

    VerifyNextMessage(true, Kind::Disabled, 1, 3);
}

void Cases::GetMessage_Order_PD1E2()
{
    UpdateSequence(L"PD1 E2"); // msg sn: 2

    VerifyNextMessage(true, Kind::Enabled, 1, 3);
}

/*
    Test TryGetMessage with replies
*/

void Cases::GetMessage_Replies_D1E2()
{
    UpdateSequence(L"D1 E2");                     // msg sn: 1
    TryProcessReply(Kind::Disabled, 1);

    VerifyNextMessage(true, Kind::Enabled, 1, 2); // msg sn: 2

    TryProcessReply(Kind::Enabled, 2);
    VerifyNoNextMessage();
}

void Cases::GetMessage_Replies_E1D2()
{
    UpdateSequence(L"E1 D2");                     // msg sn: 2
    TryProcessReply(Kind::Disabled, 2);

    VerifyNextMessage(true, Kind::Enabled, 1, 3); // msg sn: 3

    TryProcessReply(Kind::Enabled, 3);
    VerifyNoNextMessage();
}

void Cases::GetMessage_Replies_D1E2PD3()
{
    UpdateSequence(L"D1 E2 PD3"); // msg sn: 1
    TryProcessReply(Kind::Disabled, 1);

    VerifyNextMessage(true, Kind::Enabled, 1, 2);           // msg sn: 2

    TryProcessReply(Kind::Enabled, 2);
    VerifyNextMessage(true, Kind::PartitionDisabled, 1, 3); // msg sn: 3

    TryProcessReply(Kind::PartitionDisabled, 3);
    VerifyNoNextMessage();
}

void Cases::GetMessage_Replies_PD1E2D3()
{
    UpdateSequence(L"PD1 E2 D3");                           // msg sn: 3
    TryProcessReply(Kind::Disabled, 3);

    VerifyNextMessage(true, Kind::Enabled, 1, 4);           // msg sn: 4

    TryProcessReply(Kind::Enabled, 4);
    VerifyNextMessage(true, Kind::PartitionDisabled, 1, 5); // msg sn: 5

    TryProcessReply(Kind::PartitionDisabled, 5);
    VerifyNoNextMessage();
}

static const boost::ut::suite<"Unit/TestServiceTypeUpdatePendingListsSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_ServiceType_Disabled"_test = [] { Cases().TryUpdate_ShouldSend_ServiceType_Disabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_ServiceType_Enabled"_test = [] { Cases().TryUpdate_ShouldSend_ServiceType_Enabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_Partition_Disabled"_test = [] { Cases().TryUpdate_ShouldSend_Partition_Disabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_Partition_Enabled"_test = [] { Cases().TryUpdate_ShouldSend_Partition_Enabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_ServiceType_DisabledEnabled"_test = [] { Cases().TryUpdate_ShouldSend_ServiceType_DisabledEnabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_ServiceType_EnabledDisabled"_test = [] { Cases().TryUpdate_ShouldSend_ServiceType_EnabledDisabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_Partition_DisabledEnabled"_test = [] { Cases().TryUpdate_ShouldSend_Partition_DisabledEnabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_Partition_EnabledDisabled"_test = [] { Cases().TryUpdate_ShouldSend_Partition_EnabledDisabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_ServiceType_DisabledDisabled"_test = [] { Cases().TryUpdate_ShouldSend_ServiceType_DisabledDisabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_ServiceType_EnabledEnabled"_test = [] { Cases().TryUpdate_ShouldSend_ServiceType_EnabledEnabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_Partition_DisabledDisabled"_test = [] { Cases().TryUpdate_ShouldSend_Partition_DisabledDisabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/TryUpdate_ShouldSend_Partition_EnabledEnabled"_test = [] { Cases().TryUpdate_ShouldSend_Partition_EnabledEnabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/HasPending_ServiceType_Disabled"_test = [] { Cases().HasPending_ServiceType_Disabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/HasPending_ServiceType_Enabled"_test = [] { Cases().HasPending_ServiceType_Enabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/HasPending_Partition_Disabled"_test = [] { Cases().HasPending_Partition_Disabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/HasPending_Partition_Enabled"_test = [] { Cases().HasPending_Partition_Enabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/HasPending_ServiceType_DisabledEnabled"_test = [] { Cases().HasPending_ServiceType_DisabledEnabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/HasPending_ServiceType_EnabledDisabled"_test = [] { Cases().HasPending_ServiceType_EnabledDisabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/HasPending_Partition_DisabledEnabled"_test = [] { Cases().HasPending_Partition_DisabledEnabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/HasPending_Partition_EnabledDisabled"_test = [] { Cases().HasPending_Partition_EnabledDisabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_ServiceType_Disabled_EqualSeqNum"_test = [] { Cases().ProcessReply_ServiceType_Disabled_EqualSeqNum(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_ServiceType_Enabled_EqualSeqNum"_test = [] { Cases().ProcessReply_ServiceType_Enabled_EqualSeqNum(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_Partition_Disabled_EqualSeqNum"_test = [] { Cases().ProcessReply_Partition_Disabled_EqualSeqNum(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_ServiceType_Disabled_HigherSeqNum"_test = [] { Cases().ProcessReply_ServiceType_Disabled_HigherSeqNum(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_ServiceType_Enabled_HigherSeqNum"_test = [] { Cases().ProcessReply_ServiceType_Enabled_HigherSeqNum(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_Partition_Disabled_HigherSeqNum"_test = [] { Cases().ProcessReply_Partition_Disabled_HigherSeqNum(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_ServiceType_Disabled_LowerSeqNum"_test = [] { Cases().ProcessReply_ServiceType_Disabled_LowerSeqNum(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_ServiceType_Enabled_LowerSeqNum"_test = [] { Cases().ProcessReply_ServiceType_Enabled_LowerSeqNum(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_Partition_Disabled_LowerSeqNum"_test = [] { Cases().ProcessReply_Partition_Disabled_LowerSeqNum(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_ServiceType_Disabled_HasOtherPending"_test = [] { Cases().ProcessReply_ServiceType_Disabled_HasOtherPending(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_ServiceType_Enabled_HasOtherPending"_test = [] { Cases().ProcessReply_ServiceType_Enabled_HasOtherPending(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/ProcessReply_Partition_Disabled_HasOtherPending"_test = [] { Cases().ProcessReply_Partition_Disabled_HasOtherPending(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_HasNext_NoUpdates"_test = [] { Cases().GetMessage_HasNext_NoUpdates(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_HasNext_ServiceType_Disabled"_test = [] { Cases().GetMessage_HasNext_ServiceType_Disabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_HasNext_ServiceType_Enabled"_test = [] { Cases().GetMessage_HasNext_ServiceType_Enabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_HasNext_Partition_Disabled"_test = [] { Cases().GetMessage_HasNext_Partition_Disabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_HasNext_Partition_Enabled"_test = [] { Cases().GetMessage_HasNext_Partition_Enabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_HasNext_ServiceType_DisabledEnabled"_test = [] { Cases().GetMessage_HasNext_ServiceType_DisabledEnabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_HasNext_ServiceType_EnabledDisabled"_test = [] { Cases().GetMessage_HasNext_ServiceType_EnabledDisabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_HasNext_Partition_DisabledEnabled"_test = [] { Cases().GetMessage_HasNext_Partition_DisabledEnabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_HasNext_Partition_EnabledDisabled"_test = [] { Cases().GetMessage_HasNext_Partition_EnabledDisabled(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Order_D1E2"_test = [] { Cases().GetMessage_Order_D1E2(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Order_D1PD2"_test = [] { Cases().GetMessage_Order_D1PD2(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Order_E1D2"_test = [] { Cases().GetMessage_Order_E1D2(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Order_E1PD2"_test = [] { Cases().GetMessage_Order_E1PD2(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Order_PD1D2"_test = [] { Cases().GetMessage_Order_PD1D2(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Order_PD1E2"_test = [] { Cases().GetMessage_Order_PD1E2(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Replies_D1E2"_test = [] { Cases().GetMessage_Replies_D1E2(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Replies_E1D2"_test = [] { Cases().GetMessage_Replies_E1D2(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Replies_D1E2PD3"_test = [] { Cases().GetMessage_Replies_D1E2PD3(); };
    "Unit/TestServiceTypeUpdatePendingListsSuite/GetMessage_Replies_PD1E2D3"_test = [] { Cases().GetMessage_Replies_PD1E2D3(); };
};
}

}
