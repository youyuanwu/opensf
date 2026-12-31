// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ScenarioTypes.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Federation;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateItemHelper;

class TestStateMachine_ServiceTypeNotification
{
protected:
    TestStateMachine_ServiceTypeNotification() { expect(TestSetup()) << fatal; }
    bool TestSetup(); ;
    ~TestStateMachine_ServiceTypeNotification() { expect(TestCleanup()) << fatal; }
    bool TestCleanup(); ;

    void SetFSRSuccess(std::wstring const & shortName);
    void SetFSRRetryable(std::wstring const & shortName);
    
    void PerformAddPrimary(std::wstring const & shortName);
    
    void PerformAddPrimaryWithFSRSuccess(std::wstring const & shortName);
    void PerformAddPrimaryWithFSRRetryable(std::wstring const & shortName);

    void PerformRemove(std::wstring const & shortName);

    void ValidateMessage(std::wstring const & shortName1);
    void ValidateMessage(std::wstring const & shortName1, std::wstring const & shortName2);
    void ValidateNoMessage();

    void ProcessReply(std::wstring const & shortName);

    void RequestRetry();

    Infrastructure::BackgroundWorkManagerWithRetry & GetBGMR()
    {
        return GetScenarioTest().RA.HostingAdapterObj.BGMR;
    }

    ScenarioTest & GetScenarioTest()
    {
        return holder_->ScenarioTestObj;
    }

    ScenarioTestHolderUPtr holder_;
};

bool TestStateMachine_ServiceTypeNotification::TestSetup()
{
    holder_ = ScenarioTestHolder::Create(); 

    auto context = Default::GetInstance().SP1_FTContext;
    context.FUID = FailoverUnitId();
    context.CUID = ConsistencyUnitId();
    context.ShortName = L"SP11";

    GetScenarioTest().AddFTContext(L"SP11", context);

    auto & config = holder_->ScenarioTestObj.UTContext.Config;
    config.PerServiceTypeMinimumIntervalBetweenMessageToFM = TimeSpan::Zero;
    config.PerNodeMinimumIntervalBetweenServiceTypeMessageToFM = TimeSpan::Zero;

    return true;
}

bool TestStateMachine_ServiceTypeNotification::TestCleanup()
{
    holder_.reset();
    return true;
}

void TestStateMachine_ServiceTypeNotification::PerformAddPrimaryWithFSRSuccess(std::wstring const & shortName)
{
    SetFSRSuccess(shortName);
    PerformAddPrimary(shortName);
}

void TestStateMachine_ServiceTypeNotification::PerformAddPrimaryWithFSRRetryable(std::wstring const & shortName)
{
    SetFSRRetryable(shortName);
    PerformAddPrimary(shortName);
}

void TestStateMachine_ServiceTypeNotification::PerformAddPrimary(std::wstring const & shortName)
{
    auto & test = holder_->ScenarioTestObj;
    test.ProcessFMMessageAndDrain<MessageType::AddPrimary>(shortName, L"311/422 [P/P IB U 1:1]");
}

void TestStateMachine_ServiceTypeNotification::RequestRetry()
{
    auto & test = holder_->ScenarioTestObj;
    GetBGMR().Request(L"a");
    test.DrainJobQueues();
}

void TestStateMachine_ServiceTypeNotification::PerformRemove(std::wstring const & shortName)
{
    GetScenarioTest().ProcessFMMessageAndDrain<MessageType::DeleteReplica>(shortName, L"000/422 [N/P RD U 1:1]");
    GetScenarioTest().ProcessRAPMessageAndDrain<MessageType::ReplicaCloseReply>(shortName, L"000/422 [N/N RD U 1:1] Success D");
}

void TestStateMachine_ServiceTypeNotification::SetFSRSuccess(std::wstring const & shortName)
{
    GetScenarioTest().SetFindServiceTypeRegistrationSuccess(shortName);
}

void TestStateMachine_ServiceTypeNotification::SetFSRRetryable(std::wstring const & shortName)
{
    GetScenarioTest().SetFindServiceTypeRegistrationState(shortName, FindServiceTypeRegistrationError::CategoryName::RetryableErrorForOpenAndReopenAndDrop);
}

void TestStateMachine_ServiceTypeNotification::ValidateNoMessage()
{
    GetScenarioTest().ValidateNoFMMessagesOfType<MessageType::ServiceTypeNotification>();
}

