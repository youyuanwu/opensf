import std;
import opensf.ktl.tasks;
import opensf.ktl.timer;
import opensf.os.process;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

void CheckFrameAllocationFailure();
void CheckEitherReady();

static ktl::Awaitable<int> ThrowAfterResume()
{
    co_await ktl::CorHelper::ThreadPoolThread(KtlSystem::GetDefaultKtlSystem().DefaultThreadPool());
    throw ktl::Exception(ktl::status::cancelled);
}

static void CheckAwaitableException()
{
    try
    {
        ktl::SyncAwait(ThrowAfterResume());
        expect(false) << fatal;
    }
    catch (ktl::Exception const& error)
    {
        expect(error.GetStatus() == ktl::status::cancelled) << fatal;
    }
}

// Observe the saved frames without depending on debug symbols in the test binary.
struct FrameRecorder final : ktl::ExceptionDebugInfoProvider
{
    std::vector<void*> frames;
    std::uint32_t process = 0;
    unsigned initializations = 0;
    bool valid = true;
    void Initialize(std::uint32_t id) noexcept override
    {
        process = id;
        ++initializations;
    }
    Frame Resolve(void* address) noexcept override
    {
        valid = valid && process == opensf::os::process_id();
        frames.push_back(address);
        return {};
    }
};

static bool CheckExceptionCopy()
{
    using ktl::Exception;
    FrameRecorder recorder;
    KDynStringA text(KtlSystem::GlobalNonPagedAllocator());
    Exception original(ktl::status::cancelled, Exception(ktl::status::invalid_parameter));
    Exception::SetDebugInfoProvider(recorder);
    bool formatted = original.ToString(text) &&
        text.AsView() == "***** Exception *****\n***** Nested Exception *****\n";
    auto frames = std::exchange(recorder.frames, {});
    Exception copy(original);
    original = Exception(ktl::status::success);
    original = copy;
    auto const & alias = original;
    original = alias;
    Exception moved(std::move(original));
    formatted = formatted && moved.ToString(text);
    Exception::ClearDebugInfoProvider();
    std::uint32_t position = 0;
    formatted = formatted && moved.ToString(text) && text.Search(KStringViewA(" Line(0)"), position);
    auto inner = moved.GetInnerException<Exception>();
    return formatted && recorder.valid && recorder.initializations == 1 &&
        !frames.empty() && recorder.frames == frames &&
        moved.GetStatus() == ktl::status::cancelled && inner && inner->GetStatus() == ktl::status::invalid_parameter;
}

static void CheckExceptionFormatting()
{
    struct Provider final : ktl::ExceptionDebugInfoProvider
    {
        unsigned initializations = 0;
        unsigned lookups = 0;
        bool valid = true;
        void Initialize(std::uint32_t) noexcept override { ++initializations; }
        Frame Resolve(void*) noexcept override
        {
            valid = valid && initializations == 1;
            switch (++lookups)
            {
            case 1: return {"ktl::Exception::Exception(int)"};
            case 2: return {"Read", "store.cpp", 42};
            default: return {"Worker"};
            }
        }
    } provider;

    ktl::Exception ex(ktl::status::cancelled);
    ktl::Exception::SetDebugInfoProvider(provider);
    std::latch start(2);
    KDynStringA first, second;
    auto format = [&](KDynStringA& text)
    {
        start.arrive_and_wait();
        return ex.ToString(text, "\r\n");
    };
    bool firstFormatted = false;
    std::thread worker([&] { firstFormatted = format(first); });
    bool secondFormatted = format(second);
    worker.join();
    ktl::Exception::ClearDebugInfoProvider();
    expect(firstFormatted && secondFormatted && provider.valid && provider.initializations == 1) << fatal;
    auto a = first.AsView();
    auto b = second.AsView();
    if (b.contains("store.cpp")) { std::swap(a, b); }
    expect(a.starts_with("***** Exception *****\r\nstore.cpp!Read Line(42)\r\n")) << fatal;
    expect(b.starts_with("***** Exception *****\r\n!Worker Line(0)\r\n")) << fatal;
    expect(!a.contains("ktl::Exception") && !b.contains("store.cpp")) << fatal;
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
    auto another = source->GetAwaitable();
    std::latch start(2);
    bool first = false;
    std::thread writer([&] {
        start.arrive_and_wait();
        first = source->TrySetResult(1);
    });
    start.arrive_and_wait();
    bool second = source->TrySetResult(2);
    writer.join();
    auto late = source->GetAwaitable();
    bool completed = source->IsCompleted() && !source->TrySetCanceled();
    source.Reset();
    auto a = ktl::SyncAwait(pending);
    auto b = ktl::SyncAwait(another);
    auto c = ktl::SyncAwait(late);
    return first != second && completed && a == (first ? 1 : 2) && b == a && c == a;
}

static void CheckCompletionFailures()
{
    using Source = ktl::AwaitableCompletionSource<>;
    Source::SPtr source;
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    expect(ktl::status::succeeded(Source::Create(allocator, KTL_TAG_TEST, source))) << fatal;
    auto pending = source->GetAwaitable();
    source->SetException(ktl::Exception(ktl::status::io_timeout, ktl::Exception(ktl::status::cancelled)));
    expect(source->IsExceptionSet() && !source->TrySet());
    auto late = source->GetAwaitable();
    for (auto* result : {&pending, &late})
    {
        try
        {
            ktl::SyncAwait(*result);
            expect(false) << fatal;
        }
        catch (ktl::Exception const& error)
        {
            expect(error.GetStatus() == ktl::status::io_timeout);
            auto saved = ktl::Exception::ToException(result->GetExceptionHandle());
            auto inner = saved.GetInnerException<ktl::Exception>();
            expect(inner && inner->GetStatus() == ktl::status::cancelled);
        }
    }

    expect(ktl::status::succeeded(Source::Create(allocator, KTL_TAG_TEST, source))) << fatal;
    auto canceled = source->GetAwaitable();
    source->SetCanceled();
    try
    {
        source->Set();
        expect(false) << fatal;
    }
    catch (ktl::Exception const& error)
    {
        expect(error.GetStatus() == K_STATUS_API_CLOSED);
    }
    try
    {
        ktl::SyncAwait(canceled);
        expect(false) << fatal;
    }
    catch (ktl::Exception const& error)
    {
        expect(error.GetStatus() == ktl::status::cancelled);
    }
}

