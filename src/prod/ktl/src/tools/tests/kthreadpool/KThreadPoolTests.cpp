/*++

Copyright (c) Microsoft Corporation

Module Name:

    KThreadPoolTests.cpp

Abstract:

    This file contains test case implementations.

    To add a new unit test case:
    1. Declare your test case routine in KThreadPoolTests.h.
    2. Add an entry to the gs_KuTestCases table in KThreadPoolTestCases.cpp.
    3. Implement your test case routine. The implementation can be in
    this file or any other file.

--*/
#include <chrono>
#include <semaphore>
#include <thread>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ktl.h>
#include <ktrace.h>
#include "KThreadPoolTests.h"


class TestWorkItem : public KThreadPool::WorkItem {

    public:

        NOFAIL
        TestWorkItem(
            );

        VOID
        Execute(
            );

        VOID
        Wait(
            );

    private:

        KEvent _Event;
        std::atomic<LONG> _RefCount;

};

TestWorkItem::TestWorkItem(
    )
{
    _RefCount = 6;
}

VOID
TestWorkItem::Execute(
    )
{
    LONG r;

    r = --_RefCount;

    KtlSystem& system = KtlSystem::GetDefaultKtlSystem();

    switch (r) {
        case 0:
            KFatal(!system.DefaultSystemThreadPool().IsCurrentThreadOwned());
            KFatal(system.DefaultThreadPool().IsCurrentThreadOwned());
            _Event.SetEvent();
            break;

        case 1:
            KFatal(!system.DefaultThreadPool().IsCurrentThreadOwned());
            system.DefaultThreadPool().QueueWorkItem(*this);
            break;

        case 2:
            KFatal(!system.DefaultThreadPool().IsCurrentThreadOwned());
            system.DefaultSystemThreadPool().QueueWorkItem(*this);
            break;

        case 3:
            KFatal(!system.DefaultSystemThreadPool().IsCurrentThreadOwned());
            KFatal(system.DefaultThreadPool().IsCurrentThreadOwned());
            system.DefaultSystemThreadPool().QueueWorkItem(*this);
            break;

        case 4:
            KFatal(!system.DefaultSystemThreadPool().IsCurrentThreadOwned());
            KFatal(system.DefaultThreadPool().IsCurrentThreadOwned());
            system.DefaultThreadPool().QueueWorkItem(*this);
            break;

        case 5:
            system.DefaultThreadPool().QueueWorkItem(*this);
            break;

        default:
            KFatal(false);
            break;

    }
}

VOID
TestWorkItem::Wait(
    )
{
    _Event.WaitUntilSet();
}



NTSTATUS
KThreadPoolTestX(
    int argc, WCHAR* args[]
    )
{
    static_cast<void>(argc);
    static_cast<void>(args);

    NTSTATUS status = STATUS_SUCCESS;
    TestWorkItem testWorkItem;
    TestWorkItem testWorkItem2;

    KTestPrintf("Starting KThreadPoolTest test\n");

    //
    // The regular and system thread pool are already created as part of KtlSystem.  Just use those and make sure
    // they are working properly.  The test will not complete unless the thread pool is working properly.
    //

    //
    // Do some jumping around the 2 thread pools.  Start on the default thread pool.
    //

    KtlSystem::GetDefaultKtlSystem().DefaultThreadPool().QueueWorkItem(testWorkItem);

    //
    // Do it again, starting on the default system thread pool.
    //

    KtlSystem::GetDefaultKtlSystem().DefaultSystemThreadPool().QueueWorkItem(testWorkItem2);

    testWorkItem2.Wait();

    testWorkItem.Wait();

    return status;
}


class NestedWorkItem : public KThreadPool::WorkItem, public KShared<NestedWorkItem>
{
    KThreadPool&        _ThreadPool;
    KEvent&             _CompEvent;
    ULONG               _DepthToDo;
    ULONG               _DepthDone;
    static std::thread::id      g_ThreadId;
    static UCHAR*           g_TestAddr;

public:
    static LONG volatile    g_NumberDone;

