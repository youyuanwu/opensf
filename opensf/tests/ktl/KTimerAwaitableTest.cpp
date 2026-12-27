#include <cstdio>
#include <latch>
#include <thread>
#include <ktl.h>
#include <KTpl.h>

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
    return 0;
}
