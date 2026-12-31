// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AsyncExclusiveLock.h"
#include <cstdint>
#include <cmath>
#include "Common/AsyncOperation.h"
#include "Common/AsyncOperationFwd.h"
#include "Common/ComponentRoot.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Threadpool.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"

import std;
import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

namespace Common
{

    class LockTestAsyncOperation : public AsyncOperation
    {
    public:
        LockTestAsyncOperation(
            /* [in] */ AsyncExclusiveLock & lock,
            /* [in] */ std::uint64_t & number,
            TimeSpan timeout,
            AsyncCallback const & callback,
            AsyncOperationSPtr const & root)
        : AsyncOperation(callback, root)
        , lock_(lock)
        , number_(number)
        , timeout_(timeout)
        {
        }

        static ErrorCode End(AsyncOperationSPtr const & operation, /* [in] */ int & count)
        {
            auto casted = AsyncOperation::End<LockTestAsyncOperation>(operation);
            ++count;
            if (casted->Error.IsSuccess())
            {
                casted->lock_.Release(operation);
            }

            return casted->Error;
        }

    protected:
        void OnStart(AsyncOperationSPtr const & thisSPtr)
        {
            lock_.BeginAcquire(
                timeout_, 
                [this] (AsyncOperationSPtr const & lockOperation)
                {
                    OnLockAcquired(lockOperation);
                },
                thisSPtr);
        }

    private:
        void OnLockAcquired(AsyncOperationSPtr const & lockOperation)
        {        
            ErrorCode error = lock_.EndAcquire(lockOperation);
            if (error.IsSuccess())
            {
                // force this to go on a different thread
                Threadpool::Post(
                    [this, lockOperation]()
                    {
                        std::uint64_t numberVal = number_;
                        std::this_thread::sleep_for(std::chrono::milliseconds(50));
                        number_ = numberVal + number_;
                        std::this_thread::sleep_for(std::chrono::milliseconds(50));
                        number_ = numberVal + number_;
                        std::this_thread::sleep_for(std::chrono::milliseconds(50));
                        Trace.WriteInfo("Common::Test", "number is {0}; should be {1}", number_, numberVal * 3L);
                        expect(numberVal * 3L == number_) << fatal;
                        TryComplete(lockOperation->Parent, ErrorCode(ErrorCodeValue::Success));
                    });
            }
            else
            {
                TryComplete(lockOperation->Parent, error);
            }
        }

        AsyncExclusiveLock & lock_;
        std::uint64_t & number_;
        TimeSpan timeout_;
    };

    class LockTestSleeperAsyncOperation : public AsyncOperation
    {
    public:
        LockTestSleeperAsyncOperation(
            /* [in] */ AsyncExclusiveLock & lock,
            TimeSpan napTime,
            TimeSpan timeout,
            AsyncCallback const & callback,
            AsyncOperationSPtr const & root)
        : AsyncOperation(callback, root)
        , lock_(lock)
        , napTime_(napTime)
        , timeout_(timeout)
        {
        }

        static ErrorCode End(AsyncOperationSPtr const & operation, /* [in] */ int & count)
        {
            auto casted = AsyncOperation::End<LockTestSleeperAsyncOperation>(operation);
            ++count;
            casted->lock_.Release(operation);
            return casted->Error;
        }

    protected:
        void OnStart(AsyncOperationSPtr const & thisSPtr)
        {
            lock_.BeginAcquire(
                timeout_, 
                [this] (AsyncOperationSPtr const & lockOperation)
                {
                    OnLockAcquired(lockOperation);
                },
                thisSPtr);
        }