    NestedWorkItem(KThreadPool& ThreadPool, ULONG DepthToDo, ULONG DepthDone, KEvent& CompEvent)
        :   _CompEvent(CompEvent),
            _DepthToDo(DepthToDo),
            _DepthDone(DepthDone),
            _ThreadPool(ThreadPool)
    {
    }

    void
    Execute() override
    {
        UCHAR       testAddr = 0;


        ++std::atomic_ref(g_NumberDone);

        // Level 1 is note one of our thread pool threads - it's the test main thread.
        if (_DepthDone == 2)
        {
            g_ThreadId = std::this_thread::get_id();
            g_TestAddr = &testAddr;
        }

        if (_DepthDone > 2)
        {
            // Prove we are still executing on the same thread and at the same stack depth
            KInvariant(std::this_thread::get_id() == g_ThreadId);
            KInvariant(&testAddr == g_TestAddr);
        }

        if (_DepthToDo != _DepthDone)
        {
            UCHAR           bigStackObj[4096];
            bigStackObj;

            NestedWorkItem::SPtr  child;

            child = _new(KTL_TAG_TEST, _ThreadPool.GetThisKtlSystem().GlobalPagedAllocator()) 
                NestedWorkItem(_ThreadPool, _DepthToDo, _DepthDone + 1, _CompEvent);

            // Keep ref on child for itself
            _ThreadPool.QueueWorkItem((NestedWorkItem&)*child.Detach(), true);
        }
        else
        {
            _CompEvent.SetEvent();
        }

        Release();
    }
};

std::thread::id     NestedWorkItem::g_ThreadId;
LONG volatile   NestedWorkItem::g_NumberDone;
UCHAR*          NestedWorkItem::g_TestAddr;



void
TestNestedWorkItems()
{
    KAllocator&         allocator = KtlSystem::GlobalNonPagedAllocator();

    auto Test = [&](KThreadPool& ThreadPool, char const* TestName)
    {
        KTestPrintf("Starting: %s\n", TestName);
        LONG const          depthToTest = 1024;
        KEvent              childrenPending(false);

        NestedWorkItem::g_NumberDone = 0;

        NestedWorkItem::SPtr    child = _new(KTL_TAG_TEST, allocator) NestedWorkItem(ThreadPool, (ULONG)depthToTest, 1, childrenPending);

        ThreadPool.QueueWorkItem(*(NestedWorkItem*)child.Detach(), true);
        childrenPending.WaitUntilSet();
        KInvariant(NestedWorkItem::g_NumberDone == depthToTest);
    };

    Test(KtlSystem::GetDefaultKtlSystem().DefaultSystemThreadPool(), "KThreadPoolTest: TestNestedWorkItems: DefaultSystemThreadPool");
    Test(KtlSystem::GetDefaultKtlSystem().DefaultThreadPool(), "KThreadPoolTest: TestNestedWorkItems: DefaultThreadPool");

}


class DetachingWorkItem : public KThreadPool::WorkItem, public KShared<DetachingWorkItem>
{
    KThreadPool&        _ThreadPool;
    std::binary_semaphore& _CompEvent;
    KEvent&             _LastDoneEvent;

public:
    static LONG volatile    g_NumberDone;
    static LONG volatile    g_NumberToDo;

    DetachingWorkItem(KThreadPool& ThreadPool, std::binary_semaphore& CompEvent, KEvent& LastDoneEvent)
        :   _ThreadPool(ThreadPool),
            _CompEvent(CompEvent),
            _LastDoneEvent(LastDoneEvent)
    {
    }

