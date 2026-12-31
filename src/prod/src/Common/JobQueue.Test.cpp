// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/JobQueue.h"
#include <stddef.h>
#include "Common/AssertWF.h"
#include "Common/ComponentRoot.h"
#include "Common/Config.h"
#include "Common/JobQueueDequePolicyHelper.h"
#include "Common/RwLock.h"
#include "Common/Threadpool.h"
#include "Common/TimeSpan.h"
#include "Common/Utility.h"
#include "Common/WaitHandle.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;

namespace Common
{
    class JobQueueTest
    {
    };

    class JobRoot : public ComponentRoot
    {
    public:
        JobRoot()
            : processedJobs_(0), timedoutJobs_(0), queueFullJobs_(0)
        {
        }

        __declspec(property(get = get_ProcessedItems)) std::vector<int> const& ProcessedItems;
        std::vector<int> const& get_ProcessedItems() { return processedItems_; }

        void AddProcessedItem(int item)
        {
            AcquireWriteLock lock(lock_);

            processedItems_.push_back(item);
        }

        class TestJobItem;                                                 
        class TestJobItemWithWait;
        class TestJobItemWithoutOnQueueFullMethod;
        class TestJobItemWithOnQueueFullMethod;
        class TestJobItemWithCloseWait;

        std::atomic_long processedJobs_;
        std::atomic_long timedoutJobs_;
        std::atomic_long queueFullJobs_;

    private:
        RWLOCK(JobQueueTest, lock_);
        std::vector<int> processedItems_;
    };

    class JobRoot::TestJobItem : public CommonTimedJobItem<JobRoot>
    {
    public:
        TestJobItem(JobRoot &owner, int itemNumber)
            : CommonTimedJobItem(TimeSpan::Zero)
            , owner_(owner)
            , itemNumber_(itemNumber)
        {
        }

        virtual void Process(JobRoot &)
        {
            ++owner_.processedJobs_;
        }

        virtual void OnTimeout(JobRoot &)
        {
            ++owner_.timedoutJobs_;
        }

        virtual void OnQueueFull(JobRoot &, std::size_t) override
        {
            ++owner_.queueFullJobs_;
        }

        JobRoot &owner_;
        int itemNumber_;
    };

    class JobRoot::TestJobItemWithWait : public CommonTimedJobItem<JobRoot>
    {
    public:
        TestJobItemWithWait(
            JobRoot &owner, 
            int itemNumber, 
            ManualResetEvent &processingStartedEvent, 
            std::shared_ptr<ManualResetEvent> blockJobProcessingEvent = nullptr)
            : CommonTimedJobItem(TimeSpan::MaxValue)
            , owner_(owner)
            , itemNumber_(itemNumber)
            , processingStartedEvent_(processingStartedEvent)
            , blockJobProcessingEventPtr_(blockJobProcessingEvent)
        {
        }

        virtual void Process(JobRoot &)
        {
            processingStartedEvent_.Set();
            if (blockJobProcessingEventPtr_)
            {
                blockJobProcessingEventPtr_->WaitOne();
            }

            owner_.AddProcessedItem(itemNumber_);
        }

        virtual void OnTimeout(JobRoot &)
        {
            ++owner_.timedoutJobs_;
        }

        virtual void OnQueueFull(JobRoot &, std::size_t)
        {
            ++owner_.queueFullJobs_;
        }

        JobRoot &owner_;
        int itemNumber_;
        ManualResetEvent &processingStartedEvent_;
        std::shared_ptr<ManualResetEvent> blockJobProcessingEventPtr_;
    };

    class JobRoot::TestJobItemWithoutOnQueueFullMethod
    {
    public:

        TestJobItemWithoutOnQueueFullMethod(
            std::shared_ptr<JobRoot> owner = nullptr,
            std::shared_ptr<ManualResetEvent> processingStartedEvent = nullptr,
            std::shared_ptr<AutoResetEvent> blockJobProcessingEvent = nullptr)
            : blockJobProcessingEventPtr_(blockJobProcessingEvent)
            , owner_(owner)
            , processingStartedEvent_(processingStartedEvent)
        {
        }

        bool ProcessJob(JobRoot &)
        {
            Process(*owner_);
            return true;
        }

        virtual void Process(JobRoot &)
        {
            processingStartedEvent_->Set();
            if (blockJobProcessingEventPtr_)
            {
                blockJobProcessingEventPtr_->WaitOne();
            }
        }

