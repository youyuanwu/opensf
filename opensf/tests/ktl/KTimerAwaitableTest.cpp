#include <cstdio>
#include <latch>
#include <thread>
#include <utility>
#include <vector>
#include <unistd.h>

#define KCo$ForceTaskFrameAllocationFailure
#define KCo$ForceAwaitableTFrameAllocationFailure
static thread_local bool _g_ForceTaskFrameAllocationFailure = false;
static thread_local bool _g_ForceAwaitableTFrameAllocationFailure = false;

#include <ktl.h>
#include <KTpl.h>

static ktl::Awaitable<int> StartAwaitable()
{
    co_return 42;
}

static ktl::Task StartTask()
{
    // An immediately returning Task can have its entire frame elided.
    co_await StartAwaitable();
}

static bool CheckFrameAllocationFailure()
{
    _g_ForceTaskFrameAllocationFailure = true;
    auto task = StartTask();
    _g_ForceTaskFrameAllocationFailure = false;
    _g_ForceAwaitableTFrameAllocationFailure = true;
    auto result = StartAwaitable();
    _g_ForceAwaitableTFrameAllocationFailure = false;
    try
    {
        result.await_resume();
    }
    catch (ktl::FrameNotBoundException const &)
    {
        return !task.IsTaskStarted() && StartTask().IsTaskStarted() && ktl::SyncAwait(StartAwaitable()) == 42;
    }
    return false;
}

// Observe the saved frames without depending on debug symbols in the test binary.
struct FrameRecorder final : ktl::ExceptionDebugInfoProvider
{
    std::vector<DWORD64> frames;
    void AcquireLock() noexcept override {}
    void ReleaseLock() noexcept override {}
    HANDLE process = nullptr;
    BOOL UnsafeSymInitialize(HANDLE id, PCSTR, BOOL) noexcept override
    {
        process = id;
        return TRUE;
    }
    BOOL UnsafeSymFromAddr(HANDLE id, DWORD64 address, PDWORD64, PSYMBOL_INFO) noexcept override
    {
        KInvariant(id == process);
        frames.push_back(address);
        return FALSE;
    }
    BOOL UnsafeSymGetLineFromAddr64(HANDLE, DWORD64, PDWORD, PIMAGEHLP_LINE64) noexcept override { return FALSE; }
};

static bool CheckExceptionCopy()
{
    using ktl::Exception;
    FrameRecorder recorder;
    KDynStringA text(KtlSystem::GlobalNonPagedAllocator());
    Exception original(STATUS_CANCELLED, Exception(STATUS_INVALID_PARAMETER));
    Exception::SetDebugInfoProvider(recorder);
    bool formatted = original.ToString(text);
    auto frames = std::exchange(recorder.frames, {});
    Exception copy(original);
    original = Exception(STATUS_SUCCESS);
    original = copy;
    auto const & alias = original;
    original = alias;
    Exception moved(std::move(original));
    formatted = formatted && moved.ToString(text);
    Exception::ClearDebugInfoProvider();
    ULONG position = 0;
    formatted = formatted && moved.ToString(text) && text.Search(KStringViewA(" Line(0)"), position);
    auto inner = moved.GetInnerException<Exception>();
    return formatted && recorder.process == reinterpret_cast<HANDLE>(getpid()) &&
        !frames.empty() && recorder.frames == frames &&
        moved.GetStatus() == STATUS_CANCELLED && inner && inner->GetStatus() == STATUS_INVALID_PARAMETER;
}

static bool CheckCompletionSource()
{
    using Source = ktl::AwaitableCompletionSource<int>;
    Source::SPtr source;
    if (!NT_SUCCESS(Source::Create(KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, source)))
    {
        return false;
    }

    auto pending = source->GetAwaitable();
    std::latch start(2);
    bool first = false;
    std::thread writer([&] {
        start.arrive_and_wait();
        first = source->TrySetResult(1);
    });
    start.arrive_and_wait();
    bool second = source->TrySetResult(2);
    writer.join();
    return first != second && source->IsCompleted() && !source->TrySetCanceled() &&
        ktl::SyncAwait(std::move(pending)) == (first ? 1 : 2);
}

