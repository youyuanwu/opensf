// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ScenarioTypes.h"
#include "MessageBodyTypeTraits.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Common;
using namespace std;
using namespace ReliabilityUnitTest;
using namespace StateManagement;
using namespace Infrastructure;

class TestRAMessageContext
{
protected:
    TestRAMessageContext() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestRAMessageContext() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    ScenarioTestUPtr scenarioTest_;
};

bool TestRAMessageContext::TestSetup()
{
	scenarioTest_ = ScenarioTest::Create();
	return true;
}

bool TestRAMessageContext::TestCleanup()
{
	return scenarioTest_->Cleanup();
}

namespace StateMachine
{

namespace TestRAMessageContextSuite
{
struct Cases : TestRAMessageContext
{
    void GenerationHeaderShouldBeCheckedForTcpMessage();
};

void Cases::GenerationHeaderShouldBeCheckedForTcpMessage()
{
    // Regression test for #1227401
    scenarioTest_->AddClosedFT(L"SP1");

    auto message = scenarioTest_->ParseMessage<MessageType::AddPrimary>(L"SP1", L"000/411 [N/P RD U 1:1]");

    ReplicaMessageBody body;
    bool isBodyValid = message->GetBody(body);
    expect(isBodyValid) << fatal;

    GenerationHeader incomingGenerationHeader = GenerationHeader::ReadFromMessage(*message);

    GenerationNumber invalidGeneration(incomingGenerationHeader.Generation.Value - 1, ReconfigurationAgent::InvalidNode.Id);
    GenerationHeader invalidGenerationHeader(invalidGeneration, incomingGenerationHeader.IsForFMReplica);

    auto metadata = scenarioTest_->RA.MessageMetadataTable.LookupMetadata(message);

    MessageContext<ReplicaMessageBody, FailoverUnit> context(
        metadata, 
        message->Action, 
        move(body), 
        invalidGenerationHeader, 
        Default::GetInstance().NodeInstance, 
        &ReconfigurationAgent::AddPrimaryMessageProcessor);

    LockedFailoverUnitPtr ft(scenarioTest_->GetLFUMEntry(L"SP1")->Test_CreateLock());
    StateMachineActionQueue queue;
    HandlerParameters params("b", ft, scenarioTest_->RA, queue, nullptr, L"A");

    bool result = context.Process(params);
    expect(!(result)) << fatal;
}

static const boost::ut::suite<"StateMachine/TestRAMessageContextSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestRAMessageContextSuite/GenerationHeaderShouldBeCheckedForTcpMessage"_test = [] { Cases().GenerationHeaderShouldBeCheckedForTcpMessage(); };
};
}

}
