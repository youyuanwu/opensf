/*++

Copyright (c) Microsoft Corporation

Module Name:

    KTimerTests.cpp

Abstract:

    This file contains test case implementations.

--*/
import std;
import boost.ut;
import opensf.ktl.timer;

using boost::ut::expect;
using boost::ut::fatal;

static std::uint64_t ElapsedMilliseconds(std::chrono::steady_clock::time_point start)
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now() - start).count();
}

// Get the allowed timer delay overhead based on the timer delay.
// This overhead accounts for allowable expected delays due to CPU contention during test execution.
static std::uint64_t AllowedTimerOverhead(std::uint64_t timerDelay)
{
    return timerDelay / 2;
}

//** Basic KTimer Test
class TestTimer final : public KTimer
{
    TestTimer();
    ~TestTimer() override = default;

public:
    using SPtr = KSharedPtr<TestTimer>;

    static ktl::StatusCode
    Create(TestTimer::SPtr& Result, KAllocator& Allocator, std::uint32_t Tag);

    bool TestOnStartWasCalled;
    bool TestOnCancelWasCalled;
    bool TestUnsafeOnTimerFiringWasCalled;

private:
    void OnStart() override;
    void OnCancel() override;
    void OnReuse() override;
    void UnsafeOnTimerFiring() override;
};

ktl::StatusCode
TestTimer::Create(TestTimer::SPtr& Result, KAllocator& Allocator, std::uint32_t Tag)
{
    Result = new (Tag, Allocator) TestTimer();
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    auto status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result.Reset();
    }
    return status;
}

TestTimer::TestTimer()
{
    TestOnStartWasCalled = false;
    TestOnCancelWasCalled = false;
    TestUnsafeOnTimerFiringWasCalled = false;
}

void
TestTimer::OnReuse()
{
    KTimer::OnReuse();
    TestOnStartWasCalled = false;
    TestOnCancelWasCalled = false;
    TestUnsafeOnTimerFiringWasCalled = false;
}

void
TestTimer::OnStart()
{
    TestOnStartWasCalled = true;
    ScheduleTimer();
}

void
TestTimer::OnCancel()
{
    TestOnCancelWasCalled = true;
    CancelTimerAndComplete(ktl::status::cancelled);
}

void
TestTimer::UnsafeOnTimerFiring()
{
    TestUnsafeOnTimerFiringWasCalled = true;
    Complete(ktl::status::success);
}

namespace
{
    constexpr std::uint32_t delay = 200;
    constexpr std::uint64_t resolution = 20;

    KTimer::SPtr MakeTimer()
    {
        KTimer::SPtr timer;
        expect(ktl::status::succeeded(KTimer::Create(timer, KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST))) << fatal;
        return timer;
    }

    void CheckExpirationAndCancel(KTimer& timer)
    {
        KSynchronizer done;
        auto start = std::chrono::steady_clock::now();
        timer.StartTimer(delay, nullptr, done);
        expect(done.WaitForCompletion() == ktl::status::success) << fatal;
        auto elapsed = ElapsedMilliseconds(start);
        expect(timer.Status() == ktl::status::success);
        expect(elapsed >= delay - resolution && elapsed <= delay + resolution + AllowedTimerOverhead(delay)) << elapsed;
        timer.Reuse();
        timer.StartTimer(delay, nullptr, done);
        std::this_thread::sleep_for(std::chrono::milliseconds(delay / 2));
        expect(timer.Status() == ktl::status::pending);
        timer.Cancel();
        expect(done.WaitForCompletion() == ktl::status::cancelled);
        expect(timer.Status() == ktl::status::cancelled);
    }

    const boost::ut::suite<"KTimer"> tests = []
    {
        using boost::ut::operator""_test;
        "KTimer/ExpireReuseAndCancel"_test = [] { CheckExpirationAndCancel(*MakeTimer()); };

        "KTimer/ResetExtendsExpiration"_test = []
        {
            auto timer = MakeTimer();
            KSynchronizer done;
            auto start = std::chrono::steady_clock::now();
            timer->StartTimer(delay, nullptr, done);
            constexpr unsigned resets = 2;
            for (unsigned i = 0; i < resets; ++i)
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(delay / 2));
                expect(timer->Status() == ktl::status::pending);
                expect(timer->ResetTimer(delay));
            }
            expect(done.WaitForCompletion() == ktl::status::success) << fatal;
            expect(ElapsedMilliseconds(start) >= (delay / 2) * resets + delay);
            expect(!timer->ResetTimer(delay));
        };

        "KTimer/CancelBeforeAndAfterReset"_test = []
        {
            auto timer = MakeTimer();
            KSynchronizer done;
            for (bool resetFirst : {true, false})
            {
                if (!resetFirst) { timer->Reuse(); }
                auto start = std::chrono::steady_clock::now();
                timer->StartTimer(delay, nullptr, done);
                std::this_thread::sleep_for(std::chrono::milliseconds(delay / 2));
                if (resetFirst) { timer->ResetTimer(delay); }
                timer->Cancel();
                if (!resetFirst) { timer->ResetTimer(delay); }
                expect(done.WaitForCompletion() == ktl::status::cancelled) << fatal;
                expect(ElapsedMilliseconds(start) <= delay);
            }
        };

        "KTimer/DerivedTimerCallbacks"_test = []
        {
            TestTimer::SPtr timer;
            expect(ktl::status::succeeded(TestTimer::Create(timer, KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST))) << fatal;
            KSynchronizer done;
            auto start = std::chrono::steady_clock::now();
            timer->StartTimer(delay, nullptr, done);
            expect(done.WaitForCompletion() == ktl::status::success) << fatal;
            auto elapsed = ElapsedMilliseconds(start);
            expect(elapsed >= delay - resolution && elapsed <= delay + resolution + AllowedTimerOverhead(delay)) << elapsed;
            expect(timer->TestOnStartWasCalled && timer->TestUnsafeOnTimerFiringWasCalled && !timer->TestOnCancelWasCalled);
            timer->Reuse();
            timer->StartTimer(delay, nullptr, done);
            std::this_thread::sleep_for(std::chrono::milliseconds(delay / 2));
            expect(timer->Status() == ktl::status::pending);
            timer->Cancel();
            expect(done.WaitForCompletion() == ktl::status::cancelled);
            expect(timer->TestOnStartWasCalled && !timer->TestUnsafeOnTimerFiringWasCalled && timer->TestOnCancelWasCalled);
        };
    };
}