    void
    Execute() override
    {
        // Cause the first work item to wait until the entire test (last work item + 1) has scheduled
        // and dispatched. Every even WI will Detach itself after it has queued an odd child. Odd
        // child WIs do not detach and do not wait on their child. This pattern exercises all of the
        // logic paths in the ThreadPool wrt detaching threads in and in combination with the per-
        // thread queue logic in UM.
        std::binary_semaphore childDone{0};

        LONG        myOrder = ++std::atomic_ref(g_NumberDone) - 1;

        if (myOrder == g_NumberToDo)
        {
            --std::atomic_ref(g_NumberDone);
            _LastDoneEvent.SetEvent();
            Release();
            return;
        }

        DetachingWorkItem::SPtr  child;

        child = _new(KTL_TAG_TEST, _ThreadPool.GetThisKtlSystem().GlobalPagedAllocator()) 
            DetachingWorkItem(_ThreadPool, childDone, _LastDoneEvent);

        // Keep ref on child for itself
        _ThreadPool.QueueWorkItem((DetachingWorkItem&)*child.Detach(), true);

        if ((myOrder & 0x01) == 0)
        {
            KInvariant(_ThreadPool.IsCurrentThreadOwned());
            _ThreadPool.DetachCurrentThread();      // Let the children go
            KInvariant(!_ThreadPool.IsCurrentThreadOwned());
            childDone.acquire();

            if (myOrder == 0)
            {
                // Wait for the last one to finish
                _LastDoneEvent.WaitUntilSet();
                _CompEvent.release();       // Signal parent
            }
            Release();
            return;
        }

        if ((myOrder & 0x01) == 1)
        {
            _CompEvent.release();       // Signal parent
            Release();
            return;
        }
    }
};

LONG volatile   DetachingWorkItem::g_NumberDone;
LONG volatile   DetachingWorkItem::g_NumberToDo;


void
TestDetachThread()
{
    KAllocator&         allocator = KtlSystem::GlobalNonPagedAllocator();
    KThreadPool&        threadPool = allocator.GetKtlSystem().DefaultSystemThreadPool();

    KTestPrintf("Starting: KThreadPoolTest: TestDetachThread\n");
    std::binary_semaphore childrenPending{0};

    DetachingWorkItem::g_NumberDone = 0;
    DetachingWorkItem::g_NumberToDo = 128;
    KEvent lastDone;


    DetachingWorkItem::SPtr    child = _new(KTL_TAG_TEST, allocator) DetachingWorkItem(threadPool, childrenPending, lastDone);

    threadPool.QueueWorkItem(*(DetachingWorkItem*)child.Detach(), true);
    childrenPending.acquire();
    KInvariant(DetachingWorkItem::g_NumberDone ==  DetachingWorkItem::g_NumberToDo);

}

//** Test coroutine form of ParameterizedWorkItem
#if defined(K_UseResumable)

ktl::Awaitable<void> TestParameterizedWorkItemAsync(KtlSystem& System)
{
    KAllocator&         allocator = System.GlobalNonPagedAllocator();
    KThreadPool&        threadPool = System.DefaultSystemThreadPool();
    using               MyWorkItemType = KThreadPool::ParameterizedWorkItem<KAsyncEvent&>;

    KAsyncEvent                     workItemProcessed;
    KAsyncEvent::WaitContext::SPtr  waitContext;

    KInvariant(ktl::status::succeeded(workItemProcessed.CreateWaitContext(KTL_TAG_TEST, allocator, waitContext)));

    MyWorkItemType::WorkItemProcessor worker = [](KAsyncEvent& CompletionEvent)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        CompletionEvent.SetEvent();
    };

    MyWorkItemType      workItem(workItemProcessed, worker);
    auto const minEndTimeExpected = std::chrono::steady_clock::now() + std::chrono::milliseconds(20);

    threadPool.QueueWorkItem(workItem);
    NTSTATUS status = co_await waitContext->StartWaitUntilSetAsync(nullptr);
    KInvariant(ktl::status::succeeded(status));
    KInvariant(std::chrono::steady_clock::now() >= minEndTimeExpected);

    co_return;
}

#endif