static void CheckVoidCompletion()
{
    using Source = ktl::AwaitableCompletionSource<void>;
    Source::SPtr source;
    expect(ktl::status::succeeded(Source::Create(KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, source))) << fatal;
    auto pending = source->GetAwaitable();
    expect(!pending.IsReady() && source->GetRefCount() == 2);
    source->Set();
    auto late = source->GetAwaitable();
    expect(late.IsReady() && !source->TrySetCanceled());
    source.Reset();
    ktl::SyncAwait(pending);
    ktl::SyncAwait(late);
    expect(!pending.IsExceptionCompletion() && !late.IsExceptionCompletion());
}

static void CheckCancellationToken()
{
    using Source = ktl::CancellationTokenSource;
    Source::SPtr source;
    expect(ktl::status::succeeded(Source::Create(KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, source))) << fatal;
    auto original = source->Token;
    auto copy = original;
    auto moved = std::move(copy);
    expect(!original.IsCancellationRequested && !copy.IsCancellationRequested && !moved.IsCancellationRequested);

    std::latch start(2);
    ktl::StatusCode observed{};
    std::thread worker([&] {
        start.arrive_and_wait();
        source->Cancel(ktl::status::cancelled);
        observed = source->Status();
    });
    start.arrive_and_wait();
    source->Cancel(ktl::status::io_timeout);
    auto reason = source->Status();
    worker.join();
    source->Cancel(ktl::status::invalid_parameter);
    expect(reason == observed && (reason == ktl::status::cancelled || reason == ktl::status::io_timeout));
    expect(source->IsCancellationRequested && source->Status() == reason);
    source.Reset();
    original.Reset();
    expect(!original.IsCancellationRequested && !copy.IsCancellationRequested && moved.IsCancellationRequested);
    ktl::CancellationToken::None.ThrowIfCancellationRequested();
    try
    {
        moved.ThrowIfCancellationRequested();
        expect(false) << fatal;
    }
    catch (ktl::Exception const& error)
    {
        expect(error.GetStatus() == reason && is_type<ktl::Exception>(&error));
    }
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
    if (done.WaitForCompletion() != ktl::status::success || timer->ResetTimer(1)) { return false; }

    timer->Reuse();
    timer->StartTimer(60000, nullptr, done);
    bool completed = true;
    if (done.WaitForCompletion(10, &completed) != ktl::status::io_timeout || completed) { return false; }
    if (!timer->ResetTimer(1))
    {
        timer->Cancel();
        done.WaitForCompletion();
        return false;
    }
    if (done.WaitForCompletion() != ktl::status::success) { return false; }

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
        if (status != ktl::status::cancelled && status != ktl::status::success) { return false; }
    }

    timer->Reuse();
    timer->StartTimer(60000, nullptr, done);
    if (!timer->ResetTimer(0))
    {
        timer->Cancel();
        done.WaitForCompletion();
        return false;
    }
    if (done.WaitForCompletion() != ktl::status::success) { return false; }

    timer->Reuse();
    timer->StartTimer(60000, nullptr, done);
    timer->Cancel();
    completed = false;
    return done.WaitForCompletion(KEvent::Infinite, &completed) == ktl::status::cancelled && completed;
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
    KSharedPtr<BlockingTimer> first = new (KTL_TAG_TEST, allocator) BlockingTimer();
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
    return entered && completed && status == ktl::status::success && firstStatus == ktl::status::success;
}

namespace
{
    const boost::ut::suite<"KTimerAwaitable"> tests = []
    {
        using boost::ut::operator""_test;
        "KTimerAwaitable/Start"_test = []
        {
            expect(ktl::SyncAwait(KTimer::StartTimerAsync(
                KtlSystem::GlobalNonPagedAllocator(), KTL_TAG_TEST, 10, nullptr)) == ktl::status::success);
        };
        "KTimerAwaitable/TimerReuse"_test = [] { expect(CheckTimerReuse()); };
        "KTimerAwaitable/IndependentExpirations"_test = [] { expect(CheckIndependentExpirations()); };
        "KTimerAwaitable/CompletionSource"_test = [] { expect(CheckCompletionSource()); };
        "KTimerAwaitable/VoidCompletion"_test = [] { CheckVoidCompletion(); };
        "KTimerAwaitable/CompletionFailures"_test = [] { CheckCompletionFailures(); };
        "KTimerAwaitable/CancellationToken"_test = [] { CheckCancellationToken(); };
        "KTimerAwaitable/FrameAllocationFailure"_test = [] { CheckFrameAllocationFailure(); };
        "KTimerAwaitable/EitherReady"_test = [] { CheckEitherReady(); };
        "KTimerAwaitable/AwaitableException"_test = [] { CheckAwaitableException(); };
        "KTimerAwaitable/ExceptionCopy"_test = [] { expect(CheckExceptionCopy()); };
        "KTimerAwaitable/ExceptionFormatting"_test = [] { CheckExceptionFormatting(); };
    };
}
