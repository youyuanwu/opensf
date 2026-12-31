// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ApiMonitoring.MonitoringComponent.h"
#include <stddef.h>
#include "Common/ApiMonitoring.MonitoringComponentMetadata.h"
#include "Common/ApiMonitoring.Pointers.h"
#include "Common/ComponentRoot.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Stopwatch.h"
#include "Common/StopwatchTime.h"
#include "Common/TimeSpan.h"
#include "Common/Utility.h"

#include "Common/ApiMonitoring.MonitoringTesting.h"

import std;
import boost.ut;
import opensf.fabrictypes;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace ApiMonitoring;
using namespace MonitoringTesting;

namespace
{
    class MyRoot : public ComponentRoot
    {
    public:
    };

    StopwatchTime GetExpiryTime(ApiCallDescriptionSPtr const & description)
    {
        return description->Data.StartTime + description->Parameters.ApiSlowDuration;
    }

    StopwatchTime GetExpiryTime(
        ApiCallDescriptionSPtr const & description1,
        ApiCallDescriptionSPtr const & description2,
        bool shouldExpire)
    {
        auto firstExpiry = GetExpiryTime(description1);
        auto secondExpiry = GetExpiryTime(description2);

        if (shouldExpire)
        {
            return std::max(firstExpiry, secondExpiry) + TimeSpan::FromSeconds(1);
        }
        else
        {
            return std::min(firstExpiry, secondExpiry) - TimeSpan::FromSeconds(1);
        }
    }

    namespace EventName
    {
        enum Enum
        {
            HealthSlow = 0,
            ClearHealthSlow = 1,
            TraceStart = 2,
            TraceEnd = 3,
            TraceSlow = 4,
        };
    }

    struct Event
    {
        EventName::Enum Name;
        std::shared_ptr<MonitoringData> Data;

        FABRIC_SEQUENCE_NUMBER SequenceNumber;
        TimeSpan Elapsed;
        ErrorCode Error; 
    };

    class EventList
    {
    public:
        void VerifyCount(int expected)
        {
            expect(expected == events_.size()) << "Size" << fatal;
        }

        void VerifySequenceNumberIsGreater(std::size_t earlierEventIndex, std::size_t laterEventIndex)
        {
            auto const & earlierEvent = GetEvent(earlierEventIndex);
            auto const & laterEvent = GetEvent(laterEventIndex);

            expect(earlierEvent.SequenceNumber < laterEvent.SequenceNumber) << "Sequence Number" << fatal;
        }

        void Clear()
        {
            events_.clear();
        }

        void HealthCallback(EventName::Enum name, MonitoringHealthEventList const & events)
        {
            expect(!(events.empty())) << "Events cannot be empty" << fatal;

            for (auto const & i : events)
            {
                Event e;
                e.Name = name;
                e.Data = std::make_shared<MonitoringData>(*i.first);
                e.SequenceNumber = i.second;
                events_.push_back(e);
            }
        }

        void ApiTrace(EventName::Enum name, MonitoringData const & monitoringData, TimeSpan elapsed, ErrorCode const & error)
        {
            Event e;
            e.Name = name;
            e.Data = std::make_shared<MonitoringData>(monitoringData);
            e.SequenceNumber = 0;
            e.Elapsed = elapsed;
			e.Error = error;
            events_.push_back(e);
        }

        void VerifyHealthSlow(std::size_t index, ApiCallDescriptionSPtr const & expected)
        {
            VerifyEvent(index, EventName::HealthSlow, expected);
        }

        void VerifyClearHealthSlow(std::size_t index, ApiCallDescriptionSPtr const & expected)
        {
            VerifyEvent(index, EventName::ClearHealthSlow, expected);
        }

        void VerifyApiStart(std::size_t index, ApiCallDescriptionSPtr const & expected)
        {
            VerifyEvent(index, EventName::TraceStart, expected);
        }

        void VerifyApiEnd(std::size_t index, ApiCallDescriptionSPtr const & expected)
        {
            VerifyEvent(index, EventName::TraceEnd, expected);
        }