        std::shared_ptr<ManualResetEvent> processingStartedEvent_;
        std::shared_ptr<AutoResetEvent> blockJobProcessingEventPtr_;
        std::shared_ptr<JobRoot> owner_;
    };

    class JobRoot::TestJobItemWithOnQueueFullMethod
    {
    public:

        TestJobItemWithOnQueueFullMethod(
            std::shared_ptr<JobRoot> owner = nullptr,
            std::shared_ptr<ManualResetEvent> processingStartedEvent = nullptr,
            std::shared_ptr<AutoResetEvent> blockJobProcessingEvent = nullptr)
            : blockJobProcessingEventPtr_(blockJobProcessingEvent)
            , owner_(owner)
            , processingStartedEvent_(processingStartedEvent)
        {
        }

        bool ProcessJob(JobRoot &)
        {
            Process(*owner_);
            return true;
        }

        virtual void Process(JobRoot &)
        {
            processingStartedEvent_->Set();
            if (blockJobProcessingEventPtr_)
            {
                blockJobProcessingEventPtr_->WaitOne();
            }
        }

        virtual void OnQueueFull(JobRoot &, std::size_t)
        {
            ++owner_->queueFullJobs_;
        }
    private:

        std::shared_ptr<ManualResetEvent> processingStartedEvent_;
        std::shared_ptr<AutoResetEvent> blockJobProcessingEventPtr_;
        std::shared_ptr<JobRoot> owner_;
    };

    class JobRoot::TestJobItemWithCloseWait
    {
    public:
    
        TestJobItemWithCloseWait(
            std::weak_ptr<JobRoot> owner = std::weak_ptr<JobRoot>(),
            std::shared_ptr<ManualResetEvent> jobItemCloseStarted = nullptr,
            std::shared_ptr<ManualResetEvent> rootClosedEvent = nullptr)
            : owner_(owner)
            , jobItemCloseStarted_(jobItemCloseStarted)
            , rootClosedEvent_(rootClosedEvent)
        {
        }

        bool ProcessJob(JobRoot &)
        {
            Process(*owner_.lock());
            return true;
        }

        virtual void Process(JobRoot &)
        {
        }

        virtual void Close(JobRoot &)
        {
            jobItemCloseStarted_->Set();
            if (rootClosedEvent_)
            {
                rootClosedEvent_->WaitOne();
            }

            //cannot use boost test macro here as it might run after exiting boost test case
            ASSERT_IFNOT(owner_.lock(), "JobRoot::TestJobItemWithCloseWait::Close: owner_.lock() failed");
        }

        std::weak_ptr<JobRoot> owner_;
        std::shared_ptr<ManualResetEvent> jobItemCloseStarted_;
        std::shared_ptr<ManualResetEvent> rootClosedEvent_;
    };

    class IAsyncJobQueue
    {
    public:
        virtual void OnJobItemComplete() = 0;
    };

    class AsyncJobItem
    {
    public:
        AsyncJobItem(
            /* [in] */ IAsyncJobQueue & jobQueue,
            /* [in] */ std::atomic_long & activeJobCounter,
            int delayMillis)
            : jobQueue_(jobQueue)
            , activeJobCounter_(activeJobCounter)
            , delayMillis_(delayMillis)
            , event_(false)
        {
        }

        bool ProcessJob(ComponentRoot &)
        {
            auto count = ++activeJobCounter_;

            Threadpool::Post([this, count]() 
            { 
                Trace.WriteInfo("AsyncJobItem", "+active={0}", count);

                std::this_thread::sleep_for(std::chrono::milliseconds(delayMillis_));

                auto postCount = --activeJobCounter_; 

                Trace.WriteInfo("AsyncJobItem", "-active={0}", postCount);
                
                jobQueue_.OnJobItemComplete();
                event_.Set();
            });

            return false;
        }

        void WaitForCompletion()
        {
            event_.WaitOne();
        }

    private:
        IAsyncJobQueue & jobQueue_;
        std::atomic_long & activeJobCounter_;
        int delayMillis_;
        ManualResetEvent event_;
    };

