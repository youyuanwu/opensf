// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Threadpool.h"
#include <windows.h>
#include "Common/Stopwatch.h"
#include "Common/StringLiteral.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"

import boost.ut;
import opensf.common.tracing;

using boost::ut::expect;
using boost::ut::fatal;

using namespace std;

Common::StringLiteral const TraceType("ThreadpoolTest");

namespace Common
{
    //
    // Basic Threadpool test
    //
    namespace ThreadpoolTest
    {

//     // Intentional infinite recursion
//#pragma warning ( disable : 717)
//    static void CauseStackOverflow()
//    {
//        char arr[4096];
//        CauseStackOverflow();
//    }
//
//#pragma warning ( default : 717)
//
//    static LONG WINAPI VectorExceptionHandler(PEXCEPTION_POINTERS pException)
//    {
//        if (pException->ExceptionRecord->ExceptionCode == EXCEPTION_STACK_OVERFLOW)
//        {
//            ::RaiseFailFastException(NULL, NULL, 1);
//        }
//
//        return EXCEPTION_CONTINUE_SEARCH;
//    }
//
//    //
//    // This would assert because we are causing a stack overflow. Leaving this
//    // code commented, incase we want to do a quick test later.
//    //
//    BOOST_AUTO_TEST_CASE(ThreadpoolStackOverflowTest)
//    {
//        ManualResetEvent waitHandle(false);
//
//        AddVectoredExceptionHandler(1, VectorExceptionHandler);
//        Threadpool::Post(
//            [&waitHandle]() ->void
//        {
//            CauseStackOverflow();
//        });
//
//        waitHandle.WaitOne(TimeSpan::MaxValue);
//    }
    
    static void BasicThreadpoolTest()
    {
        ManualResetEvent waitHandle(false);

        Threadpool::Post(
            [&waitHandle]() -> void
        {
            Trace.WriteInfo(TraceType, "Callback()");
            waitHandle.Set();
        });

        waitHandle.WaitOne(TimeSpan::MaxValue);
    }

    //
    // Basic Threadpool test with state
    //
    static void BasicThreadpoolTestWithState()
    {
        ManualResetEvent waitHandle(false);

        {
            int state = 42;
            Threadpool::Post(
                [&waitHandle, state]() -> void
            {
                std::this_thread::sleep_for(std::chrono::seconds(2));
                Trace.WriteInfo(TraceType, "Callback({0})", state);
                waitHandle.Set();
            });
        }

        Trace.WriteInfo(TraceType, "Waiting for callback");
        waitHandle.WaitOne(TimeSpan::MaxValue);
    }

    //
    // Delayed callback test
    //
    static void DelayedCallbackTest()
    {
        ManualResetEvent waitHandle(false);

        Stopwatch stopwatch;

        stopwatch.Start();

        Threadpool::Post(
            [&waitHandle, &stopwatch]() -> void
            {
                stopwatch.Stop();
                Trace.WriteInfo(TraceType, "Callback()");
                waitHandle.Set();
            },
            TimeSpan::FromSeconds(3));

        Trace.WriteInfo(TraceType, "Waiting for callback");
        waitHandle.WaitOne(TimeSpan::MaxValue);

        Trace.WriteInfo(TraceType, "Delay = {0}", stopwatch.Elapsed);
        TimeSpan accuracyMargin = TimeSpan::FromMilliseconds(1000);
        expect(TimeSpan::FromSeconds(3) <= (stopwatch.Elapsed + accuracyMargin)) << fatal;
    }

    static const boost::ut::suite<"ThreadpoolTest"> tests = []
    {
        using boost::ut::operator""_test;
        "ThreadpoolTest/BasicThreadpoolTest"_test = BasicThreadpoolTest;
        "ThreadpoolTest/BasicThreadpoolTestWithState"_test = BasicThreadpoolTestWithState;
        "ThreadpoolTest/DelayedCallbackTest"_test = DelayedCallbackTest;
    };
    }
}