        void VerifyApiSlow(std::size_t index, ApiCallDescriptionSPtr const & expected)
        {
            VerifyEvent(index, EventName::TraceSlow, expected);
        }

        void VerifyNoEvents()
        {
            expect(0 == events_.size()) << "EventSize" << fatal;
        }

        Event const & GetEvent(std::size_t index) const
        {
            return events_[index];
        }

    private:

        void VerifyEvent(
            std::size_t index,
            EventName::Enum expectedName, 
            ApiCallDescriptionSPtr const & expected)
        {
            expect(index < events_.size()) << "Event not found" << fatal;
            
            auto const & actual = GetEvent(index);
            expect(expectedName == actual.Name) << "Event Type" << fatal;
            expect(expected->Data.ReplicaId == actual.Data->ReplicaId) << "ReplicaId" << fatal;
        }

        std::vector<Event> events_;
    };
}

class TestMonitoringComponent
{
protected:
    void ApiStartIsTracedIfEnabledTestHelper(EnabledTraceFlags::Enum flags);
    void ApiEndIsTracedIfEnabledTestHelper(EnabledTraceFlags::Enum flags);
    void ApiSlowIsTracedTestHelper(EnabledTraceFlags::Enum flags);
    ~TestMonitoringComponent() { expect(TestCleanup()) << fatal; }
    bool TestCleanup();

    void TestSetup();
    void CreateComponent();

    ApiCallDescriptionSPtr Start(
        std::function<ApiCallDescriptionSPtr ()> factory);

    ApiCallDescriptionSPtr Start(
        ApiCallDescriptionSPtr const & description);

    void Stop(
        ApiCallDescriptionSPtr const & description, 
        ErrorCode const & error);

    void Stop(
        ApiCallDescriptionSPtr const & description);

    void OnTimer(
        StopwatchTime now);

    void Close();

    void VerifyTimerIsSet();
    void VerifyTimerIsNotSet();
    void VerifyTimerIsNull();

    void RunExpiryScenario(
        ApiCallDescriptionSPtr const & description,
        bool shouldExpire);

    void RunTwoExpiryTest(
        ApiCallDescriptionSPtr const & description1,
        ApiCallDescriptionSPtr const & description2,
        bool shouldExpire);

	void RunMultipleOnTimerScenario(
		ApiCallDescriptionSPtr const & description,
		TimeSpan duration,
		TimeSpan interval);

	void RunMultipleOnTimerScenario(
		ApiCallDescriptionSPtr const & description,
		TimeSpan start,
		TimeSpan duration,
		TimeSpan interval);

    std::shared_ptr<MyRoot> root_;
    EventList eventList_;
    MonitoringComponentUPtr component_;
};

void TestMonitoringComponent::RunTwoExpiryTest(
    ApiCallDescriptionSPtr const & description1,
    ApiCallDescriptionSPtr const & description2,
    bool shouldExpire)
{
    auto now = GetExpiryTime(description1, description2, shouldExpire);

    Start(description1);
    Start(description2);

    eventList_.Clear();
    OnTimer(now);
}

void TestMonitoringComponent::RunExpiryScenario(
    ApiCallDescriptionSPtr const & description,
    bool shouldExpire)
{
    Start(description);
    eventList_.Clear();

    auto expiry = GetExpiryTime(description);
    auto currentTime = expiry;
    if (!shouldExpire)
    {
        currentTime -= TimeSpan::FromSeconds(1);
    }

    OnTimer(currentTime);
}

void TestMonitoringComponent::RunMultipleOnTimerScenario(
	ApiCallDescriptionSPtr const & description,
	TimeSpan duration,
	TimeSpan interval)
{
	RunMultipleOnTimerScenario(description, TimeSpan::Zero, duration, interval);
}

void TestMonitoringComponent::RunMultipleOnTimerScenario(
	ApiCallDescriptionSPtr const & description,
	TimeSpan offset,
	TimeSpan duration,
	TimeSpan interval)
{
	Start(description);
	eventList_.Clear();

	auto start = description->Data.StartTime + offset;
	auto end = start + duration;

	auto currentTime = start;
	OnTimer(currentTime);

	while (currentTime < end)
	{
		currentTime += interval;
		OnTimer(currentTime);
	}
}

