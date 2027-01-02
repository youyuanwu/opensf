import std;
import boost.ut;
import opensf.ktl.service;

using boost::ut::expect;
using boost::ut::fatal;

void CheckAsyncEventWait()
{
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    KAsyncEvent event(true);
    KAsyncEvent::WaitContext::SPtr first, second;
    expect(ktl::status::succeeded(event.CreateWaitContext(KTL_TAG_TEST, allocator, first))) << fatal;
    expect(ktl::status::succeeded(event.CreateWaitContext(KTL_TAG_TEST, allocator, second))) << fatal;

    KSynchronizer done;
    first->StartWaitUntilSet(nullptr, done);
    auto pending = second->StartWaitUntilSetAsync(nullptr);
    bool completed = true;
    expect(done.WaitForCompletion(0, &completed) == ktl::status::io_timeout && !completed);
    event.SetEvent();
    expect(done.WaitForCompletion(5000) == ktl::status::success) << fatal;
    expect(ktl::SyncAwait(pending) == ktl::status::success && event.IsSignaled()) << fatal;

    event.ResetEvent();
    event.ChangeMode(false);
    event.SetEvent();
    first->Reuse();
    expect(ktl::SyncAwait(first->StartWaitUntilSetAsync(nullptr)) == ktl::status::success) << fatal;
    expect(!event.IsSignaled() && !event.IsManualResetMode());

    second->Reuse();
    second->StartWaitUntilSet(nullptr, done);
    second->Cancel();
    expect(done.WaitForCompletion(5000) == ktl::status::cancelled) << fatal;
    expect(event.CountOfWaiters() == 0);
}

namespace
{
    struct Service final : KAsyncServiceBase
    {
        using KAsyncServiceBase::CompleteOpen;
        KEvent opening;
        std::atomic<unsigned> closes{0};

        void OnServiceOpen() override { opening.SetEvent(); }
        void OnServiceClose() override
        {
            ++closes;
            CompleteClose(ktl::status::success);
        }
    };

    ktl::Awaitable<ktl::StatusCode> Run(auto& awaiter)
    {
        co_return co_await awaiter;
    }
}

void CheckCloseDuringOpen(ktl::StatusCode openStatus)
{
    using ktl::kservice::OpenAwaiter;
    using ktl::kservice::CloseAwaiter;
    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    KSharedPtr<Service> service = new (KTL_TAG_TEST, allocator) Service();
    expect(service && ktl::status::succeeded(service->Status())) << fatal;
    OpenAwaiter::SPtr open;
    CloseAwaiter::SPtr close;
    expect(OpenAwaiter::Create(allocator, KTL_TAG_TEST, *service, open) == ktl::status::success) << fatal;
    expect(CloseAwaiter::Create(allocator, KTL_TAG_TEST, *service, close) == ktl::status::success) << fatal;

    // An unopened service rejects close synchronously, without a callback.
    expect(ktl::SyncAwait(Run(*close)) == ktl::status::unsuccessful) << fatal;
    close->Reuse(*service, nullptr, nullptr);
    auto opened = Run(*open);
    expect(service->opening.WaitUntilSet(5000)) << fatal;
    auto closed = Run(*close);
    expect(!opened.IsReady() && !closed.IsReady() && service->closes == 0) << fatal;
    expect(service->CompleteOpen(openStatus)) << fatal;
    expect(ktl::SyncAwait(opened) == openStatus);
    expect(ktl::SyncAwait(closed) == openStatus);
    expect(service->closes == (openStatus == ktl::status::success ? 1u : 0u));
}
