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
#include <climits>
#include <memory>
#include <optional>
#include <ktl.h>
#include <ktrace.h>

#include <sched.h>
#include <KxmCompletionQueue.h>
#include <KxmDevice.h>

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
 
NTSTATUS
KThreadPool::RegisterIoCompletionCallback(
    __in HANDLE Handle,
    __in IoCompletionCallback CompletionCallback,
    __in_opt VOID* Context,
    __out VOID** RegistrationContext
    )
{
    UNREFERENCED_PARAMETER(Handle);
    UNREFERENCED_PARAMETER(CompletionCallback);
    UNREFERENCED_PARAMETER(Context);
    UNREFERENCED_PARAMETER(RegistrationContext);

    return STATUS_NOT_SUPPORTED;
}

VOID
KThreadPool::UnregisterIoCompletionCallback(
    __inout VOID* RegistrationContext
    )
{
    UNREFERENCED_PARAMETER(RegistrationContext);
}

KThreadPool::WorkItem*
KThreadPool::GetLink(
    __in WorkItem& WI)
{
    return WI._Link;
}
 
VOID
KThreadPool::SetLink(
    __inout WorkItem& WI,
    __in_opt WorkItem* Link)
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

 
VOID
KThreadPool::WorkQueue::Insert(__inout KThreadPool::WorkItem& WorkItem)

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
    class CompletionQueue
    {
    public:
        bool Open(ULONG workers)
        {
            workers_ = workers;
            if (device_.Get() == KXM_USER_EMULATION_FD)
            {
                try { local_.emplace(); }
                catch (std::bad_alloc const&) { return false; }
                catch (std::system_error const&) { return false; }
                return true;
            }
            driver_ = KXMCreateIoCompletionPort(device_.Get(), INVALID_HANDLE_VALUE, nullptr, 0, workers);
            return driver_ && driver_ != INVALID_HANDLE_VALUE;
        }

        ~CompletionQueue()
        {
            if (driver_ && driver_ != INVALID_HANDLE_VALUE)
            {
                KInvariant(KXMCloseIoCompletionPort(device_.Get(), driver_));
            }
        }

        bool Bind(HANDLE file, void* registration)
        {
            HANDLE port = local_ ? &*local_ : driver_;
            return KXMCreateIoCompletionPort(device_.Get(), file, port,
                reinterpret_cast<ULONG_PTR>(registration), workers_) == port;
        }

        bool RegisterWorker()
        {
            return local_ || KXMRegisterCompletionThread(device_.Get(), driver_);
        }

        void UnregisterWorker()
        {
            if (!local_) { KXMUnregisterCompletionThread(device_.Get(), driver_); }
        }

        bool Post(KThreadPool::WorkItem& work)
        {
            if (local_) { return local_->Post(&work); }
            return KXMPostQueuedCompletionStatus(device_.Get(), driver_, 0,
                reinterpret_cast<ULONG_PTR>(&work), nullptr);
        }

        bool StopWorker()
        {
            if (local_) { return local_->Post(ktl::StopWorker{}); }
            return KXMPostQueuedCompletionStatus(device_.Get(), driver_, 0, 0, nullptr);
        }

        ktl::Completion Take()
        {
            if (local_) { return local_->Take(); }

            // Only the driver encodes work and shutdown in the key of a null request.
            ktl::IoCompletion io{};
            auto ok = KXMGetQueuedCompletionStatus(device_.Get(), driver_, &io.Bytes, &io.Key,
                                                    &io.Request, INFINITE);
            if (io.Request)
            {
                if (!ok) { io.Error = GetLastError(); }
                return io;
            }
            KInvariant(ok);
            if (!io.Key) { return ktl::StopWorker{}; }
            return reinterpret_cast<KThreadPool::WorkItem*>(io.Key);
        }

    private:
        ktl::KxmDevice device_;
        std::optional<ktl::UserCompletionQueue> local_;
        HANDLE driver_ = nullptr;
        ULONG workers_ = 0;
    };

    class WorkerAffinity
    {
    public:
        ULONG Capacity = CPU_SETSIZE;

        NTSTATUS Load()
        {
            // The kernel requires space for its entire CPU mask, even for a small cpuset.
            for (;;)
            {
                mask.reset(CPU_ALLOC(Capacity));
                if (!mask) { return STATUS_INSUFFICIENT_RESOURCES; }
                maskSize = CPU_ALLOC_SIZE(Capacity);
                if (sched_getaffinity(0, maskSize, mask.get()) == 0) { return STATUS_SUCCESS; }
                if (errno != EINVAL || Capacity > INT_MAX / 2) { return STATUS_UNSUCCESSFUL; }
                Capacity *= 2;
            }
        }

        bool Allows(ULONG cpu) const { return CPU_ISSET_S(cpu, maskSize, mask.get()); }

        bool Pin(ULONG cpu)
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
    VOID
    QueueWorkItem(__inout WorkItem& WorkItem, __in BOOLEAN UseCurrentThreadQueue) override;

    VOID
    Wait() override;

        NTSTATUS
        RegisterIoCompletionCallback(
            __in HANDLE Handle,
            __in IoCompletionCallback CompletionCallback,
            __in_opt VOID* Context,
            __out VOID** RegistrationContext
            ) override;

        VOID
        UnregisterIoCompletionCallback(__inout VOID* RegistrationContext) override;

    BOOLEAN
    IsCurrentThreadOwnedSupported() override    { return TRUE; }

    BOOLEAN
    IsCurrentThreadOwned() override;

    BOOLEAN
    SetThreadPriority(__in KThread::Priority Priority) override;

    BOOLEAN
    SetWorkItemExecutionTimeBound(__in ULONG BoundInMilliSeconds) override;

    LONGLONG
    GetWorkItemExecutionTooLongCount() override;

    ULONG
    GetThreadCount() override { return _NumberOfThreads; }

private:
    FAILABLE
    KThreadPoolStandard(
        __in ULONG MaximumNumberOfThreads,
        __in ULONG AllocationTag);

    VOID
    Zero();

    VOID
    Cleanup();

    NTSTATUS
    Initialize(
        __in ULONG MaximumNumberOfThreads,
        __in ULONG AllocationTag);

    static constexpr ULONG WorkerLimit = 32;

    static
    VOID
    Worker(__inout VOID* Parameter);

    struct KPerWorkerThreadState
    {
        KThreadPoolStandard*           ThreadPool;
        KThreadPoolStandard::WorkQueue PerThreadQueue;
    };
    inline static thread_local KPerWorkerThreadState* currentWorker = nullptr;

    VOID
    ExecuteWorkItem(__in WorkItem& Work);

    struct WorkerThreadStartupInfo
    {
        KThreadPoolStandard*    ThreadPool;
        KEvent*                 ReadyEvent;
        WorkerAffinity&         Affinity;
        ULONG                   Processor;
        bool                    Ready = false;
    };

    friend KThreadPool;

    ULONG               _NumberOfThreads;
    std::array<KThread::SPtr, WorkerLimit> _Threads;
    BOOLEAN             _WaitPerformed;
    KSpinLock           _SpinLock;
    std::atomic<ULONGLONG> _WorkItemExecutionTimeBoundInMilliseconds;
    std::atomic<LONGLONG>  _WorkItemExecutionTooLongCount;

    struct HandleRegistrationContext
    {
        KListEntry           ListEntry;
        IoCompletionCallback Callback;
        VOID*                Context;
    };

    CompletionQueue _Completions;
    KNodeList<HandleRegistrationContext> _HandleRegistrationList;
};

