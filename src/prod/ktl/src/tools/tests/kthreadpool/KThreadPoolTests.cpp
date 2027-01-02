/*++

Copyright (c) Microsoft Corporation

Module Name:

    KThreadPoolTests.cpp

Abstract:

    This file contains test case implementations.

--*/
#include <cinttypes>

import std;
import opensf.ktl;
import opensf.os.process;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;


class TestWorkItem : public KThreadPool::WorkItem {

    public:

        TestWorkItem(
            );

        void
        Execute() override;

        bool
        Wait(
            );

    private:

        KEvent _Event;
        std::atomic<std::int32_t> _RefCount;

};

TestWorkItem::TestWorkItem(
    )
{
    _RefCount = 6;
}

void
TestWorkItem::Execute(
    )
{
    auto const r = --_RefCount;

    KtlSystem& system = KtlSystem::GetDefaultKtlSystem();

    switch (r) {
        case 0:
            ktl::Invariant(!system.DefaultSystemThreadPool().IsCurrentThreadOwned(),
                "!system.DefaultSystemThreadPool().IsCurrentThreadOwned()");
            ktl::Invariant(system.DefaultThreadPool().IsCurrentThreadOwned(),
                "system.DefaultThreadPool().IsCurrentThreadOwned()");
            _Event.SetEvent();
            break;

        case 1:
            ktl::Invariant(!system.DefaultThreadPool().IsCurrentThreadOwned(),
                "!system.DefaultThreadPool().IsCurrentThreadOwned()");
            system.DefaultThreadPool().QueueWorkItem(*this);
            break;

        case 2:
            ktl::Invariant(!system.DefaultThreadPool().IsCurrentThreadOwned(),
                "!system.DefaultThreadPool().IsCurrentThreadOwned()");
            system.DefaultSystemThreadPool().QueueWorkItem(*this);
            break;

        case 3:
            ktl::Invariant(!system.DefaultSystemThreadPool().IsCurrentThreadOwned(),
                "!system.DefaultSystemThreadPool().IsCurrentThreadOwned()");
            ktl::Invariant(system.DefaultThreadPool().IsCurrentThreadOwned(),
                "system.DefaultThreadPool().IsCurrentThreadOwned()");
            system.DefaultSystemThreadPool().QueueWorkItem(*this);
            break;

        case 4:
            ktl::Invariant(!system.DefaultSystemThreadPool().IsCurrentThreadOwned(),
                "!system.DefaultSystemThreadPool().IsCurrentThreadOwned()");
            ktl::Invariant(system.DefaultThreadPool().IsCurrentThreadOwned(),
                "system.DefaultThreadPool().IsCurrentThreadOwned()");
            system.DefaultThreadPool().QueueWorkItem(*this);
            break;

        case 5:
            system.DefaultThreadPool().QueueWorkItem(*this);
            break;

        default:
            ktl::Invariant(false, "false");
            break;

    }
}

bool
TestWorkItem::Wait(
    )
{
    _Event.WaitUntilSet();
    return _RefCount == 0;
}



void TestSwitchPools()
{
    TestWorkItem testWorkItem;
    TestWorkItem testWorkItem2;

    std::printf("Starting KThreadPoolTest test\n");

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

    expect(testWorkItem2.Wait());
    expect(testWorkItem.Wait());
}


class NestedWorkItem : public KThreadPool::WorkItem, public KShared<NestedWorkItem>
{
    KThreadPool&        _ThreadPool;
    KEvent&             _CompEvent;
    std::uint32_t       _DepthToDo;
    std::uint32_t       _DepthDone;
    static std::thread::id g_ThreadId;
    static std::uint8_t* g_TestAddr;

public:
    inline static std::atomic<std::uint32_t> g_NumberDone{0};

    NestedWorkItem(KThreadPool& ThreadPool, std::uint32_t DepthToDo, std::uint32_t DepthDone, KEvent& CompEvent)
        :   _CompEvent(CompEvent),
            _DepthToDo(DepthToDo),
            _DepthDone(DepthDone),
            _ThreadPool(ThreadPool)
    {
    }