    class AsyncJobQueue 
        : public JobQueue<std::shared_ptr<AsyncJobItem>, ComponentRoot>
        , public IAsyncJobQueue
    {
    public:
        AsyncJobQueue(ComponentRoot & root, int limit) : JobQueue(
            L"AsyncJobQueue",
            root,
            false, // forceEnqueue
            limit) // maxThreads
        {
            this->SetAsyncJobs(true);
        }

        void OnJobItemComplete() override
        {
            this->CompleteAsyncJob();
        }
    };

    //
    // TEST METHODS
    //
    namespace JobQueueTestSuite
    {
    struct Cases : JobQueueTest
    {
        void AsyncJobQueueTest();
        void JobItemsTimeoutTest();
        void QueueFullMethodCallTest();
        void QueueFullMethodCallTestNoMethodInJobItem();
        void QueueFullTest();
        void FifoTest();
        void LifoTest();
        void FifoLifoTest();
    };

    void Cases::AsyncJobQueueTest()
    {
        Config cfg;

        int throttleLimit = 10;
        int jobItemDelayMillis = 1500;
        bool isTestComplete = false;
        ManualResetEvent verifyEvent(false);

        auto root = std::make_shared<ComponentRoot>();
        auto jobQueue = std::make_shared<AsyncJobQueue>(*root, throttleLimit);
        std::atomic_long activeJobCounter(0);
        std::vector<std::shared_ptr<AsyncJobItem>> jobItems;

        Threadpool::Post([&]()
        {
            while (!isTestComplete)
            {
                auto count = activeJobCounter.load();
                expect(count <= throttleLimit) << fatal;

                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }

            verifyEvent.Set();
        });

        for (auto iteration=0; iteration<2; ++iteration)
        {
            Trace.WriteInfo("AsyncJobQueueTest", "*** Test iteration {0}", iteration+1);

            jobItems.clear();

            for (auto ix=0; ix<throttleLimit * 10; ++ix)
            {
                jobItems.push_back(std::make_shared<AsyncJobItem>(*jobQueue, activeJobCounter, jobItemDelayMillis));
            }

            expect(activeJobCounter.load() == 0) << fatal;

            for (auto const & jobItem : jobItems)
            {
                auto job = jobItem;
                jobQueue->Enqueue(std::move(job));
            }

            for (auto const & jobItem : jobItems)
            {
                jobItem->WaitForCompletion();
            }

            expect(activeJobCounter.load() == 0) << fatal;

            expect(jobQueue->Test_HighestActiveThreads == throttleLimit) << fatal;

            jobQueue->Test_ResetHighestActiveThreads();
        }

        isTestComplete = true;

        verifyEvent.WaitOne();
    }

    void Cases::JobItemsTimeoutTest()
    {
        std::shared_ptr<JobRoot> jobRoot = std::make_shared<JobRoot>();
        std::unique_ptr<CommonTimedJobQueue<JobRoot>> jobQueue;

        jobQueue = std::make_unique<CommonTimedJobQueue<JobRoot>>(
            L"JobQueueTest",
            *jobRoot,
            false,
            0);

        for (int i = 0; i < 1000; ++i)
        {
            jobQueue->Enqueue(std::make_unique<JobRoot::TestJobItem>(*jobRoot, i));
        }

        std::this_thread::sleep_for(std::chrono::seconds(30));
        expect(jobRoot->processedJobs_.load() == 0) << fatal;
        expect(jobRoot->timedoutJobs_.load() == 1000) << fatal;
        jobQueue->Close();
    }