void TestMonitoringComponent::CreateComponent()
{
    root_ = std::make_shared<MyRoot>();

    MonitoringComponentConstructorParameters parameters;
    parameters.ClearSlowHealthReportCallback = [this](MonitoringHealthEventList const & events, MonitoringComponentMetadata const &) { eventList_.HealthCallback(EventName::ClearHealthSlow, events); };
    parameters.SlowHealthReportCallback = [this](MonitoringHealthEventList const & events, MonitoringComponentMetadata const &) { eventList_.HealthCallback(EventName::HealthSlow, events); };
    parameters.Root = root_.get();
    parameters.ScanInterval = TimeSpan::FromMinutes(20); // high value - dont want timer to actually fire in the test

    component_ = std::make_unique<MonitoringComponent>(
        parameters,
        [this](MonitoringData const & data, MonitoringComponentMetadata const &) { eventList_.ApiTrace(EventName::TraceStart, data, TimeSpan::Zero, ErrorCodeValue::Success); },
        [this](MonitoringData const & data, MonitoringComponentMetadata const &) { eventList_.ApiTrace(EventName::TraceSlow, data, TimeSpan::Zero, ErrorCodeValue::Success); },
        [this](MonitoringData const & data, TimeSpan elapsed, ErrorCode const & error, MonitoringComponentMetadata const &) { eventList_.ApiTrace(EventName::TraceEnd, data, elapsed, error); });
}

void TestMonitoringComponent::TestSetup()
{
    TestCleanup();

    CreateComponent();

    component_->Open(MonitoringComponentMetadata(L"", Federation::NodeInstance()));
}

bool TestMonitoringComponent::TestCleanup()
{
    if (component_ != nullptr)
    {
        Close();
        component_.reset();
    }

    eventList_.Clear();
    root_.reset();

    return true;
}

void TestMonitoringComponent::Close()
{
    component_->Close();
}

void TestMonitoringComponent::VerifyTimerIsSet()
{
    expect(component_->Test_GetTimer != nullptr) << "Timer: Not null" << fatal;
    expect(component_->Test_GetTimer->Test_IsSet()) << "Timer: IsSet" << fatal;
}

void TestMonitoringComponent::VerifyTimerIsNotSet()
{
    expect(component_->Test_GetTimer != nullptr) << "Timer: IsNotSet" << fatal;
    expect(!component_->Test_GetTimer->Test_IsSet()) << "Timer: IsNotSet" << fatal;
}

void TestMonitoringComponent::VerifyTimerIsNull()
{
    expect(component_->Test_GetTimer == nullptr) << "Timer: IsNull" << fatal;
}

ApiCallDescriptionSPtr TestMonitoringComponent::Start(std::function<ApiCallDescriptionSPtr()> factory)
{
    return Start(factory());
}

ApiCallDescriptionSPtr TestMonitoringComponent::Start(ApiCallDescriptionSPtr const & description)
{
    component_->StartMonitoring(description);
    return description;
}

void TestMonitoringComponent::Stop(ApiCallDescriptionSPtr const & description)
{
    Stop(description, ErrorCodeValue::GlobalLeaseLost);
}

void TestMonitoringComponent::Stop(ApiCallDescriptionSPtr const & description, ErrorCode const & error)
{
    component_->StopMonitoring(description, error);
}

void TestMonitoringComponent::OnTimer(StopwatchTime now)
{
    component_->Test_OnTimer(now);
}

void TestMonitoringComponent::ApiStartIsTracedIfEnabledTestHelper(EnabledTraceFlags::Enum flags)
{
    TestSetup();

    auto desc = Start([&]() { return CallDescriptionTesting::Create(1, true, flags, TimeSpan::FromSeconds(1)); });

    eventList_.VerifyApiStart(0, desc);
}

