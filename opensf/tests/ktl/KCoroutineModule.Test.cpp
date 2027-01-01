import std;
import boost.ut;
import opensf.ktl.coroutines;

using boost::ut::expect;
using boost::ut::fatal;

namespace
{
    ktl::Awaitable<int> StartAwaitable()
    {
        co_return 42;
    }

    ktl::Task StartTask()
    {
        // An immediately returning Task can have its entire frame elided.
        co_await StartAwaitable();
    }

    ktl::Awaitable<int> Suspended(int value)
    {
        co_await std::suspend_always{};
        co_return value;
    }
}

void CheckFrameAllocationFailure()
{
    ktl::KCoLock lock(KtlSystem::GetDefaultKtlSystem());
    ktl::coroutine_test::failTaskAllocation = true;
    auto task = StartTask();
    ktl::coroutine_test::failAwaitableAllocation = true;
    auto result = StartAwaitable();
    auto acquisition = lock.AcquireAsync();

    bool workerStarted = false;
    std::thread worker([&] {
        workerStarted = StartTask().IsTaskStarted() && ktl::SyncAwait(StartAwaitable()) == 42;
    });
    worker.join();
    ktl::coroutine_test::failAwaitableAllocation = false;
    ktl::coroutine_test::failTaskAllocation = false;

    expect(!task.IsTaskStarted() && !result && !acquisition) << fatal;
    expect(workerStarted);
    try
    {
        result.await_resume();
        expect(false) << fatal;
    }
    catch (ktl::FrameNotBoundException const &)
    {
        expect(result.IsExceptionCompletion());
    }
    expect(StartTask().IsTaskStarted() && ktl::SyncAwait(StartAwaitable()) == 42);
    ktl::SyncAwait(lock.AcquireAsync());
    expect(lock.Release());
}

void CheckEitherReady()
{
    auto& system = KtlSystem::GetDefaultKtlSystem();
    auto first = Suspended(1);
    auto second = Suspended(2);
    auto either = ktl::EitherReady(system, first, second);
    expect(!either.IsReady()) << fatal;
    second._myHandle.resume();
    ktl::SyncAwait(either);
    expect(!first.IsReady() && !first.GetState().IsCalloutOnFinalHeld()) << fatal;
    expect(ktl::SyncAwait(second) == 2);
    ktl::SyncAwait(ktl::EitherReady(system, first, second));
    first._myHandle.resume();
    expect(ktl::SyncAwait(first) == 1);
}
