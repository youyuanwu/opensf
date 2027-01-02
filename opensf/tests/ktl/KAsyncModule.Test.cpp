import std;
import boost.ut;
import opensf.ktl.async;

namespace
{
    struct GlobalContext final : KAsyncGlobalContext
    {
        explicit GlobalContext(std::uint64_t id) : KAsyncGlobalContext(KActivityId(id)) {}
    };

    struct LockOperation final : KAsyncContextBase
    {
        explicit LockOperation(KAsyncLock& target) : lock(target) {}

        void Run(KAsyncGlobalContext* context)
        {
            SetDefaultSystemThreadPoolUsage(false);
            Start(nullptr, {this, &LockOperation::Finished}, context);
        }

        void OnStart() override
        {
            AcquireLock(lock, {this, &LockOperation::Acquired});
            requested.SetEvent();
        }

        void Acquired(std::uint8_t granted, KAsyncLock& target)
        {
            ownsLock = granted && &target == &lock && IsLockOwner(lock) && IsInApartment();
            activity = GetActivityId().Get();
            acquired.SetEvent();
        }

        bool Finish()
        {
            ReleaseLock(lock);
            return Complete(ktl::status::success);
        }

        void Finished(KAsyncContextBase*, KAsyncContextBase&) { completed.SetEvent(); }

        KAsyncLock& lock;
        KAutoResetEvent requested, acquired, completed;
        bool ownsLock = false;
        std::uint64_t activity = 0;
    };
}

void CheckAsyncContextLock()
{
    using boost::ut::expect;
    using boost::ut::fatal;

    auto& allocator = KtlSystem::GlobalNonPagedAllocator();
    KAsyncLock lock;
    KSharedPtr<LockOperation> first = new (KTL_TAG_TEST, allocator) LockOperation(lock);
    KSharedPtr<LockOperation> second = new (KTL_TAG_TEST, allocator) LockOperation(lock);
    KAsyncGlobalContext::SPtr context = new (KTL_TAG_TEST, allocator) GlobalContext(42);
    expect(first && second && context) << fatal;

    first->Run(context.RawPtr());
    context.Reset();
    expect(first->acquired.WaitUntilSet(5000) && first->ownsLock && first->activity == 42) << fatal;
    second->Run(nullptr);
    expect(second->requested.WaitUntilSet(5000)) << fatal;
    expect(second->Status() == ktl::status::pending && !second->acquired.WaitUntilSet(0)) << fatal;
    expect(first->Finish() && first->completed.WaitUntilSet(5000)) << fatal;
    expect(second->acquired.WaitUntilSet(5000) && second->ownsLock) << fatal;
    expect(second->Finish() && second->completed.WaitUntilSet(5000)) << fatal;

    first->Reuse();
    expect(first->Status() == K_STATUS_NOT_STARTED);
    first->Run(nullptr);
    expect(first->acquired.WaitUntilSet(5000) && first->ownsLock && first->activity == 0) << fatal;
    expect(first->Finish() && first->completed.WaitUntilSet(5000)) << fatal;
    expect(first->Status() == ktl::status::success);
}