void TestMonitoringComponent::ApiEndIsTracedIfEnabledTestHelper(EnabledTraceFlags::Enum flags)
{
    auto duration = TimeSpan::FromSeconds(5);
    auto startTime = Stopwatch::Now() - duration;
    auto error = ErrorCodeValue::GlobalLeaseLost;

    TestSetup();

    auto desc = Start([&]() { return CallDescriptionTesting::Create(1, true, flags, TimeSpan::FromSeconds(51), startTime); });

    eventList_.Clear();
    Stop(desc, error);

    eventList_.VerifyApiEnd(0, desc);
    expect(error == eventList_.GetEvent(0).Error.ReadValue()) << "ErrorCode" << fatal;
    expect(eventList_.GetEvent(0).Elapsed >= duration) << "Duration" << fatal;
}

void TestMonitoringComponent::ApiSlowIsTracedTestHelper(EnabledTraceFlags::Enum flags)
{
    TestSetup();

    auto desc = CallDescriptionTesting::Create(1, false, flags, TimeSpan::FromMilliseconds(1));

    RunExpiryScenario(desc, true);

    eventList_.VerifyApiSlow(0, desc);
}

namespace TestMonitoringComponentSuite
{
struct Cases : TestMonitoringComponent
{
    void Monitoring_Tracing_ApiStartIsTraced_IfEnabled();
    void Monitoring_Tracing_ApiEndIsTraced_IfEnabled();
    void Monitoring_Tracing_HappensEvenIfClosedIfIsEnabled();
    void Monitoring_Timer_IsNotArmedAtStart();
    void Monitoring_Timer_IsArmedIfReportsArePresent();
    void Monitoring_Timer_IsCancelledIfNoReportsArePresent();
    void Monitoring_Timer_IsNotCancelledIfReportsArePresent();
    void Monitoring_Timer_IsCancelledOnClose();
    void Monitoring_Timer_IsArmedAfterCallback();
    void Monitoring_Tracing_ApiSlowIsTraced();
    void Monitoring_Expiry_NoActionIfNotSlow();
    void Monitoring_Expiry_BothActionsIfBothEnabled();
    void Monitoring_Expiry_ActionsPerformedOnlyOnce();
    void Monitoring_Expiry_OnlyExpiredActionsAreRaised();
    void Monitoring_Expiry_NoOpIfClosed();
    void Monitoring_Health_NoEventReportedIfCompletedWithoutExpiry();
    void Monitoring_Health_SlowEventReportedOnSlow();
    void Monitoring_Health_MultipleSlowAreCoalesced();
    void Monitoring_Health_ClearSlowEventReportedOnCompleteOfSlowApi();
    void Monitoring_Health_ClearSlowEventNotReportedOnCompleteOfSlowApi_HealthTracingDisabled();
    void Monitoring_Health_SequenceNumber_ClearEventHasHigherSequenceNumber();
    void Monitoring_Health_SequenceNumber_SlowEventsHaveUniqueSequenceNumber();
    void Monitoring_PeriodicSlowTrace_MultipleTraces();
    void Monitoring_PeriodicSlowTrace_TraceOnlyOnce();
    void Monitoring_PeriodicSlowTrace_OnlyOneHealth();
    void Monitoring_PeriodicSlowTrace_NoDoubleTrace();
    void Monitoring_PeriodicSlowTrace_ClearSlow();
};

void Cases::Monitoring_Tracing_ApiStartIsTraced_IfEnabled()
{
    ApiStartIsTracedIfEnabledTestHelper(EnabledTraceFlags::All);
    ApiStartIsTracedIfEnabledTestHelper(EnabledTraceFlags::LifeCycle);
}

void Cases::Monitoring_Tracing_ApiEndIsTraced_IfEnabled()
{
    ApiEndIsTracedIfEnabledTestHelper(EnabledTraceFlags::All);
    ApiEndIsTracedIfEnabledTestHelper(EnabledTraceFlags::LifeCycle);
}

void Cases::Monitoring_Tracing_HappensEvenIfClosedIfIsEnabled()
{
    TestSetup();

    Close();

    auto desc = Start([&]() { return CallDescriptionTesting::Create(1, true, EnabledTraceFlags::All, TimeSpan::FromSeconds(1)); });

    eventList_.VerifyApiStart(0, desc);

    eventList_.Clear();
    Stop(desc, ErrorCode::Success());

    eventList_.VerifyApiEnd(0, desc);
}

void Cases::Monitoring_Timer_IsNotArmedAtStart()
{
    CreateComponent();
    VerifyTimerIsNull();
}

void Cases::Monitoring_Timer_IsArmedIfReportsArePresent()
{
    TestSetup();
    
    Start([&]() { return CallDescriptionTesting::Create(1); });

    VerifyTimerIsSet();
}

void Cases::Monitoring_Timer_IsCancelledIfNoReportsArePresent()
{
    TestSetup();

    auto desc = Start([&]() { return CallDescriptionTesting::Create(1); });

    Stop(desc);

    VerifyTimerIsNotSet();
}

void Cases::Monitoring_Timer_IsNotCancelledIfReportsArePresent()
{
    TestSetup();

    auto desc = Start([&]() { return CallDescriptionTesting::Create(1); });
    Start([&]() { return CallDescriptionTesting::Create(2); });

    Stop(desc);

    VerifyTimerIsSet();
}

void Cases::Monitoring_Timer_IsCancelledOnClose()
{
    TestSetup();

    Start([&]() { return CallDescriptionTesting::Create(1); });

    Close();

    VerifyTimerIsNull();
}

void Cases::Monitoring_Timer_IsArmedAfterCallback()
{
    TestSetup();

    auto desc = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::All, TimeSpan::FromMilliseconds(2));

