// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ReaderQueue.h"
#include "Common/AsyncOperation.h"
#include "Common/DateTime.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Stopwatch.h"
#include "Common/Threadpool.h"
#include "Common/TimeSpan.h"
#include "Common/Utility.h"
#include "Common/WaitHandle.h"

import std;
import boost.ut;
import opensf.common.formatting;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{


    typedef std::shared_ptr<AsyncOperation> AsyncOperationSPtr;
    typedef std::shared_ptr<ReaderQueue<int>> ReaderQueueSPtr;

    static ManualResetEvent readerDoneEvent(false);

    //
    // Basic enqueue/dequeue sequence
    //
    namespace TestReaderQueue
    {

    static void BasicEnqueueDequeue()
    {
        ReaderQueueSPtr queue = ReaderQueue<int>::Create();
        std::unique_ptr<int> resultSPtr;

        bool success = queue->EnqueueAndDispatch(std::make_unique<int>(142));
        std::clog << formatString("Enqueue result = '{0}'", success) << '\n';
        expect(success) << fatal;

        readerDoneEvent.Reset();

        AsyncOperationSPtr contextSPtr = queue->BeginDequeue(
            TimeSpan::MaxValue, 
            [&queue, &resultSPtr](AsyncOperationSPtr const & operationSPtr) -> void
            {
                ErrorCode err = queue->EndDequeue(operationSPtr, resultSPtr);
                    
                std::clog << formatString("Error code = '{0}'", static_cast<int>(err.ReadValue())) << '\n';
                expect(err.IsError(ErrorCodeValue::Success)) << fatal;

                readerDoneEvent.Set();
            }, 
            AsyncOperationSPtr());

        readerDoneEvent.WaitOne(TimeSpan::MaxValue);

        std::clog << formatString("BeginDequeue use_count = '{0}'", contextSPtr.use_count()) << '\n';
        expect(1 == contextSPtr.use_count()) << fatal;

        // Abort before accessing result
        queue->Abort();

        std::clog << formatString("Dequeue result = '{0}'", *resultSPtr.get()) << '\n';
        expect(142 == *resultSPtr.get()) << fatal;
    }
        
    //
    // Basic dequeue/enqueue - dequeue completion should wait for enqueue
    //
    static void BasicDequeueEnqueue()
    {
        ReaderQueueSPtr queue = ReaderQueue<int>::Create();
            
        queue->BeginDequeue(
            TimeSpan::MaxValue,
            [&queue] (AsyncOperationSPtr contextSPtr)
            -> void
            {
                std::unique_ptr<int> resultSPtr;
                ErrorCode err = queue->EndDequeue(contextSPtr, resultSPtr);

                std::clog << formatString("Dequeue result = '{0}'", *resultSPtr.get()) << '\n';
                expect(242 == *resultSPtr.get()) << fatal;

                std::clog << formatString(
                    "Error code = '{0}'", 
                    static_cast<int>(err.ReadValue())) << '\n';
                expect(err.IsError(ErrorCodeValue::Success)) << fatal;
            }, 
            AsyncOperationSPtr());

        // Don't need waitHandle in this testcase - the following call should dispatch in the same thread
        bool success = queue->EnqueueAndDispatch(std::make_unique<int>(242));

        std::clog << formatString("Enqueue result = '{0}'", success) << '\n';
        expect(success) << fatal;

        queue->Abort();
    }
        
    //
    // Basic abort behavior - blocks enqueues and dequeues
    //
    static void BasicAbort()
    {
        ReaderQueueSPtr queue = ReaderQueue<int>::Create();

        for (int ix = 0; ix < 3; ++ix)
        {
            bool success = queue->EnqueueAndDispatch(std::make_unique<int>(3421 + ix));
            std::clog << formatString("Enqueue result = '{0}'", success) << '\n';
            expect(success) << fatal;
        }

        std::clog << formatString("Item Count = '{0}'", queue->ItemCount) << '\n';
        expect(3 == queue->ItemCount) << fatal;

        queue->Abort();

        ManualResetEvent queueDrainedEvent;
        Stopwatch stopwatch;

        stopwatch.Start();

        queue->BeginWaitForQueueToDrain(
            [&queue, &queueDrainedEvent, &stopwatch](AsyncOperationSPtr const & asyncOperation) -> void
            {
                stopwatch.Stop();

                ErrorCode err = queue->EndWaitForQueueToDrain(asyncOperation);
                expect(err.IsSuccess()) << Common::formatString("{0}", wformatString(
                        "Scheduled WaitForQueueToDrain returned error code = '{0}'", 
                        static_cast<int>(err.ReadValue())).c_str()) << fatal;
                queueDrainedEvent.Set();

                expect(queue->ItemCount == 0) << "Queue has 0 items after WaitForQueueToDrain returns" << fatal;
            },
            AsyncOperationSPtr());

        // Since the items are cleared on abort,
        // this should return immediately
        queueDrainedEvent.WaitOne();
        TimeSpan accuracyMargin = TimeSpan::FromMilliseconds(1000);
        std::clog << formatString(
            "Delay WaitForQueueToDrain = '{0}'. Acceptable delay = '{1}'", 
            stopwatch.ElapsedMilliseconds,
            accuracyMargin) << '\n';
        expect(stopwatch.Elapsed <= accuracyMargin) << "After Abort, WaitForQueueToDrain should return immediately" << fatal;
                      
        for (int ix = 0; ix < 2; ++ix)
        {
            bool success = queue->EnqueueAndDispatch(std::make_unique<int>(3424 + ix));
            std::clog << formatString("Enqueue result = '{0}'", success) << '\n';
            expect(!(success)) << fatal;

            std::unique_ptr<int> resultSPtr;
            readerDoneEvent.Reset();
                
            queue->BeginDequeue(
                TimeSpan::MaxValue, 
                [&queue, &resultSPtr](AsyncOperationSPtr const & operationSPtr) -> void
                {
                    ErrorCode err = queue->EndDequeue(operationSPtr, resultSPtr);
        
                    std::clog << formatString(
                        "Error code = '{0}'", 
                        static_cast<int>(err.ReadValue())) << '\n';
                    expect(err.IsError(ErrorCodeValue::Success)) << fatal;

                    readerDoneEvent.Set();
                }, 
                AsyncOperationSPtr());
                
            readerDoneEvent.WaitOne(TimeSpan::MaxValue);

            std::clog << formatString(
                "Dequeue result = '{0}'", 
                (resultSPtr.get() == nullptr ? 0 : *resultSPtr.get())) << '\n';
            expect(nullptr == resultSPtr.get()) << fatal;
        }

        std::clog << formatString("Item Count = '{0}'", queue->ItemCount) << '\n';
        expect(0 == queue->ItemCount) << fatal;
    }

    //
    // Basic close behavior - blocks Enqueue(), allows Dequeue()
    // Basic abort behavior - blocks both operations
    //
    static void BasicCloseAbort()
    {
        ReaderQueueSPtr queue = ReaderQueue<int>::Create();

        for (int ix = 0; ix < 3; ++ix)
        {
            bool success = queue->EnqueueAndDispatch(std::make_unique<int>(3421 + ix));
            expect(success) << Common::formatString("{0}", wformatString("Enqueue result = '{0}'", success).c_str()) << fatal;
        }

        queue->Close();

        DateTime queueDrainedTime;
        ManualResetEvent queueDrainedEvent;
        queue->BeginWaitForQueueToDrain(
            [&queue, &queueDrainedTime, &queueDrainedEvent](AsyncOperationSPtr const & asyncOperation) -> void
            {
                ErrorCode err = queue->EndWaitForQueueToDrain(asyncOperation);
                expect(err.IsSuccess()) << Common::formatString("{0}", wformatString(
                        "Scheduled WaitForQueueToDrain returned error code = '{0}'", 
                        static_cast<int>(err.ReadValue())).c_str()) << fatal;
                expect(queue->ItemCount == 0) << "Queue has 0 items after WaitForQueueToDrain returns" << fatal;
                queueDrainedTime = DateTime::Now();
                queueDrainedEvent.Set();
            },
            AsyncOperationSPtr());

        for (int ix = 0; ix < 2; ++ix)
        {
            bool success = queue->EnqueueAndDispatch(std::make_unique<int>(3424 + ix));
            expect(!(success)) << Common::formatString("{0}", wformatString("Enqueue result = '{0}'", success).c_str()) << fatal;
        }

        for (int ix = 0; ix < 5; ++ix)
        {
            std::unique_ptr<int> resultSPtr;
                
            readerDoneEvent.Reset();

            queue->BeginDequeue(
                TimeSpan::MaxValue, 
                [&queue, &resultSPtr](AsyncOperationSPtr const & operationSPtr) -> void 
                {
                    ErrorCode err = queue->EndDequeue(operationSPtr, resultSPtr);
                    expect(err.IsError(ErrorCodeValue::Success)) << Common::formatString("{0}", wformatString(
                            "Error code = '{0}'", 
                            static_cast<int>(err.ReadValue())).c_str()) << fatal;

                    readerDoneEvent.Set();
                }, 
                AsyncOperationSPtr());

            readerDoneEvent.WaitOne(TimeSpan::MaxValue);

            std::clog << formatString(
                "Dequeue result = '{0}'", 
                (resultSPtr.get() == nullptr ? 0 : *resultSPtr.get())) << '\n';

            if (ix < 3)
            {
                expect((3421 + ix) == *resultSPtr.get()) << "Dequeue returned correct number" << fatal;
            }
            else
            {
                expect(nullptr == resultSPtr.get()) << "Dequeue returned expected null" << fatal;
            }
        }

        queueDrainedEvent.WaitOne();
        expect(queueDrainedTime <= DateTime::Now()) << "Queue should be drained when all items are dequeued" << fatal;
        
        queue->Abort();

        for (int ix = 0; ix < 2; ++ix)
        {
            bool success = queue->EnqueueAndDispatch(std::make_unique<int>(3424 + ix));
            expect(!(success)) << Common::formatString("{0}", wformatString("Enqueue result = '{0}'", success).c_str()) << fatal;

            std::unique_ptr<int> resultSPtr;
                
            readerDoneEvent.Reset();

            queue->BeginDequeue(
                TimeSpan::MaxValue,
                [&queue, &resultSPtr](AsyncOperationSPtr const & operationSPtr) -> void
                {
                    ErrorCode err = queue->EndDequeue(operationSPtr, resultSPtr);

                    expect(err.IsError(ErrorCodeValue::Success)) << Common::formatString("{0}", wformatString("Error code = '{0}'", static_cast<int>(err.ReadValue())).c_str()) << fatal;
                        
                    readerDoneEvent.Set();
                },
                AsyncOperationSPtr());

            readerDoneEvent.WaitOne();
                
            expect(nullptr == resultSPtr.get()) << Common::formatString("{0}", wformatString("Dequeue result = '{0}'", (resultSPtr.get() == nullptr ? 0 : *resultSPtr.get())).c_str()) << fatal;
        }
    }

    //
    // Asynchronous Timeout
    //
    static void AsynchronousTimeout()
    {
        ReaderQueueSPtr queue = ReaderQueue<int>::Create();

        ManualResetEvent waitHandle(false);

        Stopwatch stopwatch;

        stopwatch.Start();

        queue->BeginDequeue(
            TimeSpan::FromSeconds(5),
            [&waitHandle, &queue, &stopwatch](AsyncOperationSPtr contextSPtr)
            -> void
            {
                stopwatch.Stop();

                std::unique_ptr<int> resultSPtr;
                ErrorCode err = queue->EndDequeue(contextSPtr, resultSPtr);
                std::clog << formatString("Dequeue result = '{0}'", (resultSPtr.get() == nullptr ? 0 : *resultSPtr.get())) << '\n';
                std::clog << formatString("Error code = '{0}'", static_cast<int>(err.ReadValue())) << '\n';

                expect(nullptr == resultSPtr.get()) << fatal;
                expect(err.IsError(ErrorCodeValue::Timeout)) << fatal;
                waitHandle.Set();
            },
            AsyncOperationSPtr());

        waitHandle.WaitOne(TimeSpan::MaxValue);

        std::clog << formatString("Delay = '{0}'", stopwatch.ElapsedMilliseconds) << '\n';
        TimeSpan accuracyMargin = TimeSpan::FromMilliseconds(1000);
        expect((stopwatch.Elapsed + accuracyMargin) >= TimeSpan::FromSeconds(5)) << fatal;

        std::clog << formatString("Pending readers = '{0}'", queue->PendingReaderCount) << '\n';
        expect(0 == queue->PendingReaderCount) << fatal;

        std::clog << formatString("Pending dispatch = '{0}'", queue->PendingDispatchCount) << '\n';
        expect(0 == queue->PendingDispatchCount) << fatal;
    }

    //
    // Basic enqueue but dispatch later
    //
    static void BasicEnqueueWithoutDispatch()
    {
        ReaderQueueSPtr queue = ReaderQueue<int>::Create();

        queue->BeginDequeue(
            TimeSpan::MaxValue,
            [&queue] (AsyncOperationSPtr contextSPtr)
            -> void
            {
                std::unique_ptr<int> resultSPtr;
                ErrorCode err = queue->EndDequeue(contextSPtr, resultSPtr);

                std::clog << formatString("Error code = '{0}'", static_cast<int>(err.ReadValue())) << '\n';
                expect(err.IsError(ErrorCodeValue::Success)) << fatal;

                std::clog << formatString("Dequeue result = '{0}'", *resultSPtr.get()) << '\n';
                expect(442 == *resultSPtr.get()) << fatal;

            }, 
            AsyncOperationSPtr());

        std::clog << formatString("Pending readers = '{0}'", queue->PendingReaderCount) << '\n';
        expect(1 == queue->PendingReaderCount) << fatal;

        std::clog << formatString("Pending dispatch = '{0}'", queue->PendingDispatchCount) << '\n';
        expect(0 == queue->PendingDispatchCount) << fatal;

        bool success = queue->EnqueueWithoutDispatch(std::make_unique<int>(442));
        std::clog << formatString("Enqueue result = '{0}'", success) << '\n';
        expect(success) << fatal;

        std::clog << formatString("Pending readers = '{0}'", queue->PendingReaderCount) << '\n';
        expect(0 == queue->PendingReaderCount) << fatal;

        std::clog << formatString("Pending dispatch = '{0}'", queue->PendingDispatchCount) << '\n';
        expect(1 == queue->PendingDispatchCount) << fatal;

        queue->Dispatch();

        std::clog << formatString("Pending readers = '{0}'", queue->PendingReaderCount) << '\n';
        expect(0 == queue->PendingReaderCount) << fatal;

        std::clog << formatString("Pending dispatch = '{0}'", queue->PendingDispatchCount) << '\n';
        expect(0 == queue->PendingDispatchCount) << fatal;

        queue->Abort();
    }

    //
    // Basic multi-threaded test
    //
    static void BasicMultiThreaded()
    {
        ReaderQueueSPtr queue = ReaderQueue<int>::Create();
        ManualResetEvent waitHandle(false);
        const int numItems = 100;

        Threadpool::Post([&queue,&waitHandle, &numItems]() -> void
            {
                for (int ix = 0; ix < numItems; ++ix)
                {
                    queue->EnqueueAndDispatch(std::make_unique<int>(ix));
                }
            });

        int results[numItems];
        Threadpool::Post([&queue,&waitHandle,&results,&numItems]() -> void
            {
                int count = 0;
                std::unique_ptr<int> resultSPtr;
                ReaderQueueSPtr &innerQueue = queue;

                do
                {
                    readerDoneEvent.Reset();

                    innerQueue->BeginDequeue(
                        TimeSpan::MaxValue,
                        [&innerQueue, &resultSPtr](AsyncOperationSPtr const & operationSPtr) -> void
                        {
                            ErrorCode err = innerQueue->EndDequeue(operationSPtr, resultSPtr);
                            readerDoneEvent.Set();
                            if(!err.IsSuccess()) 
                            {
                                expect(false) << "EndDequeue returned error" << fatal;
                            }
                        },
                        AsyncOperationSPtr());

                    readerDoneEvent.WaitOne();

                    const int index = *resultSPtr.get();
                    results[index] = index;

                    ++count;
                } while (count < numItems);

                waitHandle.Set();
            });

        std::clog << formatString("Waiting for queue to drain ...") << '\n';
        waitHandle.WaitOne();

        std::clog << formatString("Verifying item values ...") << '\n';
        for (int ix = 0; ix < numItems; ++ix)
        {
            if(ix != results[ix])
            {
                expect(false) << formatString("Error: {0} != {1}", ix, results[ix]) << fatal;
            }
        }
        std::clog << formatString("Queue drained. Item values verified.") << '\n';

        queue->Abort();
    }
        
    //
    // Slow readers multi-threaded test
    // Readers should continue to drain queue after writers are done
    //
    static void SlowReadersMultiThreaded()
    {
        ReaderQueueSPtr queue = ReaderQueue<int>::Create();
        ManualResetEvent waitHandle(false);
        const int numItems = 100;

        Threadpool::Post([&queue,&waitHandle, &numItems]() -> void
            {
                for (int ix = 0; ix < numItems; ++ix)
                {
                    queue->EnqueueAndDispatch(std::make_unique<int>(ix));
                }

                queue->Close();
            });

        int results[numItems];
        Threadpool::Post([&queue,&waitHandle,&results,&numItems]() -> void
            {
                int count = 0;
                std::unique_ptr<int> resultSPtr;
                ReaderQueueSPtr &innerQueue = queue;

                do
                {
                    readerDoneEvent.Reset();
                    innerQueue->BeginDequeue(
                        TimeSpan::MaxValue,
                        [&innerQueue, &resultSPtr](AsyncOperationSPtr const & operationSPtr) -> void
                        {
                            ErrorCode err = innerQueue->EndDequeue(operationSPtr, resultSPtr);
                            readerDoneEvent.Set();
                            if(!err.IsSuccess()) 
                            {
                                expect(false) << "EndDequeue returned error" << fatal;
                            }
                        },
                        AsyncOperationSPtr());

                    readerDoneEvent.WaitOne(TimeSpan::MaxValue);

                    const int index = *resultSPtr.get();
                    results[index] = index;

                    ++count;
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                } while (count < numItems);

                waitHandle.Set();
            });

        std::clog << formatString("Waiting for queue to drain ...") << '\n';
        waitHandle.WaitOne();

        std::clog << formatString("Verifying item values ...") << '\n';
        for (int ix = 0; ix < numItems; ++ix)
        {
            if(ix != results[ix])
            {
                expect(false) << formatString("Error: {0} != {1}", ix, results[ix]) << fatal;
            }
        }
        std::clog << formatString("Queue drained. Item values verified.") << '\n';

        queue->Abort();
    }

    static const boost::ut::suite<"TestReaderQueue"> tests = []
    {
        using boost::ut::operator""_test;
        "TestReaderQueue/BasicEnqueueDequeue"_test = BasicEnqueueDequeue;
        "TestReaderQueue/BasicDequeueEnqueue"_test = BasicDequeueEnqueue;
        "TestReaderQueue/BasicAbort"_test = BasicAbort;
        "TestReaderQueue/BasicCloseAbort"_test = BasicCloseAbort;
        "TestReaderQueue/AsynchronousTimeout"_test = AsynchronousTimeout;
        "TestReaderQueue/BasicEnqueueWithoutDispatch"_test = BasicEnqueueWithoutDispatch;
        "TestReaderQueue/BasicMultiThreaded"_test = BasicMultiThreaded;
        "TestReaderQueue/SlowReadersMultiThreaded"_test = SlowReadersMultiThreaded;
    };
    }
}
