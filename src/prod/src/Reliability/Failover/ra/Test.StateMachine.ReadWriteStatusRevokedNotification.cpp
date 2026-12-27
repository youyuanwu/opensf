// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <iostream>
#include "Common/FormatHandler.h"
#include "Common/ConfigEntry.h"
#include "Common/EnumTrace.h"
#include "FMMessageStage.h"

import boost.ut;
import opensf.common.tracing;
import opensf.failover.ra.scenarios;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace std;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

namespace
{
    const wstring FT = L"SP1";
}

class TestStateMachine_ReadWriteStatusRevokedNotification : public StateMachineTestBase
{
protected:
    void AddClosingFT()
    {
        Test.AddFT(FT, L"O None 000/000/411 1:1 CMHc [N/N/P RD U N F 1:1]");
    }

    void AddReadySecondaryFTWithConfiguration()
    {
        Test.AddFT(FT, L"O None 000/000/411 1:1 CM [N/N/S RD U N F 1:1] [N/N/P RD U N F 2:1]");
    }

    void ProcessMessage()
    {
        Test.ProcessRAPMessageAndDrain<MessageType::ReadWriteStatusRevokedNotification>(FT, L"000/411 [N/P RD U 1:1]");
    }

    void ValidateReply()
    {
        Test.ValidateRAPMessage<MessageType::ReadWriteStatusRevokedNotificationReply>(FT, L"000/411 [N/P RD U 1:1] -");
    }
};

namespace StateMachine
{

namespace TestStateMachine_ReadWriteStatusRevokedNotificationSuite
{
struct Cases : TestStateMachine_ReadWriteStatusRevokedNotification
{
    void ReadWriteNotificationIsProcessed();
    void ReplyIsSentIfProcessed();
    void ReplyIsSentIfNotProcessed();
    void LowerEpochIsConsidered();
};

void Cases::ReadWriteNotificationIsProcessed()
{
    AddClosingFT();

    ProcessMessage();

    Verify::AreEqualLogOnError(FMMessageStage::ReplicaDown, Test.GetFT(FT).FMMessageStage, L"IsProcessed");
}

void Cases::ReplyIsSentIfProcessed()
{
    AddClosingFT();

    ProcessMessage();

    ValidateReply();
}

void Cases::ReplyIsSentIfNotProcessed()
{
    AddReadySecondaryFTWithConfiguration();

    ProcessMessage();

    ValidateReply();
}

void Cases::LowerEpochIsConsidered()
{
    // Important for deactivate - it may be that the RA has higher epoch due to processing deactivate S/N
    // But RAP does not
    AddReadySecondaryFTWithConfiguration();

    Test.ProcessRemoteRAMessageAndDrain<MessageType::Deactivate>(2, FT, L"411/412 {411:0} false [P/P RD U 2:1] [S/N RD U 1:1]");

    Test.ResetAll();
    ProcessMessage();

    ValidateReply();
}

static const boost::ut::suite<"StateMachine/TestStateMachine_ReadWriteStatusRevokedNotificationSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestStateMachine_ReadWriteStatusRevokedNotificationSuite/ReadWriteNotificationIsProcessed"_test = [] { Cases().ReadWriteNotificationIsProcessed(); };
    "StateMachine/TestStateMachine_ReadWriteStatusRevokedNotificationSuite/ReplyIsSentIfProcessed"_test = [] { Cases().ReplyIsSentIfProcessed(); };
    "StateMachine/TestStateMachine_ReadWriteStatusRevokedNotificationSuite/ReplyIsSentIfNotProcessed"_test = [] { Cases().ReplyIsSentIfNotProcessed(); };
    "StateMachine/TestStateMachine_ReadWriteStatusRevokedNotificationSuite/LowerEpochIsConsidered"_test = [] { Cases().LowerEpochIsConsidered(); };
};
}


}
