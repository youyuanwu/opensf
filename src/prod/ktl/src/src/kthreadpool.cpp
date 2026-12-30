/*++

Module Name:

    kthreadpool.cpp

Abstract:

    This file contains the user mode implementation of a KThreadPool object.

Author:

    Norbert P. Kusters (norbertk) 27-Sep-2010

Environment:

    User mode

Notes:

Revision History:
    5/24/13 - Added User Mode (System Pool) Thread Detach support and thread level work queue

--*/

#include "WorkerPool.h"
#include "Common/Global.h"
#include <array>
#include <cerrno>
#include <chrono>
#include <climits>
#include <memory>
#include <semaphore>
#include <thread>
#include <ktl.h>
#include <ktrace.h>

#include <sched.h>
#include <KxmCompletionQueue.h>

#pragma region ** KThreadPool common and default implementation
KThreadPool::KThreadPool()
{
}
 
KThreadPool::~KThreadPool()
{
}

bool KThreadPool::TrySubmit(void (*callback)(void*), void* context)
{
    try
    {
        static auto pool = Common::make_global<opensf::worker_pool>(400);
        pool->post([callback, context] { callback(context); });
        return true;
    }
    catch (std::bad_alloc const&)
    {
        return false;
    }
    catch (std::system_error const&)
    {
        return false;
    }
}
 
ktl::StatusCode
KThreadPool::RegisterIoCompletionCallback(
    /* [in] */ void* Handle,
    /* [in] */ IoCompletionCallback CompletionCallback,
    /* [in][optional] */ void* Context,
    /* [out] */ void** RegistrationContext
    )
{
    static_cast<void>(Handle);
    static_cast<void>(CompletionCallback);
    static_cast<void>(Context);
    static_cast<void>(RegistrationContext);

    return ktl::status::not_supported;
}

void
KThreadPool::UnregisterIoCompletionCallback(
    /* [in][out] */ void* RegistrationContext
    )
{
    static_cast<void>(RegistrationContext);
}

KThreadPool::WorkItem*
KThreadPool::GetLink(
    /* [in] */ WorkItem& WI)
{
    return WI._Link;
}
 
void
KThreadPool::SetLink(
    /* [in][out] */ WorkItem& WI,
    /* [in][optional] */ WorkItem* Link)
{
    WI._Link = Link;
}
 
KThreadPool::WorkItem::WorkItem()
{
    _Link = this;
    _EnqueuerCallerAddress = nullptr;
}
 
KThreadPool::WorkItem::~WorkItem()
{
    KInvariant(_EnqueuerCallerAddress == nullptr);          // WorkItem dtor'd while on ThreadPool queue
}

#pragma optimize( "", off )
_declspec(noinline) void* KThreadPool::WorkItem::Dispatch(WorkItem& WI)
{
    void* enqueuerCallerAddress = WI._EnqueuerCallerAddress;        // For DEBUG: if Execute() fails - this is the ret addr of the enqueuer
    WI._EnqueuerCallerAddress = nullptr;
    WI.Execute();
    return enqueuerCallerAddress;
}
#pragma optimize( "", on )

 
void
KThreadPool::WorkQueue::Insert(/* [in][out] */ KThreadPool::WorkItem& WorkItem)

/*++

Routine Description:

    This routine inserts the given work item into the given queue.

Arguments:

    WorkItem    - Supplies the work item to insert into the queue.

Return Value:

    None.

--*/

{
    // Whenever a work item is not queued up anywhere, it should have its link set to point to itself.
    KInvariant(GetLink(WorkItem) == &WorkItem);

    // When in the queue, at the last position, the 'link field' is NULL.
    SetLink(WorkItem, NULL);

    if (_Back)
    {
        // Set the former last element's link to the new last element.
        SetLink(*_Back, &WorkItem);

    } else {
        // If this is the first insert, then the front pointer points to this new element.
        _Front = &WorkItem;
    }

    // The newly inserted element is the last element.
    _Back = &WorkItem;
}
 
KThreadPool::WorkItem*
KThreadPool::WorkQueue::Remove()

/*++

Routine Description:

    This routine removes the first element from the given thread queue.

Arguments:

    None.

Return Value:

    The work item at the front of the thread queue.

--*/