NTSTATUS
KThreadPool::Create(
    __out KThreadPool::SPtr& ThreadPool,
    __in KAllocator& Allocator,
    __in ULONG AllocationTag,
    __in ULONG MaximumNumberOfThreads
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
    NTSTATUS status;

    threadPool = _new(AllocationTag, Allocator) KThreadPoolStandard(MaximumNumberOfThreads, AllocationTag);
    if (!threadPool)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = threadPool->Status();

    if (!NT_SUCCESS(status))
    {
        _delete(threadPool);
        return status;
    }

    ThreadPool = threadPool;

    return STATUS_SUCCESS;
}
 
KThreadPoolStandard::KThreadPoolStandard(
    __in ULONG MaximumNumberOfThreads,
    __in ULONG AllocationTag
    )
        :   _HandleRegistrationList(FIELD_OFFSET(HandleRegistrationContext, ListEntry))
{
    Zero();
    SetConstructorStatus(Initialize(MaximumNumberOfThreads, AllocationTag));
}
 
KThreadPoolStandard::~KThreadPoolStandard()
{
    Cleanup();
}
 
VOID
KThreadPoolStandard::Zero()
{
    _NumberOfThreads = 0;
    _WaitPerformed = FALSE;
    _WorkItemExecutionTimeBoundInMilliseconds = 0;
    _WorkItemExecutionTooLongCount = 0;
}
 
VOID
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

