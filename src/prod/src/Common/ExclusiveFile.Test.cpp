// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/WaitHandle.h"
#include "Common/ExclusiveFile.h"
#include "Common/AssertWF.h"
#include "Common/TimeSpan.h"

import std;
import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

using namespace std;

namespace Common
{
    class TestExclusiveFile
    {
    };    

    void TestAccessForThreadCount(int threadCount)
    {
        std::atomic<int> counter{0};
        std::atomic<int> running{threadCount};
        AutoResetEvent completed;
        vector<jthread> threads;
        for (int i = 0; i < threadCount; ++i)
        {
            threads.emplace_back([&]
            {
                for (int iteration = 0; iteration < 10; ++iteration)
                {
                    ExclusiveFile lock(L"ExclusiveFile.lock");
                    auto error = lock.Acquire(TimeSpan::MaxValue);
                    CODING_ERROR_ASSERT(error.IsSuccess());
                    ++counter;
                    CODING_ERROR_ASSERT(counter.load() == 1);
                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                    CODING_ERROR_ASSERT(counter.load() == 1);
                    --counter;
                }
                if (--running == 0) completed.Set();
            });
        }
        expect(completed.WaitOne(TimeSpan::FromSeconds(60))) << fatal;
    }

    namespace ExclusiveFileTest
    {
    struct Cases : TestExclusiveFile
    {
        void TestAccess();
    };

    void Cases::TestAccess()
    {
        TestAccessForThreadCount(1);
        TestAccessForThreadCount(5);
    }

    static const boost::ut::suite<"ExclusiveFileTest"> tests = []
    {
        using boost::ut::operator""_test;
        "ExclusiveFileTest/TestAccess"_test = [] { Cases().TestAccess(); };
    };
    }
}
