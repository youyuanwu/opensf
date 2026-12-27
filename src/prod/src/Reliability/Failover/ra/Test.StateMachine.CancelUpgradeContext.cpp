// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <iostream>
#include "Common/FormatHandler.h"
#include "Common/ConfigEntry.h"

import boost.ut;
import opensf.common.tracing;
import opensf.failover.ra.scenarios;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

using boost::ut::expect;
using boost::ut::fatal;

using namespace std;
using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Reliability::ReconfigurationAgentComponent::Upgrade;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;
using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest::StateManagement;

class TestCancelUpgradeContext
{
protected:
    TestCancelUpgradeContext() { expect(TestSetup()) << fatal; }
    bool TestSetup();
    ~TestCancelUpgradeContext() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    ScenarioTestUPtr scenarioTest_;
};

bool TestCancelUpgradeContext::TestSetup()
{
	scenarioTest_ = ScenarioTest::Create();
	return true;
}

bool TestCancelUpgradeContext::TestCleanup()
{
	return scenarioTest_->Cleanup();
}

namespace StateMachine
{

namespace TestCancelUpgradeContextSuite
{
struct Cases : TestCancelUpgradeContext
{
    void CancelFabricUpgradeInstanceIdIsCorrect();
    void CancelApplicationUpgradeInstanceIdIsCorrect();
    void CancelFabricUpgradeSendsCorrectReply();
    void CancelApplicationUpgradeSendsCorrectReply();
};

void Cases::CancelFabricUpgradeInstanceIdIsCorrect()
{
    auto body = Reader::ReadHelper<ServiceModel::FabricUpgradeSpecification>(L"2.0.0:cfg2:2 Rolling");
    auto context = CancelFabricUpgradeContext::Create(move(body), scenarioTest_->RA);
    Verify::AreEqual(2, context->InstanceId);
}

void Cases::CancelApplicationUpgradeInstanceIdIsCorrect()
{
    auto body = Reader::ReadHelper<UpgradeDescription>(L"2 Rolling false | ");
    auto context = CancelApplicationUpgradeContext::Create(move(body), scenarioTest_->RA);
    Verify::AreEqual(2, context->InstanceId);
}

void Cases::CancelFabricUpgradeSendsCorrectReply()
{
    auto body = StateManagement::Reader::ReadHelper<ServiceModel::FabricUpgradeSpecification>(L"2.0.0:cfg2:2 Rolling");
    auto context = CancelFabricUpgradeContext::Create(move(body), scenarioTest_->RA);
    context->SendReply();
    scenarioTest_->ValidateFMMessage<MessageType::CancelFabricUpgradeReply>(L"2.0.0:cfg2:2");
}

void Cases::CancelApplicationUpgradeSendsCorrectReply()
{
    auto body = Reader::ReadHelper<UpgradeDescription>(L"2 Rolling false | ");
    auto context = CancelApplicationUpgradeContext::Create(move(body), scenarioTest_->RA);
    context->SendReply();
    scenarioTest_->ValidateFMMessage<MessageType::CancelApplicationUpgradeReply>(L"2 |");
}

static const boost::ut::suite<"StateMachine/TestCancelUpgradeContextSuite"> tests = []
{
    using boost::ut::operator""_test;
    "StateMachine/TestCancelUpgradeContextSuite/CancelFabricUpgradeInstanceIdIsCorrect"_test = [] { Cases().CancelFabricUpgradeInstanceIdIsCorrect(); };
    "StateMachine/TestCancelUpgradeContextSuite/CancelApplicationUpgradeInstanceIdIsCorrect"_test = [] { Cases().CancelApplicationUpgradeInstanceIdIsCorrect(); };
    "StateMachine/TestCancelUpgradeContextSuite/CancelFabricUpgradeSendsCorrectReply"_test = [] { Cases().CancelFabricUpgradeSendsCorrectReply(); };
    "StateMachine/TestCancelUpgradeContextSuite/CancelApplicationUpgradeSendsCorrectReply"_test = [] { Cases().CancelApplicationUpgradeSendsCorrectReply(); };
};
}

}