NTSTATUS
KThreadPoolStandard::Initialize(
    __in ULONG MaximumNumberOfThreads,
    __in ULONG AllocationTag)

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
    if (!NT_SUCCESS(status)) { return status; }

    std::array<ULONG, WorkerLimit> processors;
    for (ULONG i = 0; i < affinity.Capacity && _NumberOfThreads < WorkerLimit; ++i)
    {
        if (!affinity.Allows(i)) { continue; }

        processors[_NumberOfThreads++] = i;
        if (MaximumNumberOfThreads && _NumberOfThreads == MaximumNumberOfThreads)
        {
            break;
        }
    }

    if (!_NumberOfThreads) { return STATUS_UNSUCCESSFUL; }
    if (!_Completions.Open(_NumberOfThreads)) { return STATUS_INSUFFICIENT_RESOURCES; }

    KAutoResetEvent threadReadySignal;
    for (ULONG i = 0; i < _NumberOfThreads; ++i)
    {
        WorkerThreadStartupInfo startupInfo{this, &threadReadySignal, affinity, processors[i]};
        KThread::SPtr thread;
        status = KThread::Create(KThreadPoolStandard::Worker, &startupInfo, thread, GetThisAllocator(), AllocationTag);
        if (!NT_SUCCESS(status))
        {
            return status;
        }

        // The worker must finish using the shared mask before it can be reused.
        KInvariant(threadReadySignal.WaitUntilSet());
        if (!startupInfo.Ready) { return STATUS_UNSUCCESSFUL; }
        _Threads[i] = std::move(thread);
    }

    return STATUS_SUCCESS;
}

VOID
KThreadPoolStandard::QueueWorkItem(__inout KThreadPool::WorkItem& WorkItem, __in BOOLEAN UseCurrentThreadQueue)

{
    WorkItem._EnqueuerCallerAddress = _ReturnAddress();         // Capture caller's return address - cleared automatically by 
                                                                // WorkItem::Dispatch() but captured on it's stack in case of dispatch fault

    if (UseCurrentThreadQueue && IsCurrentThreadOwned())
    {
        currentWorker->PerThreadQueue.Insert(WorkItem);
        return;
    }
    KInvariant(_Completions.Post(WorkItem));
}

VOID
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
    if (_WaitPerformed)
    {
        return;
    }
    _WaitPerformed = TRUE;

    // Startup can fail before all requested workers have been created.
    for (auto& thread : _Threads)
    {
        if (!thread) { break; }
        KInvariant(_Completions.StopWorker());
    }
    for (auto& thread : _Threads)
    {
        if (!thread) { break; }
        thread->Wait();
    }
}
 