{
    WorkItem* workItem;

    //
    // The one we want is at the front.
    //

    workItem = _Front;

    //
    // Short circuit here if the queue is empty.
    //

    if (!workItem) {
        return NULL;
    }

    //
    // Set the new front to point to the link.
    //

    _Front = GetLink(*workItem);

    //
    // If the queue is empty then remember to set the back pointer to NULL.
    //

    if (!_Front) {
        _Back = NULL;
    }

    //
    // Set the link to indicate that the work item is not on any queue.
    //

    SetLink(*workItem, workItem);

    return workItem;
}

#pragma endregion ** KThreadPool common and default implementation


#pragma region ** Standard KTL ThreadPool implementation - Used by KAsyncContextBase
namespace
{
    class WorkerAffinity
    {
    public:
        std::uint32_t Capacity = CPU_SETSIZE;

        ktl::StatusCode Load()
        {
            // The kernel requires space for its entire CPU mask, even for a small cpuset.
            for (;;)
            {
                mask.reset(CPU_ALLOC(Capacity));
                if (!mask) { return ktl::status::insufficient_resources; }
                maskSize = CPU_ALLOC_SIZE(Capacity);
                if (sched_getaffinity(0, maskSize, mask.get()) == 0) { return ktl::status::success; }
                if (errno != EINVAL || Capacity > INT_MAX / 2) { return ktl::status::unsuccessful; }
                Capacity *= 2;
            }
        }

        bool Allows(std::uint32_t cpu) const { return CPU_ISSET_S(cpu, maskSize, mask.get()); }

        bool Pin(std::uint32_t cpu)
        {
            CPU_ZERO_S(maskSize, mask.get());
            CPU_SET_S(cpu, maskSize, mask.get());
            return sched_setaffinity(0, maskSize, mask.get()) == 0;
        }

    private:
        std::unique_ptr<cpu_set_t, decltype([](cpu_set_t* p) { CPU_FREE(p); })> mask;
        size_t maskSize = 0;
    };
}

class KThreadPoolStandard : public KThreadPool
{
    K_FORCE_SHARED(KThreadPoolStandard);

public:
    void
    QueueWorkItem(/* [in][out] */ WorkItem& WorkItem, /* [in] */ bool UseCurrentThreadQueue) override;

    void
    Wait() override;

        ktl::StatusCode
        RegisterIoCompletionCallback(
            /* [in] */ void* Handle,
            /* [in] */ IoCompletionCallback CompletionCallback,
            /* [in][optional] */ void* Context,
            /* [out] */ void** RegistrationContext
            ) override;

        void
        UnregisterIoCompletionCallback(/* [in][out] */ void* RegistrationContext) override;

    bool
    IsCurrentThreadOwnedSupported() override    { return true; }

    bool
    IsCurrentThreadOwned() override;

    bool
    SetWorkItemExecutionTimeBound(/* [in] */ std::uint32_t BoundInMilliSeconds) override;

    std::int64_t
    GetWorkItemExecutionTooLongCount() override;

    std::uint32_t
    GetThreadCount() override { return _NumberOfThreads; }

private:
    FAILABLE
    explicit KThreadPoolStandard(std::uint32_t MaximumNumberOfThreads);

    void
    Zero();

    void
    Cleanup();

    ktl::StatusCode
    Initialize(std::uint32_t MaximumNumberOfThreads);

    static constexpr std::uint32_t WorkerLimit = 32;

    struct KPerWorkerThreadState
    {
        KThreadPoolStandard*           ThreadPool;
        KThreadPoolStandard::WorkQueue PerThreadQueue;
    };
    inline static thread_local KPerWorkerThreadState* currentWorker = nullptr;

    void
    ExecuteWorkItem(/* [in] */ WorkItem& Work);

    struct WorkerThreadStartupInfo
    {
        KThreadPoolStandard*    ThreadPool;
        std::binary_semaphore&  ReadyEvent;
        WorkerAffinity&         Affinity;
        std::uint32_t                   Processor;
        bool                    Ready = false;
    };

    static void Worker(/* [in][out] */ WorkerThreadStartupInfo& startup);

    friend KThreadPool;