void TestParameterizedWorkItem()
{
    KAllocator&         allocator = KtlSystem::GlobalNonPagedAllocator();
    KThreadPool&        threadPool = allocator.GetKtlSystem().DefaultSystemThreadPool();
    using               MyWorkItemType = KThreadPool::ParameterizedWorkItem<KAutoResetEvent&>;
    
    KAutoResetEvent     workItemProcessed;
    MyWorkItemType::WorkItemProcessor worker = [](KAutoResetEvent& CompletionEvent)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        CompletionEvent.SetEvent();
    };

    MyWorkItemType      workItem(workItemProcessed, worker);
    auto const minEndTimeExpected = std::chrono::steady_clock::now() + std::chrono::milliseconds(20);

    threadPool.QueueWorkItem(workItem);
    workItemProcessed.WaitUntilSet();

    KInvariant(std::chrono::steady_clock::now() >= minEndTimeExpected);

    #if defined(K_UseResumable)
    ktl::SyncAwait(TestParameterizedWorkItemAsync(allocator.GetKtlSystem()));
    #endif

}

thread_local int        tls_TestCoreLoadingCount = 0;
bool                    TestCoreLoadingDone = false;
volatile int            TestCoreLoadingThreadCount = 0;
volatile LONGLONG       TotalTestCoreLoadingThreadCount = 0;
KThreadPool*            TestCoreLoadingThreadPool = nullptr;

void TestCoreLoading()
{
    KAllocator&         allocator = KtlSystem::GlobalNonPagedAllocator();
    TestCoreLoadingThreadPool = &allocator.GetKtlSystem().DefaultThreadPool();
    TestCoreLoadingThreadCount = TestCoreLoadingThreadPool->GetThreadCount();

    class MyWorkItemType : public KThreadPool::WorkItem
    {
    public:
        void Execute() override
        {
            if (tls_TestCoreLoadingCount == 0)
            {
                KTestPrintf("TestCoreLoading: Thread Start: %d\n", gettid());
            }
            tls_TestCoreLoadingCount++;
            ++std::atomic_ref(TotalTestCoreLoadingThreadCount);

            if (TestCoreLoadingDone)
            {
                KTestPrintf("TestCoreLoading: Thread Stop: %d; Count: %i\n", gettid(), tls_TestCoreLoadingCount);
            }
            else
            {
                // Not stopping - reprime workitem
                TestCoreLoadingThreadPool->QueueWorkItem(*this, false);
            }
        }
    };

    MyWorkItemType*     workItems = _newArray<MyWorkItemType>(KTL_TAG_TEST, allocator, TestCoreLoadingThreadCount);

    // Prime 1 WI / Core
    for (int ix = 0; ix < TestCoreLoadingThreadCount; ix++)
    {
        TestCoreLoadingThreadPool->QueueWorkItem(workItems[ix], false);
    }

    std::this_thread::sleep_for(std::chrono::seconds(1));               // let all threads display their entre'
    KTestPrintf("TestCoreLoading: Observe CPU loading for next 3mins - all cores should be 100%% loaded\n");
    std::this_thread::sleep_for(std::chrono::minutes(3));
    TestCoreLoadingDone = true;
    std::this_thread::sleep_for(std::chrono::seconds(1));

    _deleteArray<MyWorkItemType>(workItems);

    KTestPrintf("TestCoreLoading: %llu IOCP events processed over 3mins\n", TotalTestCoreLoadingThreadCount);
}

NTSTATUS
KThreadPoolTest(
    int argc, WCHAR* args[]
    )
{
    NTSTATUS status;

    KTestPrintf("KThreadPoolTest: START\n");
    
    status = KtlSystem::Initialize();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    TestParameterizedWorkItem();
    status = KThreadPoolTestX(argc, args);
    if (ktl::status::succeeded(status))
    {
        {
            TestDetachThread();
            TestNestedWorkItems();
        }
    }

    KtlSystem::Shutdown();

    KTestPrintf("KThreadPoolTest: COMPLETE: Status: %u\n", status);

    return status;
}

#if CONSOLE_TEST
int
main(int argc, char* args[])
{
    static_cast<void>(argc);
    static_cast<void>(args);

    return KThreadPoolTest(0, NULL) == STATUS_SUCCESS ? 0 : 1;
}
#endif