NTSTATUS
KThreadPoolStandard::RegisterIoCompletionCallback(
    __in HANDLE Handle,
    __in IoCompletionCallback CompletionCallback,
    __in_opt VOID* Context,
    __out VOID** RegistrationContext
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
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    registrationContext->Callback = CompletionCallback;
    registrationContext->Context = Context;

    if (!_Completions.Bind(Handle, registrationContext))
    {
        _delete(registrationContext);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    _SpinLock.Acquire();
        _HandleRegistrationList.AppendTail(registrationContext);
    _SpinLock.Release();

    *RegistrationContext = registrationContext;
    return STATUS_SUCCESS;
}

VOID
KThreadPoolStandard::UnregisterIoCompletionCallback(
    __inout VOID* RegistrationContext
    )
{
    HandleRegistrationContext* registrationContext = (HandleRegistrationContext*) RegistrationContext;

    _SpinLock.Acquire();
        _HandleRegistrationList.Remove(registrationContext);
    _SpinLock.Release();

    _delete(registrationContext);
}

VOID
KThreadPoolStandard::ExecuteWorkItem(__in WorkItem& Work)
{
    ULONGLONG bound = _WorkItemExecutionTimeBoundInMilliseconds;

    if (!bound) 
    {
        WorkItem::Dispatch(Work);
    } 
    else 
    {
        ULONGLONG startTime = KNt::GetTickCount64();
        WorkItem::Dispatch(Work);
        ULONGLONG timeTaken = KNt::GetTickCount64() - startTime;

        if (timeTaken > bound)
        {
            ++_WorkItemExecutionTooLongCount;
        }
    }
}

VOID
KThreadPoolStandard::Worker(__inout VOID* Parameter)

/*++

Routine Description:

    This routine is the thread worker routine for this thread pool.

Arguments:

    Parameter   - Supplies the per-worker thread state.

Return Value:

    None.

--*/

{
    auto& startup = *static_cast<WorkerThreadStartupInfo*>(Parameter);
    auto threadPool = startup.ThreadPool;
    auto& queue = threadPool->_Completions;
    bool ready = startup.Affinity.Pin(startup.Processor) && queue.RegisterWorker();
    startup.Ready = ready;
    startup.ReadyEvent->SetEvent();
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
 
BOOLEAN
KThreadPoolStandard::IsCurrentThreadOwned()
{
    return currentWorker && currentWorker->ThreadPool == this;
}

BOOLEAN
KThreadPoolStandard::SetThreadPriority(__in KThread::Priority Priority)
{
    for (auto& thread : _Threads)
    {
        if (!thread) { break; }
        if (!thread->SetThreadPriority(Priority)) { return FALSE; }
    }

    return TRUE;
}

BOOLEAN
KThreadPoolStandard::SetWorkItemExecutionTimeBound(__in ULONG BoundInMilliSeconds)
{
    // The bound can only be set once at the beginning, synchronization is not a concern
    KInvariant(_WorkItemExecutionTimeBoundInMilliseconds== 0);
    _WorkItemExecutionTimeBoundInMilliseconds = BoundInMilliSeconds;
    return TRUE;
}

LONGLONG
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

        VOID
        QueueWorkItem(__inout WorkItem& WorkItem, __in BOOLEAN UseCurrentThreadQueue) override;

        VOID
        Wait() override;

        BOOLEAN
        SetThreadPriority(__in KThread::Priority Priority) override
        {
            UNREFERENCED_PARAMETER(Priority);
            return FALSE;
        }

        BOOLEAN
        SetWorkItemExecutionTimeBound(__in ULONG BoundInMilliSeconds) override
        {
            UNREFERENCED_PARAMETER(BoundInMilliSeconds);
            return FALSE;
        }

        LONGLONG
        GetWorkItemExecutionTooLongCount() override
        {
            return 0;
        }

            BOOLEAN
            DetachCurrentThread() override;

            BOOLEAN
            IsCurrentThreadOwnedSupported() override { return TRUE; }

            BOOLEAN
            IsCurrentThreadOwned() override;

        ULONG 
        GetThreadCount() override { return 0; }

    private:
        FAILABLE
        KSystemThreadPoolStandard(__in ULONG AllocationTag, __in ULONG MaxActive);

        VOID
        Zero();

        VOID
        Cleanup();

        NTSTATUS
        Initialize(__in ULONG AllocationTag, __in ULONG MaxActive);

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
        static void Worker(void* context);

        struct PreAllocatedWorkItem
        {
            KListEntry ListEntry;
            WorkItem* WorkItem;
            KSystemThreadPoolStandard* ThreadPool;
            bool UseThreadQueue;
        };

        friend class KThreadPool;

        KSpinLock _SpinLock;
        WorkQueue _Queue;
        ULONG _RefCount;
        BOOLEAN _Draining;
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
        _ParentThreadPool.QueueWorkItem(*item, TRUE);
    }
}
 
NTSTATUS
KThreadPool::CreateSystem(
    __out KThreadPool::SPtr& ThreadPool,
    __in KAllocator& Allocator,
    __in ULONG AllocationTag,
    __in ULONG MaxActive)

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
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    NTSTATUS status = threadPool->Status();
    if (!NT_SUCCESS(status))
    {
        _delete(threadPool);
        return status;
    }

    ThreadPool = threadPool;
    return STATUS_SUCCESS;
}
 
KSystemThreadPoolStandard::KSystemThreadPoolStandard(
    __in ULONG AllocationTag,
    __in ULONG MaxActive)
    :   _PreAllocatedWorkItems(FIELD_OFFSET(PreAllocatedWorkItem, ListEntry))
{
    Zero();
    SetConstructorStatus(Initialize(AllocationTag, MaxActive));
}
 
KSystemThreadPoolStandard::~KSystemThreadPoolStandard()
{
    Cleanup();
}

VOID
KSystemThreadPoolStandard::Zero()
{
    _RefCount = 0;
    _Draining = FALSE;
}
 
#pragma warning(push)
#pragma warning( disable : 4996 )
NTSTATUS
KSystemThreadPoolStandard::Initialize(__in ULONG AllocationTag, __in ULONG MaxActive)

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
    const ULONG MaxActiveLimit = 256;

    if (!NT_SUCCESS(_Drained.Status()))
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
    for (ULONG i = 0; i < MaxActive; i++)
    {
        PreAllocatedWorkItem*  preAllocatedWorkItem = _new(AllocationTag, GetThisAllocator()) PreAllocatedWorkItem();
        if (!preAllocatedWorkItem)
        {
            return STATUS_INSUFFICIENT_RESOURCES;
        }

        preAllocatedWorkItem->WorkItem = nullptr;
        preAllocatedWorkItem->ThreadPool = this;

        preAllocatedWorkItem->UseThreadQueue = false;

        _PreAllocatedWorkItems.AppendTail(preAllocatedWorkItem);
    }

    return STATUS_SUCCESS;
}
#pragma warning(pop)