    std::uint32_t               _NumberOfThreads;
    std::array<std::jthread, WorkerLimit> _Threads;
    std::once_flag _joined;
    std::mutex           _SpinLock;
    std::atomic<std::uint64_t> _WorkItemExecutionTimeBoundInMilliseconds;
    std::atomic<std::int64_t>  _WorkItemExecutionTooLongCount;

    struct HandleRegistrationContext
    {
        KListEntry           ListEntry;
        IoCompletionCallback Callback;
        void*                Context;
    };

    ktl::CompletionQueue _Completions;
    KNodeList<HandleRegistrationContext> _HandleRegistrationList;
};

ktl::StatusCode
KThreadPool::Create(
    /* [out] */ KThreadPool::SPtr& ThreadPool,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ std::uint32_t MaximumNumberOfThreads
    )

/*++

Routine Description:

    This routine creates a new thread pool, passing back a smart pointer to it.

Arguments:

    ThreadPool              - Returns a smart pointer to the newly created thread pool.

    AllocationTag           - Supplies the pool tag for the allocation.

    MaximumNumberOfThreads  - Optional additional limit on the number of dedicated workers.
                              By default, use one per allowed processor, up to 32.

Return Value:

    NTSTATUS

--*/

{
    KThreadPoolStandard* threadPool;
    ktl::StatusCode status;

    threadPool = _new(AllocationTag, Allocator) KThreadPoolStandard(MaximumNumberOfThreads);
    if (!threadPool)
    {
        return ktl::status::insufficient_resources;
    }

    status = threadPool->Status();

    if (!ktl::status::succeeded(status))
    {
        _delete(threadPool);
        return status;
    }

    ThreadPool = threadPool;

    return ktl::status::success;
}
 
KThreadPoolStandard::KThreadPoolStandard(std::uint32_t MaximumNumberOfThreads)
        :   _HandleRegistrationList(FIELD_OFFSET(HandleRegistrationContext, ListEntry))
{
    Zero();
    SetConstructorStatus(Initialize(MaximumNumberOfThreads));
}
 
KThreadPoolStandard::~KThreadPoolStandard()
{
    Cleanup();
}
 
void
KThreadPoolStandard::Zero()
{
    _NumberOfThreads = 0;
    _WorkItemExecutionTimeBoundInMilliseconds = 0;
    _WorkItemExecutionTooLongCount = 0;
}
 
void
KThreadPoolStandard::Cleanup()

/*++

Routine Description:

    This routine cleans up the thread pool.

Arguments:

    None.

Return Value:

    None.

--*/

{
    Wait();

    while (_HandleRegistrationList.Count())
    {
        HandleRegistrationContext* registrationContext = _HandleRegistrationList.RemoveHead();
        _delete(registrationContext);
    }
}

ktl::StatusCode
KThreadPoolStandard::Initialize(std::uint32_t MaximumNumberOfThreads)

/*++

Routine Description:

    This routine initializes the thread pool.

Arguments:

    MaximumNumberOfThreads  - Supplies, optionally, the maximum number of threads.

Return Value:

    NTSTATUS

--*/

{
    WorkerAffinity affinity;
    auto status = affinity.Load();
    if (!ktl::status::succeeded(status)) { return status; }

    std::array<std::uint32_t, WorkerLimit> processors;
    for (std::uint32_t i = 0; i < affinity.Capacity && _NumberOfThreads < WorkerLimit; ++i)
    {
        if (!affinity.Allows(i)) { continue; }

        processors[_NumberOfThreads++] = i;
        if (MaximumNumberOfThreads && _NumberOfThreads == MaximumNumberOfThreads)
        {
            break;
        }
    }

    if (!_NumberOfThreads) { return ktl::status::unsuccessful; }
    if (!_Completions.Open(_NumberOfThreads)) { return ktl::status::insufficient_resources; }

    std::binary_semaphore threadReadySignal{0};
    for (std::uint32_t i = 0; i < _NumberOfThreads; ++i)
    {
        WorkerThreadStartupInfo startupInfo{this, threadReadySignal, affinity, processors[i]};
        try
        {
            std::jthread thread(Worker, std::ref(startupInfo));
            // The worker must finish using the shared mask before it can be reused.
            threadReadySignal.acquire();
            if (!startupInfo.Ready) { return ktl::status::unsuccessful; }
            _Threads[i] = std::move(thread);
        }
        catch (std::system_error const&) { return ktl::status::insufficient_resources; }
        catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
    }

    return ktl::status::success;
}