    void Cases::QueueFullMethodCallTest()
    {
        std::shared_ptr<JobRoot> jobRoot = std::make_shared<JobRoot>();
        std::unique_ptr<JobQueue<JobRoot::TestJobItemWithOnQueueFullMethod, JobRoot>> jobQueueNonEncapsulated;

        jobQueueNonEncapsulated = std::make_unique<JobQueue<JobRoot::TestJobItemWithOnQueueFullMethod, JobRoot>>(
            L"QueueFullTestNoEncapsulationNoMethod",
            *jobRoot,
            false,
            1,
            nullptr,
            5
            );

        int enqueueFailuresWithMethod = 0;
        std::shared_ptr<ManualResetEvent> jobProcessingStarted = std::make_shared<ManualResetEvent>();
        std::shared_ptr<AutoResetEvent> event = std::make_shared<AutoResetEvent>();
        
        expect(jobQueueNonEncapsulated->Enqueue(JobRoot::TestJobItemWithOnQueueFullMethod(jobRoot, jobProcessingStarted, event))) << fatal;
        //
        // Wait for the job queue thread pickup the first job and block, so that additional items get queued in the jobqueue
        //
        jobProcessingStarted->WaitOne();

        for (int i = 1; i < 10; ++i)
        {
            if (!jobQueueNonEncapsulated->Enqueue(JobRoot::TestJobItemWithOnQueueFullMethod(jobRoot, jobProcessingStarted)))
            {
                ++enqueueFailuresWithMethod;
            }
        }

        expect(enqueueFailuresWithMethod == 4) << fatal;
        expect(jobRoot->queueFullJobs_.load() == 4) << fatal;
        event->Set();
        std::this_thread::sleep_for(std::chrono::seconds(10));
        jobQueueNonEncapsulated->Close();
    }

/* Test case disabled due to flakiness from timing issue. TODO: fix timing issue.
    BOOST_AUTO_TEST_CASE(JobItemCloseRootAfterClosed)
    {
        shared_ptr<JobRoot> jobRoot = make_shared<JobRoot>();
        unique_ptr<JobQueue<JobRoot::TestJobItemWithCloseWait, JobRoot>> jobQueue;

        jobQueue = make_unique<JobQueue<JobRoot::TestJobItemWithCloseWait, JobRoot>>(
            L"JobQueueWithCloseWaitTest",
            *jobRoot);

        std::shared_ptr<ManualResetEvent> jobItemCloseStarted = make_shared<ManualResetEvent>();
        std::shared_ptr<ManualResetEvent> rootClosed = make_shared<ManualResetEvent>();
        
        VERIFY_IS_TRUE(jobQueue->Enqueue(JobRoot::TestJobItemWithCloseWait(jobRoot, jobItemCloseStarted, rootClosed)));
        //
        // Wait for the job queue thread to call Close, then close the root before it dereferences it
        //
        jobItemCloseStarted->WaitOne();
        jobRoot.reset();
        jobQueue->Close();
        rootClosed->Set();
    }
*/

    void Cases::QueueFullMethodCallTestNoMethodInJobItem()
    {
        std::shared_ptr<JobRoot> jobRoot = std::make_shared<JobRoot>();

        std::unique_ptr<JobQueue<JobRoot::TestJobItemWithoutOnQueueFullMethod, JobRoot>> jobQueueNonEncapsulatedNoMethod;

        jobQueueNonEncapsulatedNoMethod = std::make_unique<JobQueue<JobRoot::TestJobItemWithoutOnQueueFullMethod, JobRoot>>(
            L"QueueFullTestNoEncapsulationWithMethod",
            *jobRoot,
            false,
            1,
            nullptr,
            5
            );

        int enqueueFailuresNoMethod = 0;
        std::shared_ptr<ManualResetEvent> jobProcessingStarted = std::make_shared<ManualResetEvent>();
        std::shared_ptr<AutoResetEvent> event = std::make_shared<AutoResetEvent>();

        expect(jobQueueNonEncapsulatedNoMethod->Enqueue(JobRoot::TestJobItemWithoutOnQueueFullMethod(jobRoot, jobProcessingStarted, event))) << fatal;

        //
        // Wait for the job queue thread pickup the first job and block, so that additional items get queued in the jobqueue
        //
        jobProcessingStarted->WaitOne();

        for (int i = 1; i < 10; ++i)
        {
            if (!jobQueueNonEncapsulatedNoMethod->Enqueue(JobRoot::TestJobItemWithoutOnQueueFullMethod(jobRoot, jobProcessingStarted)))
            {
                ++enqueueFailuresNoMethod;
            }
        }

        expect(enqueueFailuresNoMethod == 4) << fatal;
        expect(jobRoot->queueFullJobs_.load() == 0) << fatal;
        event->Set();
        std::this_thread::sleep_for(std::chrono::seconds(10));
        jobQueueNonEncapsulatedNoMethod->Close();
    }

    void Cases::QueueFullTest()
    {
        std::shared_ptr<JobRoot> jobRoot = std::make_shared<JobRoot>();
        std::unique_ptr<CommonTimedJobQueue<JobRoot>> jobQueue;

        jobQueue = std::make_unique<CommonTimedJobQueue<JobRoot>>(
            L"QueueFullTest",
            *jobRoot,
            false,
            1,
            nullptr,
            5);

        int enqueueFailures = 0;
        ManualResetEvent jobProcessingStarted;
        std::shared_ptr<ManualResetEvent> event = std::make_shared<ManualResetEvent>();
        expect(jobQueue->Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, 0, jobProcessingStarted, event))) << fatal;
        
