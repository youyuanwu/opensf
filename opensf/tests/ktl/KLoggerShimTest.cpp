#include "KtlLogShimKernel.h"

import std;

static void CheckIdOrder()
{
    // Data2 outweighs Data1 in the first native word; the second word breaks ties.
    opensf::guid first{2, 0, 0, {0xff}};
    opensf::guid second{1, 1, 0, {0}};
    opensf::guid third{1, 1, 0, {1}};
    KInvariant(ktl::log::compare_ids(first, second) < 0);
    KInvariant(ktl::log::compare_ids(third, second) > 0);
    KInvariant(ktl::log::compare_ids(first, first) == 0);
}

static void CheckManager(KAllocator& allocator)
{
    KtlLogManager::SPtr manager;
#ifdef UDRIVER
    KInvariant(FileObjectTable::CreateAndRegisterOverlayManager(allocator, KTL_TAG_TEST) == ktl::status::success);
    auto status = KtlLogManager::CreateDriver(KTL_TAG_TEST, allocator, manager);
#else
    auto status = KtlLogManager::CreateInproc(KTL_TAG_TEST, allocator, manager);
#endif
    KInvariant(ktl::status::succeeded(status) && manager);
    KInvariant(ktl::SyncAwait(manager->OpenLogManagerAsync(nullptr)) == ktl::status::success);
    {
        KtlLogManager::AsyncConfigureContext::SPtr query;
        KInvariant(manager->CreateAsyncConfigureContext(query) == ktl::status::success);
        KSynchronizer done;
        KBuffer::SPtr buffer;
        std::uint32_t result = 0;
        query->StartConfigure(KtlLogManager::QueryMemoryThrottleUsage, nullptr, result, buffer, nullptr, done);
        KInvariant(done.WaitForCompletion() == ktl::status::success);

        // The client and both shims must agree on the original query payload.
        using Usage = KtlLogManager::MemoryThrottleUsage;
        static_assert(sizeof(Usage) == 96 && offsetof(Usage, IsUnderMemoryPressure) == 88);
        KInvariant(buffer && buffer->QuerySize() == sizeof(Usage));
        auto const& usage = *static_cast<Usage const*>(buffer->GetBuffer());
        KInvariant(usage.CurrentAllocations == 0 && usage.IsUnderMemoryPressure == 0);
        KInvariant(usage.ConfiguredLimits.SharedLogThrottleLimit ==
                   KtlLogManager::MemoryThrottleLimits::_DefaultSharedLogThrottleLimit);
    }
    KInvariant(ktl::SyncAwait(manager->CloseLogManagerAsync(nullptr)) == ktl::status::success);
    manager.Reset();
#ifdef UDRIVER
    KInvariant(FileObjectTable::StopAndUnregisterOverlayManager(allocator) == ktl::status::success);
#endif
}

int main()
{
    CheckIdOrder();
    KInvariant(KtlSystem::Initialize() == ktl::status::success);
    CheckManager(KtlSystem::GlobalNonPagedAllocator());
    KtlSystem::Shutdown();
}