void
KThreadPoolStandard::QueueWorkItem(/* [in][out] */ KThreadPool::WorkItem& WorkItem, /* [in] */ bool UseCurrentThreadQueue)

{
    WorkItem._EnqueuerCallerAddress = __builtin_return_address(0);         // Capture caller's return address - cleared automatically by
                                                                // WorkItem::Dispatch() but captured on it's stack in case of dispatch fault

    if (UseCurrentThreadQueue && IsCurrentThreadOwned())
    {
        currentWorker->PerThreadQueue.Insert(WorkItem);
        return;
    }
    KInvariant(_Completions.Post(WorkItem));
}

void
KThreadPoolStandard::Wait()

/*++

Routine Description:

    This routine will kill all thread pool threads and wait until they have completed.

Arguments:

    None.

Return Value:

    None.

--*/

{
    std::call_once(_joined, [this] {
        // Only registered workers consume stop messages, including on partial startup.
        for (auto& thread : _Threads)
        {
            if (!thread.joinable()) { break; }
            KInvariant(_Completions.StopWorker());
        }
        for (auto& thread : _Threads)
        {
            if (!thread.joinable()) { break; }
            thread.join();
        }
    });
}
 
ktl::StatusCode
KThreadPoolStandard::RegisterIoCompletionCallback(
    /* [in] */ void* Handle,
    /* [in] */ IoCompletionCallback CompletionCallback,
    /* [in][optional] */ void* Context,
    /* [out] */ void** RegistrationContext
    )

/*++

Routine Description:

    This routine will register the given handle with this thread pool's completion port.  For every completed IO, the given
    completion callback will be called with the given context.

Arguments:

    Handle              - Supplies the handle to bind with this thread pool's completion port.

    CompletionCallback  - Supplies the completion callback.

    Context             - Supplies the completion callback context.

Return Value:

    NTSTATUS

--*/

{
    HandleRegistrationContext* registrationContext = _new(KTL_TAG_THREAD_POOL, GetThisAllocator()) HandleRegistrationContext;
    if (!registrationContext)
    {
        return ktl::status::insufficient_resources;
    }

    registrationContext->Callback = CompletionCallback;
    registrationContext->Context = Context;

    if (!_Completions.Bind(Handle, registrationContext))
    {
        _delete(registrationContext);
        return ktl::status::insufficient_resources;
    }

    {
        std::lock_guard guard(_SpinLock);
        _HandleRegistrationList.AppendTail(registrationContext);
    }

    *RegistrationContext = registrationContext;
    return ktl::status::success;
}

void
KThreadPoolStandard::UnregisterIoCompletionCallback(
    /* [in][out] */ void* RegistrationContext
    )
{
    HandleRegistrationContext* registrationContext = (HandleRegistrationContext*) RegistrationContext;

    {
        std::lock_guard guard(_SpinLock);
        _HandleRegistrationList.Remove(registrationContext);
    }

    _delete(registrationContext);
}

void
KThreadPoolStandard::ExecuteWorkItem(/* [in] */ WorkItem& Work)
{
    std::uint64_t bound = _WorkItemExecutionTimeBoundInMilliseconds;

    if (!bound) 
    {
        WorkItem::Dispatch(Work);
    } 
    else 
    {
        using namespace std::chrono;
        auto const start = steady_clock::now();
        WorkItem::Dispatch(Work);
        auto const elapsed = duration_cast<milliseconds>(steady_clock::now() - start);

        if (std::cmp_greater(elapsed.count(), bound))
        {
            ++_WorkItemExecutionTooLongCount;
        }
    }
}