VOID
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

BOOLEAN
KSystemThreadPoolStandard::IsCurrentThreadOwned()
{
    return currentThread && !currentThread->_IsDetached;
}

#pragma warning(push)
#pragma warning( disable : 4996 )
VOID
KSystemThreadPoolStandard::QueueWorkItem(__inout WorkItem& WorkItem, __in BOOLEAN UseCurrentThreadQueue)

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
    WorkItem._EnqueuerCallerAddress = _ReturnAddress();         // Capture caller's return address - cleared automatically by 
                                                                // WorkItem::Dispatch() but captured on it's stack in case of dispatch fault

    if (UseCurrentThreadQueue && IsCurrentThreadOwned())
    {
        currentThread->_WorkQueue.Insert(WorkItem);
        return;
    }

    PreAllocatedWorkItem* preAllocatedWorkItem;

    _SpinLock.Acquire();
    {
        _RefCount++;

        if (_PreAllocatedWorkItems.Count() == 0)
        {
            // There are no available work items.  This means that 'MaxActive' threads are being used.  So, just queue
            // the request to be handled by one of the already active threads.
            _Queue.Insert(WorkItem);
            _SpinLock.Release();
            return;
        }

        // There is an available work item.  Use it and send the work item on its way.
        preAllocatedWorkItem = _PreAllocatedWorkItems.RemoveTail();
    }
    _SpinLock.Release();

    preAllocatedWorkItem->WorkItem = &WorkItem;

    preAllocatedWorkItem->UseThreadQueue = UseCurrentThreadQueue;
    KInvariant(TrySubmit(Worker, preAllocatedWorkItem));
}
#pragma warning(pop)

VOID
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
    _SpinLock.Acquire();
    {
        if (!_Draining)
        {
            _Draining = TRUE;
            if (_RefCount == 0)
            {
                _Drained.SetEvent();
            }
        }
    }
    _SpinLock.Release();

    _Drained.WaitUntilSet();
}
 
 
void KSystemThreadPoolStandard::Worker(void* Context)
{
    PreAllocatedWorkItem*       preAllocatedWorkItem = (PreAllocatedWorkItem*) Context;
    KSystemThreadPoolStandard*  threadPool = preAllocatedWorkItem->ThreadPool;
    WorkItem*                   workItem = preAllocatedWorkItem->WorkItem;
    BOOLEAN                     signalDrained = FALSE;

    // Take the work - item
    KInvariant(workItem);
    preAllocatedWorkItem->WorkItem = NULL;

    PerThreadState threadState(*threadPool, preAllocatedWorkItem->UseThreadQueue);

    // Just execute the work item.
    WorkItem::Dispatch(*workItem);

    // Return the dispatch slot, retaining the pool reference until both queues drain.
    K_LOCK_BLOCK(threadPool->_SpinLock)
    {
        threadPool->_PreAllocatedWorkItems.AppendTail(preAllocatedWorkItem);
    }

    while (auto local = threadState._WorkQueue.Remove())
    {
        WorkItem::Dispatch(*local);
    }
    threadState._IsDetached = true;

    ULONG toReleaseCount = 1;
    for (;;)
    {
        threadPool->_SpinLock.Acquire();
        {
            // Check to see if there is a work item on the common queue waiting to run.
            workItem = threadPool->_Queue.Remove();
            if (workItem == nullptr)
            {
                break;
            }
        }
        threadPool->_SpinLock.Release();

        // If such a work item exists, just execute it.
        WorkItem::Dispatch(*workItem);
        toReleaseCount++;
    }

    // All work items that this thread can process have been executed - none todo on either shared or
    // this thread's per thread queue (UM-only) or this thread has been detached (UM-only)
    KInvariant(threadPool->_RefCount >= toReleaseCount);
    threadPool->_RefCount -= toReleaseCount;

    // There is nothing pending, at this point just decrement the ref count and check for draining.
    signalDrained = (threadPool->_Draining && (threadPool->_RefCount == 0));

    threadPool->_SpinLock.Release();

    // Signal the pool is drained after we release the lock.
    // Once we set the event, this thread pool object can be destructed at any moment.
    // It will no longer be safe to access any threadPool internal data structure.
    if (signalDrained)
    {
        threadPool->_Drained.SetEvent();
    }
}

BOOLEAN
KSystemThreadPoolStandard::DetachCurrentThread()
{
    if (IsCurrentThreadOwned())
    {
        currentThread->Detach();
    }

    return TRUE;
}

#pragma endregion ** System KSystemThreadPool implementation
