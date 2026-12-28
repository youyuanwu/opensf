// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Threadpool.h"
#include "Common/WaitHandle.h"
#include "Common/MutexHandle.h"
#include <signal.h>
#include <unistd.h>
#include "Common/AssertWF.h"
#include "Common/Guid.h"
#include "Common/macro.h"
#include "Common/TimeSpan.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.os.error;

using boost::ut::expect;
using boost::ut::fatal;

using namespace std;

namespace Common
{
    Common::StringLiteral const TraceType("MutexTest");
    namespace MutexTest
    {

    void BasicTest(wstring const& mutexName)
    {
        auto mutex = MutexHandle::CreateUPtr(mutexName);
        expect(mutex->WaitOne(TimeSpan::Zero).IsSuccess()) << fatal;

        AutoResetEvent completed(false);
        Threadpool::Post([&mutexName, &completed]
        {
            auto mutex = MutexHandle::CreateUPtr(mutexName);
            auto error = mutex->WaitOne(TimeSpan::FromMilliseconds(100));
            Trace.WriteInfo(TraceType, "acquire on a different thread: {0}", error); 
            expect(!error.IsSuccess()) << fatal;
            completed.Set();
        });

        expect(completed.WaitOne(TimeSpan::FromSeconds(3))) << fatal;
        mutex->Release();

        Threadpool::Post([&mutexName, &completed]
        {
            auto mutex = MutexHandle::CreateUPtr(mutexName);
            auto error = mutex->WaitOne(TimeSpan::FromSeconds(3));
            Trace.WriteInfo(TraceType, "acquire on a different thread after release on main thread: {0}", error);
            expect(error.IsSuccess()) << fatal;
            completed.Set();
        });

        expect(completed.WaitOne(TimeSpan::FromSeconds(5))) << fatal;
    }

    static void Basic()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTest(L"Global\\MutexTestBasic");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void Basic2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTest(L"Global/MutexTestBasic2");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void Basic3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTest(L"/Global/MutexTest/Basic3");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void Basic4()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        BasicTest(L"Local\\Basic4`'~!@#$%^+_)(*&=-/.;[]|}{:>?<");
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#ifdef PLATFORM_UNIX

    static void MultiProcess()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        wstring mutexName(L"MutexMultiProcessTest." + Guid::NewGuid().ToString());

        int pipeToChild[2];
        ZeroRetValAssert(pipe(pipeToChild));
        int pipeToParent[2];
        ZeroRetValAssert(pipe(pipeToParent));

        auto pid = fork();
        if (pid == 0)
        {
            close(pipeToParent[0]);
            close(pipeToChild[1]);

            //Wait for parent process to lock first
            bool shouldStart = false;
            int retval = 0;
            do { retval = read(pipeToChild[0], &shouldStart, sizeof(shouldStart)); } while (retval < 0 && opensf::os::errno_is(std::errc::interrupted));

            Trace.WriteInfo(TraceType, "child process read shouldStart: {0}", shouldStart);
            Invariant(shouldStart);

            auto mutex2 = MutexHandle::CreateUPtr(mutexName);
            bool locked = mutex2->WaitOne(TimeSpan::Zero).IsSuccess();
            do { retval = write(pipeToParent[1], &locked, sizeof(locked)); } while (retval < 0 && opensf::os::errno_is(std::errc::interrupted));
            Invariant(retval == sizeof(locked));

            Trace.WriteInfo(TraceType, "child process exiting");
            _exit(0);
        }

        close(pipeToChild[0]);
        close(pipeToParent[1]);

        Trace.WriteInfo(TraceType, "parent acquiring mutex");
        auto mutex = MutexHandle::CreateUPtr(mutexName);
        expect(mutex->WaitOne(TimeSpan::Zero).IsSuccess()) << fatal;
        Trace.WriteInfo(TraceType, "parent acquired mutex");

        bool shouldStart = true;
        int retval = 0;
        do { retval = write(pipeToChild[1], &shouldStart, sizeof(shouldStart)); } while (retval < 0 && opensf::os::errno_is(std::errc::interrupted));
        expect(retval == sizeof(shouldStart)) << fatal;