void KThreadPoolStandard::Worker(/* [in][out] */ WorkerThreadStartupInfo& startup)
{
    auto threadPool = startup.ThreadPool;
    auto& queue = threadPool->_Completions;
    bool ready = startup.Affinity.Pin(startup.Processor) && queue.RegisterWorker();
    startup.Ready = ready;
    startup.ReadyEvent.release();
    if (!ready) { return; }
    KFinally([&] { queue.UnregisterWorker(); });

    KPerWorkerThreadState state{threadPool, {}};
    currentWorker = &state;

    //** Main thread loop.
    for (;;)
    {
        auto message = queue.Take();
        if (auto work = std::get_if<WorkItem*>(&message))
        {
            threadPool->ExecuteWorkItem(**work);
        }
        else if (auto io = std::get_if<ktl::IoCompletion>(&message))
        {
            auto registration = reinterpret_cast<HandleRegistrationContext*>(io->Key);
            registration->Callback(registration->Context, io->Request, io->Error, io->Bytes);
        }
        else { break; }

        // Drain nested work before taking another global message.
        while (auto workItem = state.PerThreadQueue.Remove())
        {
            threadPool->ExecuteWorkItem(*workItem);
        }
    }

    currentWorker = nullptr;
}
 
bool
KThreadPoolStandard::IsCurrentThreadOwned()
{
    return currentWorker && currentWorker->ThreadPool == this;
}

bool
KThreadPoolStandard::SetWorkItemExecutionTimeBound(/* [in] */ std::uint32_t BoundInMilliSeconds)
{
    // The bound can only be set once at the beginning, synchronization is not a concern
    KInvariant(_WorkItemExecutionTimeBoundInMilliseconds== 0);
    _WorkItemExecutionTimeBoundInMilliseconds = BoundInMilliSeconds;
    return true;
}

std::int64_t
KThreadPoolStandard::GetWorkItemExecutionTooLongCount()
{
    return _WorkItemExecutionTooLongCount.load();
}
#pragma endregion ** Standard KTL ThreadPool implementation - Used by KAsyncContextBase

 
#pragma region ** System KSystemThreadPool implementation
class KSystemThreadPoolStandard : public KThreadPool
{
    K_FORCE_SHARED(KSystemThreadPoolStandard);

    public:

        void
        QueueWorkItem(/* [in][out] */ WorkItem& WorkItem, /* [in] */ bool UseCurrentThreadQueue) override;

        void
        Wait() override;

        bool
        SetWorkItemExecutionTimeBound(/* [in] */ std::uint32_t BoundInMilliSeconds) override
        {
            static_cast<void>(BoundInMilliSeconds);
            return false;
        }

        std::int64_t
        GetWorkItemExecutionTooLongCount() override
        {
            return 0;
        }

            bool
            DetachCurrentThread() override;

            bool
            IsCurrentThreadOwnedSupported() override { return true; }

            bool
            IsCurrentThreadOwned() override;

        std::uint32_t
        GetThreadCount() override { return 0; }

    private:
        FAILABLE
        KSystemThreadPoolStandard(/* [in] */ std::uint32_t AllocationTag, /* [in] */ std::uint32_t MaxActive);

        void
        Zero();

        void
        Cleanup();

        ktl::StatusCode
        Initialize(/* [in] */ std::uint32_t AllocationTag, /* [in] */ std::uint32_t MaxActive);

        struct PerThreadState
        {
            K_DENY_COPY(PerThreadState);

        public:
            WorkQueue _WorkQueue;
            bool _IsDetached;
            KSystemThreadPoolStandard& _ParentThreadPool;

            PerThreadState(KSystemThreadPoolStandard& parent, bool useThreadQueue)
                : _IsDetached(!useThreadQueue), _ParentThreadPool(parent)
            {
                KAssert(currentThread == nullptr);
                currentThread = this;
            }

            void Detach();

            ~PerThreadState()
            {
                currentThread = nullptr;
                KInvariant(_WorkQueue.PeekFront() == nullptr);
            }
        };

        inline static thread_local PerThreadState* currentThread = nullptr;
        static void Worker(/* [in][out] */ void* context);

        struct PreAllocatedWorkItem
        {
            KListEntry ListEntry;
            WorkItem* WorkItem;
            KSystemThreadPoolStandard* ThreadPool;
            bool UseThreadQueue;
        };

        friend class KThreadPool;

        std::mutex _SpinLock;
        WorkQueue _Queue;
        std::uint32_t _RefCount;
        bool _Draining;
        KEvent _Drained;
        KNodeList<PreAllocatedWorkItem> _PreAllocatedWorkItems;

};

void
KSystemThreadPoolStandard::PerThreadState::Detach()
{
    _IsDetached = true;
    // Detached work must be visible to other workers before the caller blocks.
    while (auto item = _WorkQueue.Remove())
    {
        _ParentThreadPool.QueueWorkItem(*item, true);
    }
}
 
