// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

export module opensf.ktl.core;
import std;
export import opensf.ktl.collections;
export import :channel;

// The full runtime defines the derived system and controls heap shutdown.
export extern "C++" { class KtlSystemBase; }

export namespace ktl
{
    // Only for invariants that must verify the calling thread owns the lock.
    class TrackedMutex
    {
    public:
        void lock();
        bool try_lock();
        void unlock();
        bool owned_by_current_thread() const noexcept;

    private:
        std::mutex mutex_;
        std::atomic<std::thread::id> owner_{};
    };
}

export {

class KEvent : public KObject<KEvent>
{
public:
    static constexpr std::uint32_t Infinite = 0xFFFFFFFF;

    KEvent(bool IsManualReset = true, bool InitialState = false);
    ~KEvent();
    KEvent(KEvent const&) = delete;
    KEvent& operator=(KEvent const&) = delete;

    void SetEvent();
    void ResetEvent();
    bool WaitUntilSet(std::uint32_t TimeoutInMilliseconds = Infinite);
    bool WaitUntil(std::chrono::steady_clock::time_point deadline);

private:
    std::mutex _mutex;
    std::condition_variable _cond;
    unsigned _waiters = 0;
    bool const _manual;
    bool _signaled;
    bool _closed = false;
};

class KAutoResetEvent : public KEvent
{
public:
    KAutoResetEvent() : KEvent(false) {}
};

class KtlSystemCore : public KObject<KtlSystemCore>
{
public:
    virtual ~KtlSystemCore() = 0;
    virtual KAllocator& NonPagedAllocator() = 0;
    virtual KAllocator& PagedAllocator() = 0;
    virtual KAllocator& PageAlignedRawAllocator() = 0;
    virtual void SetEnableAllocationCounters(bool ToEnabled) = 0;
};

class KtlCoreAllocator : public KAllocator
{
public:
    KtlCoreAllocator(KtlSystemBase* system);
    virtual ~KtlCoreAllocator();

    void* Alloc(std::size_t size) override;
    KtlSystem& GetKtlSystem() override;
#if DBG
    std::uint64_t GetTotalAllocations() override { return _TotalAllocations.load(); }
#endif

protected:
    void HeapWentEmptyNotification();
    std::mutex _ThisLock;
    std::atomic<bool> _IsLocked{false};
#if DBG || defined(TRACK_ALLOCATIONS)
    std::atomic<std::uint64_t> _TotalAllocations{0};
#endif

private:
    friend class KtlSystemBase;

    void SignalWhenEmpty(KEvent& heapEmptyEvent);
    void ClearHeapEmptyEvent();
    bool GetIsLocked();
    virtual void DebugDump() = 0;

    KtlSystem* const _System;
    KEvent* _HeapEmptyEvent;
};

class KtlCoreNonPageAlignedAllocator : public KtlCoreAllocator
{
public:
    explicit KtlCoreNonPageAlignedAllocator(KtlSystemBase* system) : KtlCoreAllocator(system) {}

    void* AllocWithTag(std::size_t size, std::uint32_t tag) override;
    void Free(void* mem) override;
    std::uint64_t GetAllocsRemaining() override;
    void SetEnableAllocationCounters(bool enabled) { _AllocationCountsEnabled = enabled; }

protected:
    void DebugDump() override {}

private:
    std::atomic<bool> _AllocationCountsEnabled{true};
#if DBG || defined(TRACK_ALLOCATIONS)
    struct alignas(16) Preamble
    {
        KListEntry ListEntry;
    };
    KNodeList<Preamble> _AllocatedEntries;
    std::atomic<std::size_t> _TrackedCount{0};
#else
    static constexpr std::size_t BucketCount = 64;
    alignas(16) std::atomic<std::int32_t> _AllocationCounts[BucketCount]{};

    std::atomic<std::int32_t>& Counter(void* address)
    {
        return _AllocationCounts[(reinterpret_cast<std::uintptr_t>(address) >> 4) & (BucketCount - 1)];
    }
#endif
};

class KtlCorePageAlignedAllocator : public KtlCoreAllocator
{
public:
    KtlCorePageAlignedAllocator(KtlSystemBase* system);
    ~KtlCorePageAlignedAllocator() override;

    void* AllocWithTag(std::size_t size, std::uint32_t tag) override;
    void Free(void* mem) override;
    std::uint64_t GetAllocsRemaining() override;

protected:
    void DebugDump() override;
    std::atomic<std::int64_t> _AllocationCount{0};
};

class KtlSystemCoreImp : public KtlSystemCore
{
public:
    static KtlSystemCore& GetDefaultKtlSystemCore();
    static KtlSystemCore* TryGetDefaultKtlSystemCore();

    KAllocator& NonPagedAllocator() override;
    KAllocator& PagedAllocator() override;
    KAllocator& PageAlignedRawAllocator() override;
    void SetEnableAllocationCounters(bool ToEnabled) override;

protected:
    KtlCoreNonPageAlignedAllocator _SystemHeap{nullptr};
    KtlCoreNonPageAlignedAllocator* _NonPagedAllocator = nullptr;
    KtlCoreNonPageAlignedAllocator* _PagedAllocator = nullptr;
    KtlCorePageAlignedAllocator* _RawPageAlignedAllocator = nullptr;

    static std::mutex gs_SingletonLock;
    static ktl::StatusCode Create(KtlSystemCoreImp*& resultSystem);

    KtlSystemCoreImp();
    ~KtlSystemCoreImp() override;
};

}

inline KtlSystemCore::~KtlSystemCore() = default;
