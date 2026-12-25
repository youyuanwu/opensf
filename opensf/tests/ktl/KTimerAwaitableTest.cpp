#include <cstdio>
#include <ktl.h>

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
    KtlSystem::Shutdown();
    if (status != STATUS_SUCCESS)
    {
        std::fprintf(stderr, "KTimer::StartTimerAsync failed: %#x\n", static_cast<ULONG>(status));
        return 1;
    }
    return 0;
}