ktl::StatusCode
KThreadPool::CreateSystem(
    /* [out] */ KThreadPool::SPtr& ThreadPool,
    /* [in] */ KAllocator& Allocator,
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ std::uint32_t MaxActive)

/*++

Routine Description:

    This rouitne creates a new system thread pool, passing back a smart pointer to it.

Arguments:

    ThreadPool              - Returns a smart pointer to the newly created thread pool.

    AllocationTag           - Supplies the pool tag for the allocation.

    MaxActive               - Supplies the maximum number of simultaneously running work items.

Return Value:

    NTSTATUS

--*/

{
    KSystemThreadPoolStandard* threadPool = _new(AllocationTag, Allocator) KSystemThreadPoolStandard(AllocationTag, MaxActive);
    if (!threadPool)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = threadPool->Status();
    if (!ktl::status::succeeded(status))
    {
        _delete(threadPool);
        return status;
    }

    ThreadPool = threadPool;
    return ktl::status::success;
}
 
KSystemThreadPoolStandard::KSystemThreadPoolStandard(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ std::uint32_t MaxActive)
    :   _PreAllocatedWorkItems(FIELD_OFFSET(PreAllocatedWorkItem, ListEntry))
{
    Zero();
    SetConstructorStatus(Initialize(AllocationTag, MaxActive));
}
 
KSystemThreadPoolStandard::~KSystemThreadPoolStandard()
{
    Cleanup();
}

void
KSystemThreadPoolStandard::Zero()
{
    _RefCount = 0;
    _Draining = false;
}
 
#pragma warning(push)
#pragma warning( disable : 4996 )
ktl::StatusCode
KSystemThreadPoolStandard::Initialize(/* [in] */ std::uint32_t AllocationTag, /* [in] */ std::uint32_t MaxActive)

/*++

Routine Description:

    This routine initializes this standard system thread pool object.

Arguments:

    AllocationTag   - Supplies the allocation tag.

    Allocator       - Supplies the allocator.

    MaxActive       - Supplies the maximum number of simultaneously running work items.

Return Value:

    NTSTATUS

--*/

{
    const std::uint32_t MaxActiveLimit = 256;

    if (!ktl::status::succeeded(_Drained.Status()))
    {
        return _Drained.Status();
    }

    // Set the maximum number of simultaneously running work items to within some reasonable limits.
    if (!MaxActive)
    {
        MaxActive = 1;
    }
    if (MaxActive > MaxActiveLimit)
    {
        MaxActive = MaxActiveLimit;
    }

    // Allocate the maximum number of host work items needed in advance, for better perf and for NOFAIL.
    for (std::uint32_t i = 0; i < MaxActive; i++)
    {
        PreAllocatedWorkItem*  preAllocatedWorkItem = _new(AllocationTag, GetThisAllocator()) PreAllocatedWorkItem();
        if (!preAllocatedWorkItem)
        {
            return ktl::status::insufficient_resources;
        }

        preAllocatedWorkItem->WorkItem = nullptr;
        preAllocatedWorkItem->ThreadPool = this;

        preAllocatedWorkItem->UseThreadQueue = false;

        _PreAllocatedWorkItems.AppendTail(preAllocatedWorkItem);
    }

    return ktl::status::success;
}
#pragma warning(pop)

void
KSystemThreadPoolStandard::Cleanup()

/*++

Routine Description:

    This routine cleans up the given thread pool.

Arguments:

    None.

Return Value:

    None.

--*/

{
    PreAllocatedWorkItem* preAllocatedWorkItem;

    Wait();

    while (_PreAllocatedWorkItems.Count())
    {
        preAllocatedWorkItem = _PreAllocatedWorkItems.RemoveHead();

        _delete(preAllocatedWorkItem);
    }
}

bool
KSystemThreadPoolStandard::IsCurrentThreadOwned()
{
    return currentThread && !currentThread->_IsDetached;
}

#pragma warning(push)
#pragma warning( disable : 4996 )
void
KSystemThreadPoolStandard::QueueWorkItem(/* [in][out] */ WorkItem& WorkItem, /* [in] */ bool UseCurrentThreadQueue)