void TestStateMachine_ServiceTypeNotification::ValidateMessage(std::wstring const & shortName1)
{
    ValidateMessage(shortName1, L"");
}

void TestStateMachine_ServiceTypeNotification::ProcessReply(std::wstring const & shortName)
{
    GetScenarioTest().ProcessFMMessageAndDrain<MessageType::ServiceTypeNotificationReply>(wformatString("[{0}]", shortName));
}

void TestStateMachine_ServiceTypeNotification::ValidateMessage(std::wstring const & shortName1, std::wstring const & shortName2)
{
    std::wstring body;
    if (shortName2.empty())
    {
        body = wformatString("[{0}]", shortName1);
    }
    else
    {
        body = wformatString("[{0}] [{1}]", shortName1, shortName2);
    }

    GetScenarioTest().ValidateFMMessage<MessageType::ServiceTypeNotification>(body);
}

namespace StateMachine
{

namespace TestStateMachine_ServiceTypeNotificationSuite
{
struct Cases : TestStateMachine_ServiceTypeNotification
{
    void AddServiceType_MessageIsSent();
    void AddServiceType_MessageIsNotSent();
    void RemoveServiceType_ContinuesToRetryExistingItems();
    void RemoveServiceType_CleansUpTheEntity();
    void RemoveServiceType_ReplyIsReceived();
    void RemoveServiceType_DoesNotRemoveTheEntityIfNotRequested();
    void Retry_MessageIsRetried();
    void Retry_MultiplePendingItems();
    void Reply_RetryIsStoppedIfAllEntitesAreUpdated();
    void Reply_RetryHandlesDeletedEntities();
    void Reply_RetryContinuesIfSomeEntriesAreMissing();
    void Retry_MessageRespectsEntityCountAndRetryPolicy();
    void FMIsSkipped();
};

void Cases::AddServiceType_MessageIsSent()
{
    PerformAddPrimaryWithFSRSuccess(L"SP1");

    ValidateMessage(L"SP1");
}

void Cases::AddServiceType_MessageIsNotSent()
{
    // SP2 is pending. SP1 is complete. SP1 gets another retry. No message should be sent
    PerformAddPrimaryWithFSRSuccess(L"SP2");
    PerformAddPrimaryWithFSRSuccess(L"SP1");
    ProcessReply(L"SP1");

    GetScenarioTest().ResetAll();
    PerformAddPrimaryWithFSRSuccess(L"SP11");
    ValidateNoMessage();
}

void Cases::RemoveServiceType_ContinuesToRetryExistingItems()
{
    PerformAddPrimaryWithFSRSuccess(L"SP1");
    PerformAddPrimaryWithFSRSuccess(L"SP2");

    PerformRemove(L"SP1");
    GetScenarioTest().ResetAll();

    RequestRetry();
    ValidateMessage(L"SP2");
}

void Cases::RemoveServiceType_CleansUpTheEntity()
{
    PerformAddPrimaryWithFSRSuccess(L"SP1");
    PerformRemove(L"SP1");

    PerformAddPrimaryWithFSRSuccess(L"SP1");
    ValidateMessage(L"SP1");
}

void Cases::RemoveServiceType_ReplyIsReceived()
{
    PerformAddPrimaryWithFSRSuccess(L"SP1");
    PerformRemove(L"SP1");

    ProcessReply(L"SP1");
    GetScenarioTest().ResetAll();

    RequestRetry();
    ValidateNoMessage();
}

void Cases::RemoveServiceType_DoesNotRemoveTheEntityIfNotRequested()
{
    PerformAddPrimaryWithFSRSuccess(L"SP1");
    PerformAddPrimaryWithFSRSuccess(L"SP11");

    PerformRemove(L"SP11");

    GetScenarioTest().ResetAll();
    RequestRetry();
    ValidateMessage(L"SP1");
}

void Cases::Retry_MessageIsRetried()
{
    auto & test = holder_->ScenarioTestObj;
    PerformAddPrimaryWithFSRSuccess(L"SP1");

    test.ResetAll();

    RequestRetry();
    ValidateMessage(L"SP1");
}

void Cases::Retry_MultiplePendingItems()
{
    auto & test = holder_->ScenarioTestObj;

    PerformAddPrimaryWithFSRRetryable(L"SP1");
    PerformAddPrimaryWithFSRRetryable(L"SP2");

    test.ProcessServiceTypeRegisteredAndDrain(L"SP1");
    test.ProcessServiceTypeRegisteredAndDrain(L"SP2");

    test.ResetAll();

    RequestRetry();
    ValidateMessage(L"SP1", L"SP2");
}

void Cases::Reply_RetryIsStoppedIfAllEntitesAreUpdated()
{
    auto & test = holder_->ScenarioTestObj;

    PerformAddPrimaryWithFSRSuccess(L"SP1");

    test.ResetAll();
    ProcessReply(L"SP1");

    RequestRetry();

    ValidateNoMessage();
    Verify::IsTrue(!GetBGMR().RetryTimerObj.IsSet, L"BGMR must no longer be retry");
}

void Cases::Reply_RetryHandlesDeletedEntities()
{

    ProcessReply(L"SP1");

    RequestRetry();

    ValidateNoMessage();
    Verify::IsTrue(!GetBGMR().RetryTimerObj.IsSet, L"BGMR must no longer be retry");
}

void Cases::Reply_RetryContinuesIfSomeEntriesAreMissing()
{
    auto & test = holder_->ScenarioTestObj;

    PerformAddPrimaryWithFSRSuccess(L"SP1");
    PerformAddPrimaryWithFSRSuccess(L"SP2");

    ProcessReply(L"SP1");

    test.ResetAll();
    RequestRetry();
    ValidateMessage(L"SP2");
}

void Cases::Retry_MessageRespectsEntityCountAndRetryPolicy()
{
    auto & test = holder_->ScenarioTestObj;

    auto & config = test.UTContext.Config;
    config.MaxNumberOfServiceTypeInMessageToFM = 0;
    config.PerServiceTypeMinimumIntervalBetweenMessageToFM = TimeSpan::FromMinutes(1);

    PerformAddPrimaryWithFSRSuccess(L"SP1");
    PerformAddPrimaryWithFSRSuccess(L"SP2");

    test.ResetAll();
    config.MaxNumberOfServiceTypeInMessageToFM = 1;

    RequestRetry();
    ValidateMessage(L"SP1");

    test.ResetAll();
    RequestRetry();
    ValidateMessage(L"SP2");
}

void Cases::FMIsSkipped()
{
    auto & test = holder_->ScenarioTestObj;
    PerformAddPrimaryWithFSRSuccess(L"FM");

    test.ValidateNoFMMessagesOfType<MessageType::ServiceTypeNotification>();

    PerformRemove(L"FM");
    test.ValidateNoFMMessagesOfType<MessageType::ServiceTypeNotification>();
}

static const boost::ut::suite<"StateMachine/TestStateMachine_ServiceTypeNotificationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/AddServiceType_MessageIsSent"_test = [] { Cases().AddServiceType_MessageIsSent(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/AddServiceType_MessageIsNotSent"_test = [] { Cases().AddServiceType_MessageIsNotSent(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/RemoveServiceType_ContinuesToRetryExistingItems"_test = [] { Cases().RemoveServiceType_ContinuesToRetryExistingItems(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/RemoveServiceType_CleansUpTheEntity"_test = [] { Cases().RemoveServiceType_CleansUpTheEntity(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/RemoveServiceType_ReplyIsReceived"_test = [] { Cases().RemoveServiceType_ReplyIsReceived(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/RemoveServiceType_DoesNotRemoveTheEntityIfNotRequested"_test = [] { Cases().RemoveServiceType_DoesNotRemoveTheEntityIfNotRequested(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/Retry_MessageIsRetried"_test = [] { Cases().Retry_MessageIsRetried(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/Retry_MultiplePendingItems"_test = [] { Cases().Retry_MultiplePendingItems(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/Reply_RetryIsStoppedIfAllEntitesAreUpdated"_test = [] { Cases().Reply_RetryIsStoppedIfAllEntitesAreUpdated(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/Reply_RetryHandlesDeletedEntities"_test = [] { Cases().Reply_RetryHandlesDeletedEntities(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/Reply_RetryContinuesIfSomeEntriesAreMissing"_test = [] { Cases().Reply_RetryContinuesIfSomeEntriesAreMissing(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/Retry_MessageRespectsEntityCountAndRetryPolicy"_test = [] { Cases().Retry_MessageRespectsEntityCountAndRetryPolicy(); };
    "StateMachine/TestStateMachine_ServiceTypeNotificationSuite/FMIsSkipped"_test = [] { Cases().FMIsSkipped(); };
};
}

}