    RunExpiryScenario(desc, true);

    VerifyTimerIsSet();
}

void Cases::Monitoring_Tracing_ApiSlowIsTraced()
{
    ApiSlowIsTracedTestHelper(EnabledTraceFlags::Slow);
    ApiSlowIsTracedTestHelper(EnabledTraceFlags::All);
}

void Cases::Monitoring_Expiry_NoActionIfNotSlow()
{
    TestSetup();

    auto desc = CallDescriptionTesting::Create(1, false, EnabledTraceFlags::All, TimeSpan::FromMilliseconds(1));

    RunExpiryScenario(desc, false);

    eventList_.VerifyNoEvents();
}

void Cases::Monitoring_Expiry_BothActionsIfBothEnabled()
{
    TestSetup();

    auto desc1 = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::All, TimeSpan::FromSeconds(5));
    auto desc2 = CallDescriptionTesting::Create(2, true, EnabledTraceFlags::All, TimeSpan::FromSeconds(10));

    RunTwoExpiryTest(desc1, desc2, true);

    eventList_.VerifyCount(4);
}

void Cases::Monitoring_Expiry_ActionsPerformedOnlyOnce()
{
    TestSetup();

    auto desc1 = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::All, TimeSpan::FromSeconds(5));
    auto desc2 = CallDescriptionTesting::Create(2, true, EnabledTraceFlags::All, TimeSpan::FromSeconds(10));

    RunTwoExpiryTest(desc1, desc2, true);

    // Expire again
    eventList_.Clear();
    OnTimer(GetExpiryTime(desc1, desc2, true));

    eventList_.VerifyNoEvents();
}

void Cases::Monitoring_Expiry_OnlyExpiredActionsAreRaised()
{
    auto smallDuration = TimeSpan::FromMilliseconds(5);
    auto largeDuration = TimeSpan::FromMilliseconds(15);

    auto smallStartTime = Stopwatch::Now();
    auto largeStartTime = smallStartTime + TimeSpan::FromMilliseconds(10);

    TestSetup();

    auto desc1 = CallDescriptionTesting::Create(2, false, EnabledTraceFlags::All, largeDuration, largeStartTime);
    auto desc2 = CallDescriptionTesting::Create(11, false, EnabledTraceFlags::All, smallDuration, smallStartTime);

    Start(desc1);
    Start(desc2);

    eventList_.Clear();

    // First timer should invoke only small duration
    OnTimer(smallStartTime + TimeSpan::FromMilliseconds(12));
    eventList_.VerifyCount(1);
    eventList_.VerifyApiSlow(0, desc2);

    // Simulate spurious - no events generated
    eventList_.Clear();
    OnTimer(smallStartTime + TimeSpan::FromMilliseconds(3));
    eventList_.VerifyNoEvents();

    eventList_.Clear();
    OnTimer(smallStartTime + TimeSpan::FromMilliseconds(25));
    eventList_.VerifyApiSlow(0, desc1);
}

