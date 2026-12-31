// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Stopwatch.h"
#include "Common/ConfigEntry.h"

import std;
import boost.ut;
import opensf.failover.ra.retry;
import opensf.failover.ra.testing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Reliability;
using namespace Reliability::ReconfigurationAgentComponent;
using namespace Infrastructure;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

namespace
{
    const int MinimumIntervalBetweenRetry = 3;
}

typedef EntityRetryComponent<int>::RetryContext RetryContext;

class MyComponent : public EntityRetryComponent<int>
{
public:
    MyComponent(TimeSpanConfigEntry const & minimumInterval) :
        EntityRetryComponent<int>(std::make_shared<Infrastructure::LinearRetryPolicy>(minimumInterval)),
        GeneratedData(0)
    {
    }

    int GeneratedData;

    void SetRetryRequired()
    {
        MarkRetryRequired();
    }

    void SetRetryNotRequired()
    {
        MarkRetryNotRequired();
    }

private:
    int GenerateInternal() const { return GeneratedData; }
};

class TestEntityRetryComponent
{
protected:
    TestEntityRetryComponent() { expect(TestSetup()) << fatal; }
    bool TestSetup(); ;
    ~TestEntityRetryComponent() { expect(TestCleanup()) << fatal; }
    bool TestCleanup(); ;

    void MarkRetryRequired()
    {
        entity_->SetRetryRequired();
    }

    void MarkRetryNotRequired()
    {
        entity_->SetRetryNotRequired();
    }

    RetryContext CreateContext(int secondsAfterStart)
    {
        return entity_->CreateRetryContext(GetTime(secondsAfterStart));
    }

    void VerifyRetryRequired(bool flagInitialValue, bool expected)
    {
        bool flag = flagInitialValue;
        entity_->UpdateFlagIfRetryPending(flag);
        Verify::AreEqual(expected, flag, L"VerifyRetryRequired: Flag");
    }

    void VerifyRetryNotRequired()
    {
        VerifyRetryRequired(true, true);
        VerifyRetryRequired(false, false);
    }

    void VerifyRetryRequired()
    {
        VerifyRetryRequired(true, true);
        VerifyRetryRequired(false, true);
    }

    void CreateAndVerifyHasData(int secondsAfterStart, bool expected)
    {
        auto context = CreateContext(secondsAfterStart);
        VerifyHasData(context, expected);
    }

    void VerifyHasData(RetryContext const & context, bool expected)
    {
        Verify::AreEqual(expected, context.HasData, L"hasData");
    }

    void CreateAndVerifyData(int secondsAfterStart)
    {
        int sentinel = 42;
        std::vector<int> v;
        v.push_back(sentinel);

        auto context = CreateContext(secondsAfterStart);
        context.Generate(v);

        Verify::AreEqual(2, v.size(), L"Item should be added to list");
        Verify::AreEqual(42, v[0], L"Sentinel value");
        Verify::AreEqual(entity_->GeneratedData, v[1], L"Generated");
    }

    void CreateAndRetry(int secondsAfterStart)
    {
        auto context = CreateContext(secondsAfterStart);
        Retry(context, secondsAfterStart);
    }

    void Retry(RetryContext const & context, int retryTime)
    {
        entity_->OnRetry(context, GetTime(retryTime));
    }

    StopwatchTime GetTime(int secondsAfterStart)
    {
        static const StopwatchTime Start = Stopwatch::Now();

        return Start + TimeSpan::FromSeconds(secondsAfterStart);
    }

    void SetData(int data)
    {
        entity_->GeneratedData = data;
    }

    TimeSpanConfigEntry interval_;
    std::unique_ptr<MyComponent> entity_;
};

bool TestEntityRetryComponent::TestSetup()
{
    interval_.Test_SetValue(TimeSpan::FromSeconds(MinimumIntervalBetweenRetry));
    entity_ = std::make_unique<MyComponent>(interval_);

	return true;
}

bool TestEntityRetryComponent::TestCleanup()
{
    entity_.reset();
	return true;
}

namespace Unit
{

namespace TestEntityRetryComponentSuite
{
struct Cases : TestEntityRetryComponent
{
    void RetryPending_Initial_False();
    void HasData_Initial_False();
    void RetryPending_AfterRequest_True();
    void HasData_AfterRequest_True();
    void AddData_AfterRequest_AfterInterval_GeneratesData();
    void HasData_AfterRetry_WithinInterval_False();
    void HasData_AfterRetry_AfterInterval_True();
    void HasData_AfterRequestAfterRetry_True();
    void HasData_StaleRetry_True();
    void HasData_AfterReply_False();
    void RetryPending_AfterReply_False();
    void HasData_AfterRequestAfterReplyAfterCompletion_True();
};

void Cases::RetryPending_Initial_False()
{
    VerifyRetryNotRequired();
}

void Cases::HasData_Initial_False()
{
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry - 1, false);
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry + 1, false);
}