        bool childLockSuccess = true;
        do { retval = read(pipeToParent[0], &childLockSuccess, sizeof(childLockSuccess)); } while (retval < 0 && opensf::os::errno_is(std::errc::interrupted));
        expect(retval == 1) << fatal;
        expect(!childLockSuccess) << fatal;

        Trace.WriteInfo(TraceType, "parent releasing mutex");
        mutex.reset();
        Trace.WriteInfo(TraceType, "parent released mutex");

        // Initialize pipes for the next fork 
        close(pipeToChild[1]);
        close(pipeToParent[0]);
        ZeroRetValAssert(pipe(pipeToChild));
        ZeroRetValAssert(pipe(pipeToParent));

        pid = fork();
        if (pid == 0)
        {
            close(pipeToParent[0]);
            close(pipeToChild[1]);

            auto mutex3 = MutexHandle::CreateUPtr(mutexName);
            bool locked = mutex3->WaitOne(TimeSpan::Zero).IsSuccess();
            do { retval = write(pipeToParent[1], &locked, sizeof(locked)); } while (retval < 0 && opensf::os::errno_is(std::errc::interrupted));
            Invariant(retval == sizeof(locked));

            Trace.WriteInfo(TraceType, "child process exiting");
            mutex3.reset();
            _exit(0);
        }

        close(pipeToChild[0]);
        close(pipeToParent[1]);

        childLockSuccess = false;
        do { retval = read(pipeToParent[0], &childLockSuccess, sizeof(childLockSuccess)); } while (retval < 0 && opensf::os::errno_is(std::errc::interrupted));
        expect(retval == 1) << fatal;
        expect(childLockSuccess) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void KillProcess()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        wstring mutexName(L"MutexTestKillProcess." + Guid::NewGuid().ToString());

        int pipeToChild[2];
        ZeroRetValAssert(pipe(pipeToChild));
        int pipeToParent[2];
        ZeroRetValAssert(pipe(pipeToParent));

        auto pid = fork();
        if (pid == 0)
        {
            close(pipeToParent[0]);
            close(pipeToChild[1]);

            auto mutex2 = MutexHandle::CreateUPtr(mutexName);
            bool locked = mutex2->WaitOne(TimeSpan::Zero).IsSuccess();
            Invariant(locked);

            bool shouldStart = true;
            int retval = 0;
            do { retval = write(pipeToParent[1], &shouldStart, sizeof(shouldStart)); } while (retval < 0 && opensf::os::errno_is(std::errc::interrupted));
            expect(retval == sizeof(shouldStart)) << fatal;

            Trace.WriteInfo(TraceType, "child holding mutex, waiting to be killed");
            AutoResetEvent(false).WaitOne();
            _exit(1);
        }
        expect(pid > 0) << fatal;

        close(pipeToChild[0]);
        close(pipeToParent[1]);

        //Wait for child process to lock first
        bool shouldStart = false;
        int retval = 0;
        do { retval = read(pipeToParent[0], &shouldStart, sizeof(shouldStart)); } while (retval < 0 && opensf::os::errno_is(std::errc::interrupted));
        expect(shouldStart) << fatal;

        Trace.WriteInfo(TraceType, "parent acquiring mutex");
        auto mutex = MutexHandle::CreateUPtr(mutexName);
        expect(!mutex->WaitOne(TimeSpan::Zero).IsSuccess()) << fatal;

        // kill child process
        expect(kill(pid, SIGKILL) == 0) << fatal;

        Trace.WriteInfo(TraceType, "parent acquiring mutex after killing child process");
        mutex = MutexHandle::CreateUPtr(mutexName);
        expect(mutex->WaitOne(TimeSpan::FromSeconds(3)).IsSuccess()) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

#endif

    static const boost::ut::suite<"MutexTest"> tests = []
    {
        using boost::ut::operator""_test;
        "MutexTest/Basic"_test = Basic;
        "MutexTest/Basic2"_test = Basic2;
        "MutexTest/Basic3"_test = Basic3;
        "MutexTest/Basic4"_test = Basic4;
#ifdef PLATFORM_UNIX
        "MutexTest/MultiProcess"_test = MultiProcess;
        "MutexTest/KillProcess"_test = KillProcess;
#endif
    };
    }
}