void Cases::Monitoring_Expiry_NoOpIfClosed()
{
    auto duration = TimeSpan::FromSeconds(5);
    auto start = Stopwatch::Now();

    TestSetup();

    auto desc = Start([&]() { return CallDescriptionTesting::Create(1, true, EnabledTraceFlags::All, duration, start); });
    eventList_.Clear();

    auto currentTime = GetExpiryTime(desc);

    Close();

    OnTimer(currentTime);

    eventList_.VerifyNoEvents();    
}

void Cases::Monitoring_Health_NoEventReportedIfCompletedWithoutExpiry()
{
    TestSetup();

    auto desc = Start([&]() { return CallDescriptionTesting::Create(1, true, EnabledTraceFlags::None, TimeSpan::FromMinutes(50), Stopwatch::Now()); });

    Stop(desc);

    eventList_.VerifyNoEvents();
}

void Cases::Monitoring_Health_SlowEventReportedOnSlow()
{
    TestSetup();

    auto desc1 = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::None, TimeSpan::FromSeconds(1));
    RunExpiryScenario(desc1, true);

    eventList_.VerifyHealthSlow(0, desc1);
}

void Cases::Monitoring_Health_MultipleSlowAreCoalesced()
{
    TestSetup();

    auto desc1 = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::None, TimeSpan::FromSeconds(1));
    auto desc2 = CallDescriptionTesting::Create(2, true, EnabledTraceFlags::None, TimeSpan::FromSeconds(2));

    RunTwoExpiryTest(desc1, desc2, true);

    eventList_.VerifyCount(2);
}

void Cases::Monitoring_Health_ClearSlowEventReportedOnCompleteOfSlowApi()
{
    TestSetup();

    auto desc = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::None, TimeSpan::FromMilliseconds(1));
    RunExpiryScenario(desc, true);

    eventList_.Clear();

    Stop(desc);

    eventList_.VerifyClearHealthSlow(0, desc);
}

void Cases::Monitoring_Health_ClearSlowEventNotReportedOnCompleteOfSlowApi_HealthTracingDisabled()
{
    TestSetup();

    auto desc = CallDescriptionTesting::Create(1, false, EnabledTraceFlags::None, TimeSpan::FromMilliseconds(1));
    RunExpiryScenario(desc, true);

    eventList_.Clear();

    Stop(desc);

    eventList_.VerifyNoEvents();
}

void Cases::Monitoring_Health_SequenceNumber_ClearEventHasHigherSequenceNumber()
{
    TestSetup();

    auto desc = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::None, TimeSpan::FromMilliseconds(1));
    RunExpiryScenario(desc, true);

    Stop(desc);

    eventList_.VerifySequenceNumberIsGreater(0, 1);
}

void Cases::Monitoring_Health_SequenceNumber_SlowEventsHaveUniqueSequenceNumber()
{
    TestSetup();

    auto desc1 = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::None, TimeSpan::FromMilliseconds(1));
    auto desc2 = CallDescriptionTesting::Create(2, true, EnabledTraceFlags::None, TimeSpan::FromMilliseconds(2));

    RunTwoExpiryTest(desc1, desc2, true);

    eventList_.VerifySequenceNumberIsGreater(0, 1);
}

void Cases::Monitoring_PeriodicSlowTrace_MultipleTraces()
{
	TestSetup();

	auto desc = CallDescriptionTesting::Create(1, false, EnabledTraceFlags::All, TimeSpan::FromMilliseconds(1), Stopwatch::Now(), TimeSpan::FromMilliseconds(3));

	RunMultipleOnTimerScenario(desc, TimeSpan::FromMilliseconds(8), TimeSpan::FromMilliseconds(1));

	eventList_.VerifyCount(3);
	eventList_.VerifyApiSlow(0, desc);
	eventList_.VerifyApiSlow(1, desc);
	eventList_.VerifyApiSlow(2, desc);
}

