#include <cstdio>
#include <latch>

#define KCo$ForceTaskFrameAllocationFailure
#define KCo$ForceAwaitableTFrameAllocationFailure
static thread_local bool _g_ForceTaskFrameAllocationFailure = false;
static thread_local bool _g_ForceAwaitableTFrameAllocationFailure = false;

#include <ktl.h>
#include <KTpl.h>

import std;
import opensf.os.process;

static ktl::Awaitable<int> StartAwaitable()
{
    co_return 42;
}

static ktl::Task StartTask()
{
    // An immediately returning Task can have its entire frame elided.
    co_await StartAwaitable();
}

static ktl::Awaitable<int> ThrowAfterResume()
{
    co_await ktl::CorHelper::ThreadPoolThread(KtlSystem::GetDefaultKtlSystem().DefaultThreadPool());
    throw ktl::Exception(STATUS_CANCELLED);
}

static void CheckAwaitableException()
{
    try
    {
        ktl::SyncAwait(ThrowAfterResume());
        KInvariant(false);
    }
    catch (ktl::Exception const& error)
    {
        KInvariant(error.GetStatus() == STATUS_CANCELLED);
    }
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
    std::vector<void*> frames;
    std::uint32_t process = 0;
    unsigned initializations = 0;
    void Initialize(std::uint32_t id) noexcept override
    {
        process = id;
        ++initializations;
    }
    Frame Resolve(void* address) noexcept override
    {
        KInvariant(process == opensf::os::process_id());
        frames.push_back(address);
        return {};
    }
};

static bool CheckExceptionCopy()
{
    using ktl::Exception;
    FrameRecorder recorder;
    KDynStringA text(KtlSystem::GlobalNonPagedAllocator());
    Exception original(STATUS_CANCELLED, Exception(STATUS_INVALID_PARAMETER));
    Exception::SetDebugInfoProvider(recorder);
    bool formatted = original.ToString(text) &&
        text.AsView() == "***** Exception *****\n***** Nested Exception *****\n";
    auto frames = std::exchange(recorder.frames, {});
    Exception copy(original);
    original = Exception(STATUS_SUCCESS);
    original = copy;
    auto const & alias = original;
    original = alias;
    Exception moved(std::move(original));
    formatted = formatted && moved.ToString(text);
    Exception::ClearDebugInfoProvider();
    std::uint32_t position = 0;
    formatted = formatted && moved.ToString(text) && text.Search(KStringViewA(" Line(0)"), position);
    auto inner = moved.GetInnerException<Exception>();
    return formatted && recorder.initializations == 1 &&
        !frames.empty() && recorder.frames == frames &&
        moved.GetStatus() == STATUS_CANCELLED && inner && inner->GetStatus() == STATUS_INVALID_PARAMETER;
}

static void CheckExceptionFormatting()
{
    struct Provider final : ktl::ExceptionDebugInfoProvider
    {
        unsigned initializations = 0;
        unsigned lookups = 0;
        void Initialize(std::uint32_t) noexcept override { ++initializations; }
        Frame Resolve(void*) noexcept override
        {
            KInvariant(initializations == 1);
            switch (++lookups)
            {
            case 1: return {"ktl::Exception::Exception(int)"};
            case 2: return {"Read", "store.cpp", 42};
            default: return {"Worker"};
            }
        }
    } provider;

    ktl::Exception ex(STATUS_CANCELLED);
    ktl::Exception::SetDebugInfoProvider(provider);
    std::latch start(2);
    KDynStringA first, second;
    auto format = [&](KDynStringA& text)
    {
        start.arrive_and_wait();
        KInvariant(ex.ToString(text, "\r\n"));
    };
    std::thread worker([&] { format(first); });
    format(second);
    worker.join();
    ktl::Exception::ClearDebugInfoProvider();
    KInvariant(provider.initializations == 1);
    auto a = first.AsView();
    auto b = second.AsView();
    if (b.contains("store.cpp")) { std::swap(a, b); }
    KInvariant(a.starts_with("***** Exception *****\r\nstore.cpp!Read Line(42)\r\n"));
    KInvariant(b.starts_with("***** Exception *****\r\n!Worker Line(0)\r\n"));
    KInvariant(!a.contains("ktl::Exception") && !b.contains("store.cpp"));
}

static bool CheckCompletionSource()
{
    using Source = ktl::AwaitableCompletionSource<int>;
    Source::SPtr source;
    if (!ktl::status::succeeded(Source::Create(KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, source)))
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
    if (!ktl::status::succeeded(KTimer::Create(timer, KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST)))
    {
        return false;
    }

    KSynchronizer done;
    timer->StartTimer(0, nullptr, done);
    if (done.WaitForCompletion() != STATUS_SUCCESS || timer->ResetTimer(1)) { return false; }

    timer->Reuse();
    timer->StartTimer(60000, nullptr, done);
    bool completed = true;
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
    completed = false;
    return done.WaitForCompletion(KEvent::Infinite, &completed) == STATUS_CANCELLED && completed;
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
    if (!first || !ktl::status::succeeded(first->Status()) ||
        !ktl::status::succeeded(KTimer::Create(second, allocator, KTL_TAG_TEST))) { return false; }

    KSynchronizer firstDone, secondDone;
    first->StartTimer(1, nullptr, firstDone);
    bool entered = first->entered.WaitUntilSet(5000);
    second->StartTimer(1, nullptr, secondDone);
    bool completed = false;
    auto status = secondDone.WaitForCompletion(2000, &completed);
    first->release.SetEvent();
    if (!completed) { secondDone.WaitForCompletion(); }
    auto firstStatus = firstDone.WaitForCompletion();
    return entered && completed && status == STATUS_SUCCESS && firstStatus == STATUS_SUCCESS;
}

int main()
{
    ktl::StatusCode status = KtlSystem::Initialize();
    if (!ktl::status::succeeded(status))
    {
        std::fprintf(stderr, "KtlSystem::Initialize failed: %#x\n", static_cast<std::uint32_t>(status));
        return 1;
    }

    status = ktl::SyncAwait(KTimer::StartTimerAsync(
        KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, 10, nullptr));
    bool timers = CheckTimerReuse();
    bool independent = CheckIndependentExpirations();
    bool completed = CheckCompletionSource();
    bool frames = CheckFrameAllocationFailure();
    CheckAwaitableException();
    bool exceptions = CheckExceptionCopy();
    CheckExceptionFormatting();
    KtlSystem::Shutdown();
    if (status != STATUS_SUCCESS || !timers || !independent)
    {
        std::fprintf(stderr, "KTimer await status: %#x, reset/cancel/reuse: %d, independent expirations: %d\n",
            static_cast<std::uint32_t>(status), timers, independent);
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
