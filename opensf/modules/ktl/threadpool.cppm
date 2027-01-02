/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    opensf.ktl.threadpool

Abstract:

    This file defines the interface for a KTL thread pool.

    The KTL thread pool returned by 'Create' supports at most one thread per processor and is designed to be used only for
    non-blocking operations.  For this thread pool, queuing checks to see if the current thread is a thread
    pool thread and re-queues to the same thread.  In this way queuing keeps this same thread without blowing through the stack.
    Queuing when the current thread is not a thread pool thread queues to a central queue instead.  Queuing to the central queue
    will be picked up by the next available thread.  Every thread pool thread checks first its own private queue followed by
    the central queue.

    The purpose of a thread pool created with 'CreateSystem' is for work items that will actually block execution, such as
    'CreateFile'.

    The KTL thread pool returned by 'CreateSystem' limits the number of outstanding work items
    queued to the underlying system thread pool.

Author:

    Norbert P. Kusters (norbertk) 27-Sep-2010

Environment:

    User mode

Notes:

    Because the use of these threads is inherent in the async model, this class itself relies on being created and destroyed
    without the use of the async model.  That is, directly with the use of a thread that you can wait on.  Therefore some
    care must be taken that the 'Create' method must be called on a thread that can wait and that the last reference to
    the object be decremented from a thread that can wait.

--*/

export module opensf.ktl.threadpool;
import std;
export import opensf.ktl.core;

// Preserve the callback ABI without exposing the driver's request layout.
export extern "C++" { struct _OVERLAPPED; }
export namespace ktl { using IoRequest = ::_OVERLAPPED; }

export class KThreadPool : public KObject<KThreadPool>, public KShared<KThreadPool>
{
    friend class KShared<KThreadPool>;
    friend void ::_delete<KThreadPool>(KThreadPool*);

protected:
    KThreadPool();
    KThreadPool(KThreadPool const&) = delete;
    KThreadPool& operator=(KThreadPool const&) = delete;
    virtual ~KThreadPool();

public:
    static constexpr bool KIsSharedClassImp = true;
    using SPtr = KSharedPtr<KThreadPool>;
    using CSPtr = KSharedPtr<KThreadPool const>;

    // ThreadPoool mix-in class to provide dispatch to its derivation via Execute()
    class WorkItem
    {
        WorkItem(WorkItem const&) = delete;
        WorkItem& operator=(WorkItem const&) = delete;

    public:
        WorkItem();
        virtual ~WorkItem();
        virtual void Execute() = 0;
        static void* Dispatch(WorkItem& WI);

    private:
        friend class KThreadPool;
        friend class KThreadPoolStandard;
        friend class KSystemThreadPoolStandard;

        void*       _EnqueuerCallerAddress;
        WorkItem*   _Link;
    };

	//** Helper class to pass a parameter of type TParam to a supplied thread pool work item function of type
	//   WorkItemProcessor.
	//
	template<typename TParam>
	class ParameterizedWorkItem : public WorkItem
	{
	public:
		using WorkItemProcessor = void (*)(TParam Param);

		ParameterizedWorkItem(TParam Param, WorkItemProcessor Processor) : _Param(Param), _Processor(Processor) {}
		~ParameterizedWorkItem() override = default;

	private:
		// Disallow default behaviors
		ParameterizedWorkItem() = delete;
		ParameterizedWorkItem(ParameterizedWorkItem&) = delete;
		ParameterizedWorkItem(ParameterizedWorkItem&&) = delete;
		ParameterizedWorkItem& operator=(ParameterizedWorkItem&) = delete;
		ParameterizedWorkItem& operator=(ParameterizedWorkItem&&) = delete;

		void Execute() override { _Processor(_Param); }

	private:
		TParam				_Param;
		WorkItemProcessor	_Processor;
	};

public:
    // ThreadPool factory: KTL dedicated - Create a fixed thread per processor - thread pool
    static
    ktl::StatusCode
    Create(
        /* [out] */ KThreadPool::SPtr& ThreadPool,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_THREAD_POOL,
        /* [in] */ std::uint32_t MaximumNumberOfThreads = 0
        );

    // ThreadPool factory: Wrapper for System ThreadPool - does support partial per-thread queuing in UM
    static
    ktl::StatusCode
    CreateSystem(
        /* [out] */ KThreadPool::SPtr& ThreadPool,
        /* [in] */ KAllocator& Allocator,
        /* [in] */ std::uint32_t AllocationTag = KTL_TAG_THREAD_POOL,
        /* [in] */ std::uint32_t MaxActive = 16
        );

    // Post without inheriting the current KTL work queue or thread ownership.
    static bool TrySubmit(void (*callback)(void*), void* context);

    // Schedule a WorkItem derivation for executionion via WorkItem::Execute()
    //
    //  If UsePerThreadQueue is set true all attempts will be made to optimize the queuing of
    //  of WorkItem on the private work queue for the current thread.
    //
    //  NOTE: UseCurrentThreadQueue is ignored for the KTL-Dedicated ThreadPool as it always
    //        queues onto a per-thread queue
    //
    virtual
    void
    QueueWorkItem(/* [in][out] */ WorkItem& WorkItem, /* [in] */ bool UseCurrentThreadQueue = false) = 0;

    // Drain and disable the current ThreadPool - automatically done during dtor
    virtual
    void
    Wait() = 0;

        //* IOCompPort Binding API
        typedef
        void
        (*IoCompletionCallback)(
            /* [in][optional] */ void* Context,
            /* [in][out] */ ktl::IoRequest* Request,
            /* [in] */ std::uint32_t Win32ErrorCode,
            /* [in] */ std::uint32_t BytesTransferred
            );

        virtual
        ktl::StatusCode
        RegisterIoCompletionCallback(
            /* [in] */ void* Handle,
            /* [in] */ IoCompletionCallback CompletionCallback,
            /* [in][optional] */ void* Context,
            /* [out] */ void** RegistrationContext
            );

        virtual
        void
        UnregisterIoCompletionCallback(/* [in][out] */ void* RegistrationContext);

    // Detect if current thread belongs is a KTL-dedicated thread pool (non-system thread pool) thread.
    virtual
    bool
    IsCurrentThreadOwned()              { return false; }

    virtual
    bool
    IsCurrentThreadOwnedSupported()     { return false; }


        // Attempt to detach the current thread from its KThreadPool responsibilities
        //
        //  Returns: TRUE  - Thread is/was detached
        //           FALSE - Detachment is not supported on this thread or type of thread pool
        virtual
        bool
        DetachCurrentThread()               { return false; }

    virtual
    bool
    SetWorkItemExecutionTimeBound(/* [in] */ std::uint32_t BoundInMilliSeconds) = 0;

    virtual
    std::int64_t
    GetWorkItemExecutionTooLongCount() = 0;

    virtual
    std::uint32_t
    GetThreadCount() = 0;

protected:
    // Common ThreadPool supoort
    class WorkQueue
    {
    public:
        WorkQueue()                 { _Front = nullptr; _Back = nullptr; }
        ~WorkQueue()                {}
        WorkItem*   PeekFront()     { return _Front; }
        void        Reset()         { _Front = nullptr; _Back = nullptr; }

        void        Insert(/* [in][out] */ WorkItem& WorkItem);
        WorkItem*   Remove();

    private:
        WorkItem* _Front;
        WorkItem* _Back;
    };

    static
    WorkItem* GetLink(/* [in] */ WorkItem& WI);

    static
    void SetLink(/* [in][out] */ WorkItem& WI, /* [in][optional] */ WorkItem* Link);
};