void Cases::Monitoring_PeriodicSlowTrace_TraceOnlyOnce()
{
	TestSetup();

	auto desc = CallDescriptionTesting::Create(1, false, EnabledTraceFlags::All, TimeSpan::FromMilliseconds(1), Stopwatch::Now(), TimeSpan::FromMilliseconds(3));

	RunMultipleOnTimerScenario(desc, TimeSpan::FromMilliseconds(2), TimeSpan::FromMilliseconds(1));

	eventList_.VerifyCount(1);
	eventList_.VerifyApiSlow(0, desc);
}

void Cases::Monitoring_PeriodicSlowTrace_OnlyOneHealth()
{
	TestSetup();

	auto desc = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::None, TimeSpan::FromMilliseconds(1), Stopwatch::Now(), TimeSpan::FromMilliseconds(3));

	RunMultipleOnTimerScenario(desc, TimeSpan::FromMilliseconds(8), TimeSpan::FromMilliseconds(1));

	eventList_.VerifyCount(1);
	eventList_.VerifyHealthSlow(0, desc);
}

void Cases::Monitoring_PeriodicSlowTrace_NoDoubleTrace()
{
	TestSetup();

	auto desc = CallDescriptionTesting::Create(1, false, EnabledTraceFlags::All, TimeSpan::FromMilliseconds(1), Stopwatch::Now(), TimeSpan::FromMilliseconds(1));

	RunMultipleOnTimerScenario(desc, TimeSpan::FromMilliseconds(3), TimeSpan::FromMilliseconds(0), TimeSpan::FromMilliseconds(1));

	eventList_.VerifyCount(1);
	eventList_.VerifyApiSlow(0, desc);
}

void Cases::Monitoring_PeriodicSlowTrace_ClearSlow()
{
	TestSetup();

	auto desc = CallDescriptionTesting::Create(1, true, EnabledTraceFlags::Slow, TimeSpan::FromMilliseconds(1), Stopwatch::Now(), TimeSpan::FromMilliseconds(3));

	RunMultipleOnTimerScenario(desc, TimeSpan::FromMilliseconds(8), TimeSpan::FromMilliseconds(1));

	eventList_.Clear();
	
	Stop(desc);

	eventList_.VerifyCount(1);
	eventList_.VerifyClearHealthSlow(0, desc);
}

