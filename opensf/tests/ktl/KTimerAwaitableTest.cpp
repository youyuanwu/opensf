#include <cstdio>
#include <latch>
#include <thread>
#include <utility>
#include <vector>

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
    BOOL UnsafeSymInitialize(HANDLE, PCSTR, BOOL) noexcept override { return TRUE; }
    BOOL UnsafeSymFromAddr(HANDLE, DWORD64 address, PDWORD64, PSYMBOL_INFO) noexcept override
    {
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
    auto inner = moved.GetInnerException<Exception>();
    return formatted && !frames.empty() && recorder.frames == frames &&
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
        ktl::SyncAwait(Ktl::Move(pending)) == (first ? 1 : 2);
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
    bool completed = CheckCompletionSource();
    bool frames = CheckFrameAllocationFailure();
    bool exceptions = CheckExceptionCopy();
    KtlSystem::Shutdown();
    if (status != STATUS_SUCCESS)
    {
        std::fprintf(stderr, "KTimer::StartTimerAsync failed: %#x\n", static_cast<ULONG>(status));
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