void Cases::RetryPending_AfterRequest_True()
{
    MarkRetryRequired();
    VerifyRetryRequired();
}

void Cases::HasData_AfterRequest_True()
{
    MarkRetryRequired();
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry - 1, true);
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry + 1, true);
}

void Cases::AddData_AfterRequest_AfterInterval_GeneratesData()
{
    MarkRetryRequired();
    CreateAndVerifyData(MinimumIntervalBetweenRetry + 1);
}

void Cases::HasData_AfterRetry_WithinInterval_False()
{
    int retryTime = 1;
    MarkRetryRequired();
    
    CreateAndRetry(retryTime);

    CreateAndVerifyHasData(retryTime + MinimumIntervalBetweenRetry - 1, false);
}

void Cases::HasData_AfterRetry_AfterInterval_True()
{
    int retryTime = 1;
    MarkRetryRequired();
    
    CreateAndRetry(retryTime);

    CreateAndVerifyHasData(retryTime + MinimumIntervalBetweenRetry + 1, true);
}

void Cases::HasData_AfterRequestAfterRetry_True()
{
    MarkRetryRequired();
    CreateAndRetry(0);

    MarkRetryRequired();
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry - 1, true);
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry + 1, true);
}

void Cases::HasData_StaleRetry_True()
{
    MarkRetryRequired();

    auto context = CreateContext(0);

    MarkRetryRequired();

    // Retry happened for earlier context which is now stale
    Retry(context, MinimumIntervalBetweenRetry + 1);

    // Retry must happen immediately
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry - 1, true);
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry + 1, true);
}

void Cases::HasData_AfterReply_False()
{
    MarkRetryRequired();
    MarkRetryNotRequired();

    CreateAndVerifyHasData(MinimumIntervalBetweenRetry - 1, false);
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry + 1, false);
}

void Cases::RetryPending_AfterReply_False()
{
    MarkRetryRequired();
    MarkRetryNotRequired();

    VerifyRetryNotRequired();
}

void Cases::HasData_AfterRequestAfterReplyAfterCompletion_True()
{
    MarkRetryRequired();

    auto context = CreateContext(0);

    MarkRetryNotRequired();

    Retry(context, 0);

    MarkRetryRequired();
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry - 1, true);
    CreateAndVerifyHasData(MinimumIntervalBetweenRetry + 1, true);
}

static const boost::ut::suite<"Unit/TestEntityRetryComponentSuite"> tests = []
{
    using boost::ut::operator""_test;
    "Unit/TestEntityRetryComponentSuite/RetryPending_Initial_False"_test = [] { Cases().RetryPending_Initial_False(); };
    "Unit/TestEntityRetryComponentSuite/HasData_Initial_False"_test = [] { Cases().HasData_Initial_False(); };
    "Unit/TestEntityRetryComponentSuite/RetryPending_AfterRequest_True"_test = [] { Cases().RetryPending_AfterRequest_True(); };
    "Unit/TestEntityRetryComponentSuite/HasData_AfterRequest_True"_test = [] { Cases().HasData_AfterRequest_True(); };
    "Unit/TestEntityRetryComponentSuite/AddData_AfterRequest_AfterInterval_GeneratesData"_test = [] { Cases().AddData_AfterRequest_AfterInterval_GeneratesData(); };
    "Unit/TestEntityRetryComponentSuite/HasData_AfterRetry_WithinInterval_False"_test = [] { Cases().HasData_AfterRetry_WithinInterval_False(); };
    "Unit/TestEntityRetryComponentSuite/HasData_AfterRetry_AfterInterval_True"_test = [] { Cases().HasData_AfterRetry_AfterInterval_True(); };
    "Unit/TestEntityRetryComponentSuite/HasData_AfterRequestAfterRetry_True"_test = [] { Cases().HasData_AfterRequestAfterRetry_True(); };
    "Unit/TestEntityRetryComponentSuite/HasData_StaleRetry_True"_test = [] { Cases().HasData_StaleRetry_True(); };
    "Unit/TestEntityRetryComponentSuite/HasData_AfterReply_False"_test = [] { Cases().HasData_AfterReply_False(); };
    "Unit/TestEntityRetryComponentSuite/RetryPending_AfterReply_False"_test = [] { Cases().RetryPending_AfterReply_False(); };
    "Unit/TestEntityRetryComponentSuite/HasData_AfterRequestAfterReplyAfterCompletion_True"_test = [] { Cases().HasData_AfterRequestAfterReplyAfterCompletion_True(); };
};
}


}