    void
    Execute() override
    {
        std::uint8_t bigStackObj[4096];
        ++g_NumberDone;

        // Level 1 is note one of our thread pool threads - it's the test main thread.
        if (_DepthDone == 2)
        {
            g_ThreadId = std::this_thread::get_id();
            g_TestAddr = bigStackObj;
        }

        if (_DepthDone > 2)
        {
            // Prove we are still executing on the same thread and at the same stack depth
            ktl::Invariant(std::this_thread::get_id() == g_ThreadId, "std::this_thread::get_id() == g_ThreadId");
            ktl::Invariant(bigStackObj == g_TestAddr, "bigStackObj == g_TestAddr");
        }

        if (_DepthToDo != _DepthDone)
        {
            NestedWorkItem::SPtr  child;

            child = new (KTL_TAG_TEST, _ThreadPool.GetThisKtlSystem().GlobalPagedAllocator())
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
std::uint8_t* NestedWorkItem::g_TestAddr;



void
TestNestedWorkItems()
{
    KAllocator&         allocator = KtlSystem::GlobalNonPagedAllocator();

    auto Test = [&](KThreadPool& ThreadPool, char const* TestName)
    {
        std::printf("Starting: %s\n", TestName);
        constexpr std::uint32_t depthToTest = 1024;
        KEvent              childrenPending(false);

        NestedWorkItem::g_NumberDone = 0;

        NestedWorkItem::SPtr child = new (KTL_TAG_TEST, allocator) NestedWorkItem(ThreadPool, depthToTest, 1, childrenPending);

        ThreadPool.QueueWorkItem(*(NestedWorkItem*)child.Detach(), true);
        childrenPending.WaitUntilSet();
        expect(NestedWorkItem::g_NumberDone == depthToTest) << fatal;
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
    inline static std::atomic<std::uint32_t> g_NumberDone{0};
    static constexpr std::uint32_t g_NumberToDo = 128;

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

        auto const myOrder = g_NumberDone.fetch_add(1);

        if (myOrder == g_NumberToDo)
        {
            --g_NumberDone;
            _LastDoneEvent.SetEvent();
            Release();
            return;
        }

        DetachingWorkItem::SPtr  child;

        child = new (KTL_TAG_TEST, _ThreadPool.GetThisKtlSystem().GlobalPagedAllocator())
            DetachingWorkItem(_ThreadPool, childDone, _LastDoneEvent);

        // Keep ref on child for itself
        _ThreadPool.QueueWorkItem((DetachingWorkItem&)*child.Detach(), true);

        if ((myOrder & 0x01) == 0)
        {
            ktl::Invariant(_ThreadPool.IsCurrentThreadOwned(), "_ThreadPool.IsCurrentThreadOwned()");
            _ThreadPool.DetachCurrentThread();      // Let the children go
            ktl::Invariant(!_ThreadPool.IsCurrentThreadOwned(), "!_ThreadPool.IsCurrentThreadOwned()");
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


void
TestDetachThread()
{
    KAllocator&         allocator = KtlSystem::GlobalNonPagedAllocator();
    KThreadPool&        threadPool = allocator.GetKtlSystem().DefaultSystemThreadPool();

    std::printf("Starting: KThreadPoolTest: TestDetachThread\n");
    std::binary_semaphore childrenPending{0};

    DetachingWorkItem::g_NumberDone = 0;
    KEvent lastDone;


    DetachingWorkItem::SPtr    child = new (KTL_TAG_TEST, allocator) DetachingWorkItem(threadPool, childrenPending, lastDone);

    threadPool.QueueWorkItem(*(DetachingWorkItem*)child.Detach(), true);
    childrenPending.acquire();
    expect(DetachingWorkItem::g_NumberDone ==  DetachingWorkItem::g_NumberToDo) << fatal;

}

//** Test coroutine form of ParameterizedWorkItem

ktl::Awaitable<bool> TestParameterizedWorkItemAsync(KtlSystem& System)
{
    KAllocator&         allocator = System.GlobalNonPagedAllocator();
    KThreadPool&        threadPool = System.DefaultSystemThreadPool();
    using               MyWorkItemType = KThreadPool::ParameterizedWorkItem<KAsyncEvent&>;

    KAsyncEvent                     workItemProcessed;
    KAsyncEvent::WaitContext::SPtr  waitContext;

    if (!ktl::status::succeeded(workItemProcessed.CreateWaitContext(KTL_TAG_TEST, allocator, waitContext)))
    {
        co_return false;
    }

    MyWorkItemType::WorkItemProcessor worker = [](KAsyncEvent& CompletionEvent)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        CompletionEvent.SetEvent();
    };

    MyWorkItemType      workItem(workItemProcessed, worker);
    auto const minEndTimeExpected = std::chrono::steady_clock::now() + std::chrono::milliseconds(20);

    threadPool.QueueWorkItem(workItem);
    ktl::StatusCode status = co_await waitContext->StartWaitUntilSetAsync(nullptr);
    co_return ktl::status::succeeded(status) && std::chrono::steady_clock::now() >= minEndTimeExpected;
}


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

    expect(std::chrono::steady_clock::now() >= minEndTimeExpected) << fatal;

}

thread_local std::uint64_t tls_TestCoreLoadingCount = 0;
std::atomic<bool> TestCoreLoadingDone{false};
std::atomic<std::uint64_t> TotalTestCoreLoadingThreadCount{0};
KThreadPool*            TestCoreLoadingThreadPool = nullptr;

void TestCoreLoading()
{
    KAllocator&         allocator = KtlSystem::GlobalNonPagedAllocator();
    TestCoreLoadingThreadPool = &allocator.GetKtlSystem().DefaultThreadPool();
    auto const threadCount = TestCoreLoadingThreadPool->GetThreadCount();

    class MyWorkItemType : public KThreadPool::WorkItem
    {
    public:
        void Execute() override
        {
            if (tls_TestCoreLoadingCount == 0)
            {
                std::printf("TestCoreLoading: Thread Start: %" PRIu64 "\n", opensf::os::thread_id());
            }
            tls_TestCoreLoadingCount++;
            ++TotalTestCoreLoadingThreadCount;

            if (TestCoreLoadingDone)
            {
                std::printf("TestCoreLoading: Thread Stop: %" PRIu64 "; Count: %" PRIu64 "\n",
                            opensf::os::thread_id(), tls_TestCoreLoadingCount);
            }
            else
            {
                // Not stopping - reprime workitem
                TestCoreLoadingThreadPool->QueueWorkItem(*this, false);
            }
        }
    };

    MyWorkItemType* workItems = _newArray<MyWorkItemType>(KTL_TAG_TEST, allocator, threadCount);

    // Prime 1 WI / Core
    for (std::uint32_t ix = 0; ix < threadCount; ix++)
    {
        TestCoreLoadingThreadPool->QueueWorkItem(workItems[ix], false);
    }

    std::this_thread::sleep_for(std::chrono::seconds(1));               // let all threads display their entre'
    std::printf("TestCoreLoading: Observe CPU loading for next 3mins - all cores should be 100%% loaded\n");
    std::this_thread::sleep_for(std::chrono::minutes(3));
    TestCoreLoadingDone = true;
    std::this_thread::sleep_for(std::chrono::seconds(1));

    _deleteArray<MyWorkItemType>(workItems);

    std::printf("TestCoreLoading: %" PRIu64 " IOCP events processed over 3mins\n", TotalTestCoreLoadingThreadCount.load());
}

namespace
{
    const boost::ut::suite<"KThreadPool"> tests = []
    {
        using boost::ut::operator""_test;
        "KThreadPool/ParameterizedWorkItem"_test = [] { TestParameterizedWorkItem(); };
        "KThreadPool/ParameterizedWorkItemAsync"_test = []
        {
            expect(ktl::SyncAwait(TestParameterizedWorkItemAsync(KtlSystem::GetDefaultKtlSystem())));
        };
        "KThreadPool/SwitchPools"_test = [] { TestSwitchPools(); };
        "KThreadPool/Detach"_test = [] { TestDetachThread(); };
        "KThreadPool/NestedWorkItems"_test = [] { TestNestedWorkItems(); };
    };
}