    private:
        void OnLockAcquired(AsyncOperationSPtr const & lockOperation)
        {        
            ErrorCode error = lock_.EndAcquire(lockOperation);
            if (error.IsSuccess())
            {
                // force this to go on a different thread
                Threadpool::Post(
                    [this, lockOperation]()
                    {
                        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<std::uint32_t>(napTime_.TotalMilliseconds())));
                        TryComplete(lockOperation->Parent, ErrorCode(ErrorCodeValue::Success));
                    });
            }
            else
            {
                TryComplete(lockOperation->Parent, error);
            }
        }

        AsyncExclusiveLock & lock_;
        TimeSpan napTime_;
        TimeSpan timeout_;
    };

    class TestRoot : public ComponentRoot
    {
    };

    namespace AsyncExclusiveLockTest
    {

    static void StressTest()
    {
        std::shared_ptr<TestRoot> root = std::make_shared<TestRoot>();
        int runs = 25;
        std::uint64_t number = 5;
        int count = 0;
        AsyncExclusiveLock asyncLock;
        AutoResetEvent reset(false);

        for (int i = 0; i < runs; ++i)
        {
            AsyncOperation::CreateAndStart<LockTestAsyncOperation>(
                asyncLock,
                number,
                TimeSpan::FromSeconds(19),
                [&count, &reset] (AsyncOperationSPtr const & testOperation)
                {
                    expect(LockTestAsyncOperation::End(testOperation, count).IsSuccess()) << fatal;
                    reset.Set();
                },
                root->CreateAsyncOperationRoot());
        }

        while (count < runs)
        {
            expect(reset.WaitOne(TimeSpan::FromSeconds(20))) << fatal;
        }

        std::uint64_t result = static_cast<std::uint64_t>(std::pow(3.0, runs)) * 5L;
        expect(result == number) << fatal;
    }

    static void TimeoutAfterFirstOperationTest()
    {
        std::shared_ptr<TestRoot> root = std::make_shared<TestRoot>();
        int attempts = 5;
        std::uint64_t number = 5;
        int count = 0;
        AsyncExclusiveLock asyncLock;
        AutoResetEvent reset(false);

        AsyncOperation::CreateAndStart<LockTestSleeperAsyncOperation>(
            asyncLock,
            TimeSpan::FromSeconds(2),
            TimeSpan::FromSeconds(5),
            [&count, &reset] (AsyncOperationSPtr const & testOperation)
            {
                expect(LockTestSleeperAsyncOperation::End(testOperation, count).IsSuccess()) << fatal;
                reset.Set();
            },
            root->CreateAsyncOperationRoot());

        for (int i = 0; i < attempts; ++i)
        {
            AsyncOperation::CreateAndStart<LockTestAsyncOperation>(
                asyncLock,
                number,
                TimeSpan::FromMilliseconds(10),
                [&count, &reset] (AsyncOperationSPtr const & testOperation)
                {
                    expect(LockTestAsyncOperation::End(testOperation, count).IsError(ErrorCodeValue::Timeout)) << fatal;
                    reset.Set();
                },
                root->CreateAsyncOperationRoot());
        }

        while (count < attempts + 1)
        {
            expect(reset.WaitOne(TimeSpan::FromSeconds(20))) << fatal;
        }

        expect(5 == number) << fatal;

        // make sure lock isn't stuck
        AsyncOperation::CreateAndStart<LockTestAsyncOperation>(
            asyncLock,
            number,
            TimeSpan::FromSeconds(2),
            [&count, &reset] (AsyncOperationSPtr const & testOperation)
            {
                expect(LockTestAsyncOperation::End(testOperation, count).IsSuccess()) << fatal;
                reset.Set();
            },
            root->CreateAsyncOperationRoot());
        expect(reset.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
        expect(15 == number) << fatal;
    }

    static void TryTimeoutFirstOperationTest()
    {
        std::shared_ptr<TestRoot> root = std::make_shared<TestRoot>();
        std::uint64_t number = 5;
        int count = 0;
        AsyncExclusiveLock asyncLock;
        AutoResetEvent reset(false);

        AsyncOperation::CreateAndStart<LockTestSleeperAsyncOperation>(
            asyncLock,
            TimeSpan::FromSeconds(2),
            TimeSpan::FromMilliseconds(1),
            [&count, &reset] (AsyncOperationSPtr const & testOperation)
            {
                expect(LockTestSleeperAsyncOperation::End(testOperation, count).IsSuccess()) << fatal;
                reset.Set();
            },
            root->CreateAsyncOperationRoot());

        expect(reset.WaitOne(TimeSpan::FromSeconds(20))) << fatal;

        // make sure lock isn't stuck
        AsyncOperation::CreateAndStart<LockTestAsyncOperation>(
            asyncLock,
            number,
            TimeSpan::FromSeconds(2),
            [&count, &reset] (AsyncOperationSPtr const & testOperation)
            {
                expect(LockTestAsyncOperation::End(testOperation, count).IsSuccess()) << fatal;
                reset.Set();
            },
            root->CreateAsyncOperationRoot());
        expect(reset.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
        expect(15 == number) << fatal;
    }

    static void TimeoutLeakTest()
    {
        auto root = std::make_shared<ComponentRoot>();
        AsyncExclusiveLock asyncLock;

        expect(asyncLock.Test_GetListSize() == 0) << fatal;
        
        ManualResetEvent event(false);

        // Acquire lock
        //
        auto operation = asyncLock.BeginAcquire(
            TimeSpan::FromSeconds(5), 
            [&event](AsyncOperationSPtr const &) { event.Set(); },
            root->CreateAsyncOperationRoot());

        event.WaitOne();

        auto error = asyncLock.EndAcquire(operation);
        expect(error.IsSuccess()) << fatal;
        expect(asyncLock.Test_GetListSize() == 1) << fatal;

        // Timeout waiting on lock
        //
        event.Reset();

        operation = asyncLock.BeginAcquire(
            TimeSpan::FromSeconds(5), 
            [&event](AsyncOperationSPtr const &) { event.Set(); },
            root->CreateAsyncOperationRoot());

        expect(asyncLock.Test_GetListSize() == 2) << fatal;

        event.WaitOne();

        error = asyncLock.EndAcquire(operation);
        expect(error.IsError(ErrorCodeValue::Timeout)) << fatal;

        // The timed out waiter should be released from the waiting list
        //
        expect(asyncLock.Test_GetListSize() == 1) << fatal;
    }

    static const boost::ut::suite<"AsyncExclusiveLockTest"> tests = []
    {
        using boost::ut::operator""_test;
        "AsyncExclusiveLockTest/StressTest"_test = StressTest;
        "AsyncExclusiveLockTest/TimeoutAfterFirstOperationTest"_test = TimeoutAfterFirstOperationTest;
        "AsyncExclusiveLockTest/TryTimeoutFirstOperationTest"_test = TryTimeoutFirstOperationTest;
        "AsyncExclusiveLockTest/TimeoutLeakTest"_test = TimeoutLeakTest;
    };
    }
}
