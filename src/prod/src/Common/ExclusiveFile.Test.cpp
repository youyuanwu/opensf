// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ExclusiveFile.h"
#include <memory>
#include <stddef.h>
#include <windows.h>
#include "Common/AssertWF.h"
#include "Common/Atomics.h"
#include "Common/macro.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

using namespace std;

namespace Common
{
    class TestExclusiveFile
    {
    };    

    static atomic_long counter(0);
    static atomic_long runningThreads(0);
    static shared_ptr<AutoResetEvent> allThreadsCompleted;

    DWORD _stdcall TestAccessThreadCallback(void *)
    {
        const int iterationCount = 10;
        wstring path = L"ExclusiveFile.lock";

        for (int i=0; i<iterationCount; i++)
        {
            ExclusiveFile lock(path);
            lock.Acquire(TimeSpan::MaxValue);

            ++counter;
            CODING_ERROR_ASSERT(counter.load() == 1);
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            CODING_ERROR_ASSERT(counter.load() == 1);
            --counter;
        }

        if (--runningThreads == 0) allThreadsCompleted->Set();

        return 0;
    }

    void TestAccessForThreadCount(int threadCount)
    {
        runningThreads.store(threadCount);
        allThreadsCompleted = make_shared<AutoResetEvent>(false);

        vector<HANDLE> threads;
        for (int i=0; i<threadCount; i++)
        {
            threads.push_back(CreateThread(NULL, 0, TestAccessThreadCallback, NULL, 0, NULL));
        }

        expect(allThreadsCompleted->WaitOne(TimeSpan::FromSeconds(60))) << fatal;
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
