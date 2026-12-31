// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Test.Utility.ContextTypes.h"
#include "Test.Infrastructure.TestEntity.h"
#include "Test.Infrastructure.Utility.h"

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

using namespace Infrastructure;

class TestMultipleEntityWorkManager
{
protected:
    TestMultipleEntityWorkManager()
    {
        expect(TestSetup()) << fatal;
    }

    ~TestMultipleEntityWorkManager()
    {
        expect(TestCleanup()) << fatal;
    }

    bool TestSetup();
    bool TestCleanup();

protected:
    MultipleEntityWorkSPtr CreateWork(bool hasCallback)
    {
        if (hasCallback)
        {
            return std::make_shared<MultipleEntityWork>(L"a", [&](MultipleEntityWork&, ReconfigurationAgent &) { callbackCount_++; });
        }
        else
        {
            return std::make_shared<MultipleEntityWork>(L"a");
        }
    }

    void VerifyCallback()
    {
        Verify::AreEqual(1, callbackCount_, L"Callback count");
    }

    void VerifyNoCallback()
    {
        Verify::AreEqual(0, callbackCount_, L"Callback count");
    }

    void Execute(MultipleEntityWorkSPtr const & work)
    {
        workManager_->Execute(work);
    }

    void Drain()
    {
        utContext_->ThreadpoolStubObj.DrainAll(utContext_->RA);
    }

    UnitTestContextUPtr utContext_;
    std::unique_ptr<MultipleEntityWorkManager> workManager_;
    int callbackCount_;
};

bool TestMultipleEntityWorkManager::TestSetup()
{
    utContext_ = UnitTestContext::Create(UnitTestContext::Option::TestAssertEnabled | UnitTestContext::Option::StubJobQueueManager);
    workManager_ = std::make_unique<MultipleEntityWorkManager>(utContext_->RA);
    callbackCount_ = 0;
    return true;
}

bool TestMultipleEntityWorkManager::TestCleanup()
{
    workManager_.reset();
    return utContext_->Cleanup();
}

namespace Unit
{

namespace TestMultipleEntityWorkManagerSuite
{
struct Cases : TestMultipleEntityWorkManager
{
    void WorkWithNoJobItemsAndNoCallbackCompletes();
    void WorkWithJobItemsAndNoCallbackCompletes();
    void WorkWithJobItemsCompletesAfterJobItemsComplete();
};

void Cases::WorkWithNoJobItemsAndNoCallbackCompletes()
{
    auto work = CreateWork(false);

    Execute(work);

    Drain();

    VerifyNoCallback();
}

void Cases::WorkWithJobItemsAndNoCallbackCompletes()
{
    auto work = CreateWork(true);

    Execute(work);

    Drain();

    VerifyCallback();
}

void Cases::WorkWithJobItemsCompletesAfterJobItemsComplete()
{
    auto work = CreateWork(true);

    auto entity = EntityTraits<TestEntity>::Create(L"a", utContext_->RA);

    bool wasInvoked = false;
    auto ji = std::make_shared<TestJobItem>(
        TestJobItem::Parameters(
            entity,
            work,
            [&](TestEntityHandlerParameters&, TestJobItemContext &) { wasInvoked = true; return true; },
            JobItemCheck::None,
            *JobItemDescription::AppHostClosed));

    work->AddFailoverUnitJob(ji);

    Execute(work);

    VerifyNoCallback();

    Drain();

    VerifyCallback();

    Verify::IsTrue(wasInvoked, L"was ji invoked");

}

static const boost::ut::suite<"Unit/TestMultipleEntityWorkManagerSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestMultipleEntityWorkManagerSuite/WorkWithNoJobItemsAndNoCallbackCompletes"_test = [] { Cases().WorkWithNoJobItemsAndNoCallbackCompletes(); };
    "Unit/TestMultipleEntityWorkManagerSuite/WorkWithJobItemsAndNoCallbackCompletes"_test = [] { Cases().WorkWithJobItemsAndNoCallbackCompletes(); };
    "Unit/TestMultipleEntityWorkManagerSuite/WorkWithJobItemsCompletesAfterJobItemsComplete"_test = [] { Cases().WorkWithJobItemsCompletesAfterJobItemsComplete(); };
};
}

}