static const boost::ut::suite<"TestMonitoringComponentSuite"> tests = []
{
    using boost::ut::operator""_test;
    "TestMonitoringComponentSuite/Monitoring_Tracing_ApiStartIsTraced_IfEnabled"_test = [] { Cases().Monitoring_Tracing_ApiStartIsTraced_IfEnabled(); };
    "TestMonitoringComponentSuite/Monitoring_Tracing_ApiEndIsTraced_IfEnabled"_test = [] { Cases().Monitoring_Tracing_ApiEndIsTraced_IfEnabled(); };
    "TestMonitoringComponentSuite/Monitoring_Tracing_HappensEvenIfClosedIfIsEnabled"_test = [] { Cases().Monitoring_Tracing_HappensEvenIfClosedIfIsEnabled(); };
    "TestMonitoringComponentSuite/Monitoring_Timer_IsNotArmedAtStart"_test = [] { Cases().Monitoring_Timer_IsNotArmedAtStart(); };
    "TestMonitoringComponentSuite/Monitoring_Timer_IsArmedIfReportsArePresent"_test = [] { Cases().Monitoring_Timer_IsArmedIfReportsArePresent(); };
    "TestMonitoringComponentSuite/Monitoring_Timer_IsCancelledIfNoReportsArePresent"_test = [] { Cases().Monitoring_Timer_IsCancelledIfNoReportsArePresent(); };
    "TestMonitoringComponentSuite/Monitoring_Timer_IsNotCancelledIfReportsArePresent"_test = [] { Cases().Monitoring_Timer_IsNotCancelledIfReportsArePresent(); };
    "TestMonitoringComponentSuite/Monitoring_Timer_IsCancelledOnClose"_test = [] { Cases().Monitoring_Timer_IsCancelledOnClose(); };
    "TestMonitoringComponentSuite/Monitoring_Timer_IsArmedAfterCallback"_test = [] { Cases().Monitoring_Timer_IsArmedAfterCallback(); };
    "TestMonitoringComponentSuite/Monitoring_Tracing_ApiSlowIsTraced"_test = [] { Cases().Monitoring_Tracing_ApiSlowIsTraced(); };
    "TestMonitoringComponentSuite/Monitoring_Expiry_NoActionIfNotSlow"_test = [] { Cases().Monitoring_Expiry_NoActionIfNotSlow(); };
    "TestMonitoringComponentSuite/Monitoring_Expiry_BothActionsIfBothEnabled"_test = [] { Cases().Monitoring_Expiry_BothActionsIfBothEnabled(); };
    "TestMonitoringComponentSuite/Monitoring_Expiry_ActionsPerformedOnlyOnce"_test = [] { Cases().Monitoring_Expiry_ActionsPerformedOnlyOnce(); };
    "TestMonitoringComponentSuite/Monitoring_Expiry_OnlyExpiredActionsAreRaised"_test = [] { Cases().Monitoring_Expiry_OnlyExpiredActionsAreRaised(); };
    "TestMonitoringComponentSuite/Monitoring_Expiry_NoOpIfClosed"_test = [] { Cases().Monitoring_Expiry_NoOpIfClosed(); };
    "TestMonitoringComponentSuite/Monitoring_Health_NoEventReportedIfCompletedWithoutExpiry"_test = [] { Cases().Monitoring_Health_NoEventReportedIfCompletedWithoutExpiry(); };
    "TestMonitoringComponentSuite/Monitoring_Health_SlowEventReportedOnSlow"_test = [] { Cases().Monitoring_Health_SlowEventReportedOnSlow(); };
    "TestMonitoringComponentSuite/Monitoring_Health_MultipleSlowAreCoalesced"_test = [] { Cases().Monitoring_Health_MultipleSlowAreCoalesced(); };
    "TestMonitoringComponentSuite/Monitoring_Health_ClearSlowEventReportedOnCompleteOfSlowApi"_test = [] { Cases().Monitoring_Health_ClearSlowEventReportedOnCompleteOfSlowApi(); };
    "TestMonitoringComponentSuite/Monitoring_Health_ClearSlowEventNotReportedOnCompleteOfSlowApi_HealthTracingDisabled"_test = [] { Cases().Monitoring_Health_ClearSlowEventNotReportedOnCompleteOfSlowApi_HealthTracingDisabled(); };
    "TestMonitoringComponentSuite/Monitoring_Health_SequenceNumber_ClearEventHasHigherSequenceNumber"_test = [] { Cases().Monitoring_Health_SequenceNumber_ClearEventHasHigherSequenceNumber(); };
    "TestMonitoringComponentSuite/Monitoring_Health_SequenceNumber_SlowEventsHaveUniqueSequenceNumber"_test = [] { Cases().Monitoring_Health_SequenceNumber_SlowEventsHaveUniqueSequenceNumber(); };
    "TestMonitoringComponentSuite/Monitoring_PeriodicSlowTrace_MultipleTraces"_test = [] { Cases().Monitoring_PeriodicSlowTrace_MultipleTraces(); };
    "TestMonitoringComponentSuite/Monitoring_PeriodicSlowTrace_TraceOnlyOnce"_test = [] { Cases().Monitoring_PeriodicSlowTrace_TraceOnlyOnce(); };
    "TestMonitoringComponentSuite/Monitoring_PeriodicSlowTrace_OnlyOneHealth"_test = [] { Cases().Monitoring_PeriodicSlowTrace_OnlyOneHealth(); };
    "TestMonitoringComponentSuite/Monitoring_PeriodicSlowTrace_NoDoubleTrace"_test = [] { Cases().Monitoring_PeriodicSlowTrace_NoDoubleTrace(); };
    "TestMonitoringComponentSuite/Monitoring_PeriodicSlowTrace_ClearSlow"_test = [] { Cases().Monitoring_PeriodicSlowTrace_ClearSlow(); };
};
}