        //
        // Wait for the job queue thread pickup the first job and block, so that additional items get queued in the jobqueue
        //
        jobProcessingStarted.WaitOne();

        for (int i = 1; i < 10; ++i)
        {
            if (!jobQueue->Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, i, jobProcessingStarted)))
            {
                ++enqueueFailures;
            }
        }

        expect(enqueueFailures == 4) << fatal;
        expect(jobRoot->queueFullJobs_.load() == 4) << fatal;
        event->Set();
        std::this_thread::sleep_for(std::chrono::seconds(10));
        jobQueue->Close();
    }

    void Cases::FifoTest()
    {
        std::shared_ptr<JobRoot> jobRoot = std::make_shared<JobRoot>();

        CommonTimedJobQueue<JobRoot> jobQueue(
            L"LifoTest",
            *jobRoot,
            false, // ForceEnqueue
            1, // ThreadCount
            nullptr, // PerformanceCounters
            5,  // QueueSize
            Common::DequePolicy::Fifo);

        ManualResetEvent jobProcessingStarted;
        std::shared_ptr<ManualResetEvent> jobProcessingBlocked = std::make_shared<ManualResetEvent>();

        int numberOfEnqueuedItems = 0;
        expect(jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted, jobProcessingBlocked))) << fatal;
        numberOfEnqueuedItems++;

        //
        // Wait for the job queue thread pickup the first job and block, so that additional items get queued in the jobqueue
        //
        jobProcessingStarted.WaitOne();


        for (int i = 0; i < 10; i++)
        {
            if (jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted)))
            {
                numberOfEnqueuedItems++;
            }
        }

        jobProcessingBlocked->Set();

        std::this_thread::sleep_for(std::chrono::seconds(10));

        expect(jobRoot->ProcessedItems.size() == numberOfEnqueuedItems) << fatal;
        expect(wformatString(jobRoot->ProcessedItems) == L"(1 2 3 4 5 6)") << fatal;

        //
        // Enqueue some some items to the job queue. The processing order should remain Fifo
        //
        jobProcessingStarted.Reset();
        jobProcessingBlocked->Reset();

        expect(jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted, jobProcessingBlocked))) << fatal;
        numberOfEnqueuedItems++;

        jobProcessingStarted.WaitOne();

        for (int i = 0; i < 3; i++)
        {
            if (jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted)))
            {
                numberOfEnqueuedItems++;
            }
        }

        jobProcessingBlocked->Set();

        std::this_thread::sleep_for(std::chrono::seconds(10));

        expect(jobRoot->ProcessedItems.size() == numberOfEnqueuedItems) << fatal;
        expect(wformatString(jobRoot->ProcessedItems) == L"(1 2 3 4 5 6 7 8 9 10)") << fatal;

        jobQueue.Close();

    }

    void Cases::LifoTest()
    {
        std::shared_ptr<JobRoot> jobRoot = std::make_shared<JobRoot>();

        CommonTimedJobQueue<JobRoot> jobQueue(
            L"LifoTest",
            *jobRoot,
            false, // ForceEnqueue
            1, // ThreadCount
            nullptr, // PerformanceCounters
            5,  // QueueSize
            Common::DequePolicy::Lifo);

        ManualResetEvent jobProcessingStarted;
        std::shared_ptr<ManualResetEvent> jobProcessingBlocked = std::make_shared<ManualResetEvent>();

        int numberOfEnqueuedItems = 0;
        expect(jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted, jobProcessingBlocked))) << fatal;
        numberOfEnqueuedItems++;

        //
        // Wait for the job queue thread pickup the first job and block, so that additional items get queued in the jobqueue
        //
        jobProcessingStarted.WaitOne();


        for (int i = 0; i < 10; i++)
        {
            if (jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted)))
            {
                numberOfEnqueuedItems++;
            }
        }

        jobProcessingBlocked->Set();

        std::this_thread::sleep_for(std::chrono::seconds(10));

        expect(jobRoot->ProcessedItems.size() == numberOfEnqueuedItems) << fatal;
        expect(wformatString(jobRoot->ProcessedItems) == L"(1 6 5 4 3 2)") << fatal;

        //
        // Enqueue some some items to the job queue. The processing order should remain Lifo
        //
        jobProcessingStarted.Reset();
        jobProcessingBlocked->Reset();

        expect(jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted, jobProcessingBlocked))) << fatal;
        numberOfEnqueuedItems++;

        jobProcessingStarted.WaitOne();

        for (int i = 0; i < 3; i++)
        {
            if (jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted)))
            {
                numberOfEnqueuedItems++;
            }
        }

        jobProcessingBlocked->Set();

        std::this_thread::sleep_for(std::chrono::seconds(10));

        expect(jobRoot->ProcessedItems.size() == numberOfEnqueuedItems) << fatal;
        expect(wformatString(jobRoot->ProcessedItems) == L"(1 6 5 4 3 2 7 10 9 8)") << fatal;

        jobQueue.Close();

    }

    void Cases::FifoLifoTest()
    {
        std::shared_ptr<JobRoot> jobRoot = std::make_shared<JobRoot>();

        CommonTimedJobQueue<JobRoot> jobQueue(
            L"LifoTest",
            *jobRoot,
            false, // ForceEnqueue
            1, // ThreadCount
            nullptr, // PerformanceCounters
            5,  // QueueSize
            Common::DequePolicy::FifoLifo);

        ManualResetEvent jobProcessingStarted;
        std::shared_ptr<ManualResetEvent> jobProcessingBlocked = std::make_shared<ManualResetEvent>();

        int numberOfEnqueuedItems = 0;
        expect(jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted, jobProcessingBlocked))) << fatal;
        numberOfEnqueuedItems++;

        //
        // Wait for the job queue thread pickup the first job and block, so that additional items get queued in the jobqueue
        //
        jobProcessingStarted.WaitOne();

        
        for (int i = 0; i < 10; i++)
        {
            if (jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted)))
            {
                numberOfEnqueuedItems++;
            }
        }

        jobProcessingBlocked->Set();

        std::this_thread::sleep_for(std::chrono::seconds(10));

        expect(jobRoot->ProcessedItems.size() == numberOfEnqueuedItems) << fatal;
        expect(wformatString(jobRoot->ProcessedItems) == L"(1 6 5 4 3 2)") << fatal;

        //
        // Enqueue some items to the job queue. The processing order should remain should back to Fifo
        //
        jobProcessingStarted.Reset();
        jobProcessingBlocked->Reset();

        expect(jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted, jobProcessingBlocked))) << fatal;
        numberOfEnqueuedItems++;

        jobProcessingStarted.WaitOne();

        for (int i = 0; i < 3; i++)
        {
            if (jobQueue.Enqueue(std::make_unique<JobRoot::TestJobItemWithWait>(*jobRoot, numberOfEnqueuedItems + 1, jobProcessingStarted)))
            {
                numberOfEnqueuedItems++;
            }
        }

        jobProcessingBlocked->Set();

        std::this_thread::sleep_for(std::chrono::seconds(10));

        expect(jobRoot->ProcessedItems.size() == numberOfEnqueuedItems) << fatal;
        expect(wformatString(jobRoot->ProcessedItems) == L"(1 6 5 4 3 2 7 8 9 10)") << fatal;

        jobQueue.Close();

    }

    static const boost::ut::suite<"JobQueueTestSuite"> tests = []
    {
        using boost::ut::operator""_test;
        "JobQueueTestSuite/AsyncJobQueueTest"_test = [] { Cases().AsyncJobQueueTest(); };
        "JobQueueTestSuite/JobItemsTimeoutTest"_test = [] { Cases().JobItemsTimeoutTest(); };
        "JobQueueTestSuite/QueueFullMethodCallTest"_test = [] { Cases().QueueFullMethodCallTest(); };
        "JobQueueTestSuite/QueueFullMethodCallTestNoMethodInJobItem"_test = [] { Cases().QueueFullMethodCallTestNoMethodInJobItem(); };
        "JobQueueTestSuite/QueueFullTest"_test = [] { Cases().QueueFullTest(); };
        "JobQueueTestSuite/FifoTest"_test = [] { Cases().FifoTest(); };
        "JobQueueTestSuite/LifoTest"_test = [] { Cases().LifoTest(); };
        "JobQueueTestSuite/FifoLifoTest"_test = [] { Cases().FifoLifoTest(); };
    };
    }
}