/*++

Routine Description:

    This routine queues a work item to the given queue.

Arguments:

    WorkItem    - Supplies the work item.

    Type        - Supplies the queue type.

Return Value:

    None.

--*/

{
    WorkItem._EnqueuerCallerAddress = __builtin_return_address(0);         // Capture caller's return address - cleared automatically by
                                                                // WorkItem::Dispatch() but captured on it's stack in case of dispatch fault

    if (UseCurrentThreadQueue && IsCurrentThreadOwned())
    {
        currentThread->_WorkQueue.Insert(WorkItem);
        return;
    }

    PreAllocatedWorkItem* preAllocatedWorkItem;

    {
        std::lock_guard guard(_SpinLock);
        _RefCount++;

        if (_PreAllocatedWorkItems.Count() == 0)
        {
            // There are no available work items.  This means that 'MaxActive' threads are being used.  So, just queue
            // the request to be handled by one of the already active threads.
            _Queue.Insert(WorkItem);
            return;
        }

        // There is an available work item.  Use it and send the work item on its way.
        preAllocatedWorkItem = _PreAllocatedWorkItems.RemoveTail();
    }

    preAllocatedWorkItem->WorkItem = &WorkItem;

    preAllocatedWorkItem->UseThreadQueue = UseCurrentThreadQueue;
    KInvariant(TrySubmit(Worker, preAllocatedWorkItem));
}
#pragma warning(pop)

void
KSystemThreadPoolStandard::Wait()

/*++

Routine Description:

    This routine makes it so that no new work can be queued up and waits until all existing work has finished.

Arguments:

    None.

Return Value:

    None.

--*/

{
    // Set the _Drain value to TRUE and then wait for all requests to complete.
    {
        std::lock_guard guard(_SpinLock);
        if (!_Draining)
        {
            _Draining = true;
            if (_RefCount == 0)
            {
                _Drained.SetEvent();
            }
        }
    }
    _Drained.WaitUntilSet();
}
 
 
void KSystemThreadPoolStandard::Worker(/* [in][out] */ void* Context)
{
    PreAllocatedWorkItem*       preAllocatedWorkItem = (PreAllocatedWorkItem*) Context;
    KSystemThreadPoolStandard*  threadPool = preAllocatedWorkItem->ThreadPool;
    WorkItem*                   workItem = preAllocatedWorkItem->WorkItem;
    bool signalDrained = false;

    // Take the work - item
    KInvariant(workItem);
    preAllocatedWorkItem->WorkItem = NULL;

    PerThreadState threadState(*threadPool, preAllocatedWorkItem->UseThreadQueue);

    // Just execute the work item.
    WorkItem::Dispatch(*workItem);

    // Return the dispatch slot, retaining the pool reference until both queues drain.
    {
        std::lock_guard guard(threadPool->_SpinLock);
        threadPool->_PreAllocatedWorkItems.AppendTail(preAllocatedWorkItem);
    }

    while (auto local = threadState._WorkQueue.Remove())
    {
        WorkItem::Dispatch(*local);
    }
    threadState._IsDetached = true;

    std::uint32_t toReleaseCount = 1;
    std::unique_lock guard(threadPool->_SpinLock);
    while ((workItem = threadPool->_Queue.Remove()) != nullptr)
    {
        guard.unlock();
        WorkItem::Dispatch(*workItem);
        toReleaseCount++;
        guard.lock();
    }

    // All work items that this thread can process have been executed - none todo on either shared or
    // this thread's per thread queue (UM-only) or this thread has been detached (UM-only)
    KInvariant(threadPool->_RefCount >= toReleaseCount);
    threadPool->_RefCount -= toReleaseCount;

    // There is nothing pending, at this point just decrement the ref count and check for draining.
    signalDrained = (threadPool->_Draining && (threadPool->_RefCount == 0));

    guard.unlock();

    // Signal the pool is drained after we release the lock.
    // Once we set the event, this thread pool object can be destructed at any moment.
    // It will no longer be safe to access any threadPool internal data structure.
    if (signalDrained)
    {
        threadPool->_Drained.SetEvent();
    }
}

bool
KSystemThreadPoolStandard::DetachCurrentThread()
{
    if (IsCurrentThreadOwned())
    {
        currentThread->Detach();
    }

    return true;
}

#pragma endregion ** System KSystemThreadPool implementation