static bool CheckTimerReuse()
{
    KTimer::SPtr timer;
    if (!NT_SUCCESS(KTimer::Create(timer, KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST)))
    {
        return false;
    }

    KSynchronizer done;
    timer->StartTimer(0, nullptr, done);
    if (done.WaitForCompletion() != STATUS_SUCCESS || timer->ResetTimer(1)) { return false; }

    timer->Reuse();
    timer->StartTimer(60000, nullptr, done);
    BOOLEAN completed = FALSE;
    if (done.WaitForCompletion(10, &completed) != STATUS_IO_TIMEOUT || completed) { return false; }
    if (!timer->ResetTimer(1))
    {
        timer->Cancel();
        done.WaitForCompletion();
        return false;
    }
    if (done.WaitForCompletion() != STATUS_SUCCESS) { return false; }

    for (unsigned i = 0; i < 64; ++i)
    {
        timer->Reuse();
        timer->StartTimer(60000, nullptr, done);
        if (!timer->ResetTimer(1))
        {
            timer->Cancel();
            done.WaitForCompletion();
            return false;
        }
        timer->Cancel();
        auto status = done.WaitForCompletion();
        if (status != STATUS_CANCELLED && status != STATUS_SUCCESS) { return false; }
    }

    timer->Reuse();
    timer->StartTimer(60000, nullptr, done);
    if (!timer->ResetTimer(0))
    {
        timer->Cancel();
        done.WaitForCompletion();
        return false;
    }
    if (done.WaitForCompletion() != STATUS_SUCCESS) { return false; }

    timer->Reuse();
    timer->StartTimer(60000, nullptr, done);
    timer->Cancel();
    return done.WaitForCompletion() == STATUS_CANCELLED;
}

class BlockingTimer final : public KTimer
{
public:
    KEvent entered;
    KEvent release;

private:
    void UnsafeOnTimerFiring() override
    {
        entered.SetEvent();
        release.WaitUntilSet();
        KTimer::UnsafeOnTimerFiring();
    }
};

static bool CheckIndependentExpirations()
{
    auto & allocator = KtlSystem::GlobalNonPagedAllocator();
    KSharedPtr<BlockingTimer> first = _new(KTL_TAG_TEST, allocator) BlockingTimer();
    KTimer::SPtr second;
    if (!first || !NT_SUCCESS(first->Status()) ||
        !NT_SUCCESS(KTimer::Create(second, allocator, KTL_TAG_TEST))) { return false; }

    KSynchronizer firstDone, secondDone;
    first->StartTimer(1, nullptr, firstDone);
    bool entered = first->entered.WaitUntilSet(5000);
    second->StartTimer(1, nullptr, secondDone);
    BOOLEAN completed = FALSE;
    auto status = secondDone.WaitForCompletion(2000, &completed);
    first->release.SetEvent();
    if (!completed) { secondDone.WaitForCompletion(); }
    auto firstStatus = firstDone.WaitForCompletion();
    return entered && completed && status == STATUS_SUCCESS && firstStatus == STATUS_SUCCESS;
}

int main()
{
    NTSTATUS status = KtlSystem::Initialize();
    if (!NT_SUCCESS(status))
    {
        std::fprintf(stderr, "KtlSystem::Initialize failed: %#x\n", static_cast<ULONG>(status));
        return 1;
    }

    status = ktl::SyncAwait(KTimer::StartTimerAsync(
        KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, 10, nullptr));
    bool timers = CheckTimerReuse();
    bool independent = CheckIndependentExpirations();
    bool completed = CheckCompletionSource();
    bool frames = CheckFrameAllocationFailure();
    bool exceptions = CheckExceptionCopy();
    KtlSystem::Shutdown();
    if (status != STATUS_SUCCESS || !timers || !independent)
    {
        std::fprintf(stderr, "KTimer await status: %#x, reset/cancel/reuse: %d, independent expirations: %d\n",
            static_cast<ULONG>(status), timers, independent);
        return 1;
    }
    if (!completed)
    {
        std::fprintf(stderr, "Competing completions did not publish exactly one result\n");
        return 1;
    }
    if (!frames || !exceptions)
    {
        std::fprintf(stderr, "KTL frame allocation: %d, exception copy: %d\n", frames, exceptions);
        return 1;
    }
    return 0;
}
