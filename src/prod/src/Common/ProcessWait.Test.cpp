// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessWait.h"
import opensf.win32.security;
import opensf.win32.records;
import opensf.win32.errors;
#include <ktl.h>
#include <signal.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "Common/Atomics.h"
#include "Common/CommonConfig.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Handle.h"
#include "Common/ProcessUtility.h"
#include "Common/StringLiteral.h"
#include "Common/Threadpool.h"
#include "Common/TimeSpan.h"
#include "Common/WaitHandle.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.os.error;

using boost::ut::expect;
using boost::ut::fatal;

Common::StringLiteral const TraceType("ProcessWaitTest");

namespace
{
    struct ChildExitGate
    {
        pid_t pid;
        int release;
        bool exited = false;
    };
    thread_local ChildExitGate* gateOnWait = nullptr;
}

extern "C" pid_t __real_waitpid(pid_t pid, int* status, int options);
extern "C" pid_t __wrap_waitpid(pid_t pid, int* status, int options)
{
    if (gateOnWait && gateOnWait->pid == pid && options == WNOHANG)
    {
        // OnStart holds the waiter lock. Let the child exit before this waitpid
        // runs, without letting the SIGCHLD loop reap it first.
        auto gate = std::exchange(gateOnWait, nullptr);
        close(std::exchange(gate->release, -1));
        siginfo_t info{};
        int result;
        do { result = waitid(P_PID, pid, &info, WEXITED | WNOWAIT); }
        while (result < 0 && opensf::os::errno_is(std::errc::interrupted));
        gate->exited = result == 0 && info.si_pid == pid;
    }
    return __real_waitpid(pid, status, options);
}

namespace Common
{
    //
    // Basic test for a thread pool based async wait
    //
    Common::StringLiteral const TraceType("ProcessWaitTest");
    namespace ProcessWaitTest
    {

    static void SpawnAndWait()
    {
        constexpr wchar_t block[] = L"SF_SPAWN_FIRST=one\0SF_SPAWN_TEST=two words \u03bb\0";
        std::vector<wchar_t> environment(std::begin(block), std::end(block));
        HandleUPtr process, thread;
        pid_t pid;
        auto error = ProcessUtility::CreateProcess(
            LR"("/bin/sh" -c "test \"$SF_SPAWN_FIRST\" = one && test \"$SF_SPAWN_TEST\" = )"
            L"'two words \u03bb'" LR"( && test \"$PWD\" = /tmp")",
            L"/tmp", environment, 0, process, thread, pid);
        expect(error.IsSuccess()) << fatal;
        expect(pid > 0 && reinterpret_cast<std::uintptr_t>(process->Value) == static_cast<std::uintptr_t>(pid));

        auto done = std::make_shared<AutoResetEvent>(false);
        auto success = std::make_shared<bool>(false);
        auto wait = ProcessWait::CreateAndStart(pid, [=](pid_t child, ErrorCode const & result, std::uint32_t status)
        {
            *success = child == pid && result.IsSuccess() && WIFEXITED(status) && WEXITSTATUS(status) == 0;
            done->Set();
        });
        expect(done->WaitOne(TimeSpan::FromSeconds(5))) << fatal;
        expect(*success);

        environment.clear();
        error = ProcessUtility::CreateProcess(L"/no/such/opensf-executable", L"", environment, 0, process, thread, pid);
        expect(!error.IsSuccess() && pid == 0 && !process && !thread);

        environment = {L'A', L'=', L'1'};
        error = ProcessUtility::CreateProcess(L"/bin/true", L"", environment, 0, process, thread, pid);
        expect(error.IsError(ErrorCodeValue::InvalidArgument) && pid == 0 && !process && !thread);
    }

    static void Basic()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        ProcessWait::Setup();
        ProcessWait::Test_Reset();

        auto childPid = fork();
        if (childPid == 0)
        {
            _exit(0);
        }

        Trace.WriteInfo(TraceType, "created child process {0}", childPid);

        auto childExit = std::make_shared<AutoResetEvent>(false);
        auto errorReported = std::make_shared<ErrorCode>();
        auto exitCodeReported = std::make_shared<std::uint32_t>(0);
        auto pidReported = std::make_shared<pid_t>(0);

        auto pwait = ProcessWait::CreateAndStart(
            childPid,
            [=] (pid_t pid, ErrorCode const & err, std::uint32_t exitCode)
            {
                Trace.WriteInfo(TraceType, "reported: process {0}, err = {1}, status = {2}", pid, err, exitCode);
                *pidReported = pid;
                *errorReported = err;
                *exitCodeReported = exitCode;
                childExit->Set();
            });

        auto success = childExit->WaitOne(TimeSpan::FromSeconds(30));
        if (!success)
        {
            std::string cmdline;
            cmdline.append(formatString("/bin/ps -f -q {0}", childPid));
            system(cmdline.c_str());
            expect(false) << "wait failed" << fatal;
        }
        Trace.WriteInfo(TraceType, "errorReported = {0}", *errorReported);

        expect(childPid == *pidReported) << fatal;
        expect(errorReported->IsSuccess()) << fatal;
        expect(WIFEXITED(*exitCodeReported)) << fatal;
        expect(*exitCodeReported == 0) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }
 
    static void NonChildHandle()
    {
        int ready[2];
        int release[2];
        expect(pipe(ready) == 0) << fatal;
        expect(pipe(release) == 0) << fatal;
        auto child = fork();
        if (child == 0)
        {
            close(ready[0]);
            close(release[1]);
            auto peer = fork();
            if (peer == 0)
            {
                close(ready[1]);
                char byte;
                while (read(release[0], &byte, 1) < 0 && opensf::os::errno_is(std::errc::interrupted)) {}
                _exit(42);
            }
            if (peer < 0 || write(ready[1], &peer, sizeof(peer)) != sizeof(peer)) { _exit(1); }
            int status;
            pid_t result;
            do { result = waitpid(peer, &status, 0); } while (result < 0 && opensf::os::errno_is(std::errc::interrupted));
            _exit(result == peer && WIFEXITED(status) && WEXITSTATUS(status) == 42 ? 0 : 1);
        }
        close(ready[1]);
        close(release[0]);
        KFinally([&] {
            close(ready[0]);
            if (release[1] >= 0) { close(release[1]); }
            if (child > 0)
            {
                int status;
                pid_t result;
                do { result = waitpid(child, &status, 0); } while (result < 0 && opensf::os::errno_is(std::errc::interrupted));
                expect(result == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);
            }
        });
        expect(child > 0) << fatal;
        pid_t peer;
        expect(read(ready[0], &peer, sizeof(peer)) == sizeof(peer)) << fatal;
        HandleUPtr handle;
        expect(ProcessUtility::OpenProcess(opensf::win32::Synchronize, false, peer, handle).IsSuccess()) << fatal;
        auto exited = std::make_shared<AutoResetEvent>();
        auto result = std::make_shared<ErrorCode>();
        auto status = std::make_shared<std::uint32_t>(0);
        auto callback = [exited, result, status](pid_t, ErrorCode const & error, std::uint32_t exitCode)
        {
            *result = error;
            *status = exitCode;
            exited->Set();
        };
        auto timeout = ProcessWait::CreateAndStart(Handle(*handle, Handle::DUPLICATE()), peer, callback,
            TimeSpan::FromMilliseconds(100));
        expect(exited->WaitOne(TimeSpan::FromSeconds(5))) << fatal;
        expect(result->IsError(ErrorCodeValue::Timeout)) << fatal;
        auto canceled = ProcessWait::CreateAndStart(Handle(*handle, Handle::DUPLICATE()), peer, callback);
        canceled->Cancel();
        expect(exited->WaitOne(TimeSpan::FromSeconds(5))) << fatal;
        expect(result->IsError(ErrorCodeValue::OperationCanceled)) << fatal;
        auto monitor = ProcessWait::CreateAndStart(std::move(*handle), peer, callback);
        close(release[1]);
        release[1] = -1;
        expect(exited->WaitOne(TimeSpan::FromSeconds(5))) << fatal;
        expect(result->IsSuccess()) << fatal;
        expect(*status == UINT32_MAX);
    }

    static void Kill()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto childPid = fork();
        if (childPid == 0)
        {
            sleep(300);
            _exit(1);
        }
        expect(childPid > 0) << fatal;

        Trace.WriteInfo(TraceType, "created child process {0}", childPid);

        auto childExit = std::make_shared<AutoResetEvent>(false);
        auto errorReported = std::make_shared<ErrorCode>();
        auto exitCodeReported = std::make_shared<std::uint32_t>(0);
        auto pidReported = std::make_shared<pid_t>(0);

        auto pwait = ProcessWait::CreateAndStart(
            childPid,
            [=] (pid_t pid, ErrorCode const & err, std::uint32_t exitCode)
            {
                Trace.WriteInfo(TraceType, "reported: process {0}, err = {1}, status = {2}", pid, err, exitCode);
                *pidReported = pid;
                *errorReported = err;
                *exitCodeReported = exitCode;
                childExit->Set();
            });

        auto handle = reinterpret_cast<NativeHandle>(static_cast<std::uintptr_t>(childPid));
        expect(ProcessUtility::TryTerminateProcess(handle, 1).IsSuccess()) << fatal;

        expect(childExit->WaitOne(TimeSpan::FromSeconds(3))) << fatal;
        Trace.WriteInfo(TraceType, "errorReported = {0}", *errorReported);
        expect(childPid == *pidReported) << fatal;
        expect(errorReported->IsSuccess()) << fatal;
        expect(WIFSIGNALED(*exitCodeReported)) << fatal;
        expect(WTERMSIG(*exitCodeReported) == SIGKILL) << fatal;
        expect(ProcessUtility::TryTerminateProcess(nullptr, 1).IsErrno(opensf::win32::InvalidHandle));
        expect(ProcessUtility::TryTerminateProcess(opensf::win32::InvalidHandleValue, 1).IsErrno(opensf::win32::InvalidHandle));

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void System()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto childPid = fork();
        if (childPid == 0)
        {
            sleep(300);
            _exit(1);
        }
        expect(childPid > 0) << fatal;

        Trace.WriteInfo(TraceType, "created child process {0}", childPid);

        auto childExit = std::make_shared<AutoResetEvent>(false);
        auto errorReported = std::make_shared<ErrorCode>();
        auto exitCodeReported = std::make_shared<std::uint32_t>(0);
        auto pidReported = std::make_shared<pid_t>(0);

        auto pwait = ProcessWait::CreateAndStart(
            childPid,
            [=] (pid_t pid, ErrorCode const & err, std::uint32_t exitCode)
            {
                Trace.WriteInfo(TraceType, "reported: process {0}, err = {1}, status = {2}", pid, err, exitCode);
                *pidReported = pid;
                *errorReported = err;
                *exitCodeReported = exitCode;
                childExit->Set();
            });

        Trace.WriteInfo(TraceType, "verify system() still works, system calls waitpid()");
        expect(system("/bin/true") == 0) << fatal;

        std::vector<std::string> lines;
        expect(ProcessUtility::GetStatusOutput("printf '%05000d\\n\\nlast' 0", lines).IsSuccess()) << fatal;
        expect(lines.size() == 3u) << fatal;
        expect(lines[0] == std::string(5000, '0') && lines[1].empty() && lines[2] == "last");

        auto status = ProcessUtility::GetStatusOutput("printf 'result\\n'; exit 7", lines).ReadValue();
        expect(static_cast<int>(status) == 7);
        expect(lines.size() == 1u && lines.front() == "result");

        expect(kill(childPid, SIGKILL) == 0) << fatal;

        expect(childExit->WaitOne(TimeSpan::FromSeconds(3))) << fatal;
        Trace.WriteInfo(TraceType, "errorReported = {0}", *errorReported);
        expect(childPid == *pidReported) << fatal;
        expect(errorReported->IsSuccess()) << fatal;
        expect(WIFSIGNALED(*exitCodeReported)) << fatal;
        expect(WTERMSIG(*exitCodeReported) == SIGKILL) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void SPtr()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto childPid = fork();
        int const exitCode = 1;
        if (childPid == 0)
        {
            _exit(exitCode);
        }

        Trace.WriteInfo(TraceType, "created child process {0}", childPid);

        auto childExit = std::make_shared<AutoResetEvent>(false);
        auto errorReported = std::make_shared<ErrorCode>();
        auto exitCodeReported = std::make_shared<std::uint32_t>(0);
        auto pidReported = std::make_shared<pid_t>(0);

        auto pwait = ProcessWait::CreateAndStart(
            childPid,
            [=] (pid_t pid, ErrorCode const & err, std::uint32_t exitCode)
            {
                Trace.WriteInfo(TraceType, "reported: process {0}, err = {1}, status = {2}", pid, err, exitCode);
                *pidReported = pid;
                *errorReported = err;
                *exitCodeReported = exitCode;
                childExit->Set();
            });

        expect(childExit->WaitOne(TimeSpan::FromSeconds(3))) << fatal;
        Trace.WriteInfo(TraceType, "errorReported = {0}", *errorReported);
        expect(childPid == *pidReported) << fatal;
        expect(errorReported->IsSuccess()) << fatal;
        expect(WIFEXITED(*exitCodeReported)) << fatal;
        expect(WEXITSTATUS(*exitCodeReported) == exitCode) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void ExplicitStart()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto childPid = fork();
        if (childPid == 0)
        {
            _exit(0);
        }

        Trace.WriteInfo(TraceType, "created child process {0}", childPid);

        auto childExit = std::make_shared<AutoResetEvent>(false);
        auto error = std::make_shared<ErrorCode>();
        auto pwait = std::make_shared<ProcessWait>();
        pwait->StartWait(
            childPid,
            [pwait, childExit, error] (pid_t, ErrorCode const & err, std::uint32_t)
            {
                *error = err;
                childExit->Set();
            });

        expect(childExit->WaitOne(TimeSpan::FromSeconds(3))) << fatal;
        Trace.WriteInfo(TraceType, "error = {0}", *error);
        expect(error->IsSuccess()) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void TimeoutTest()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto childExit = std::make_shared<AutoResetEvent>(false);
        auto error = std::make_shared<ErrorCode>();
        auto pwait = std::make_shared<ProcessWait>();
        pwait->StartWait(
            getpid(),
            [=] (pid_t, ErrorCode const & err, std::uint32_t)
            {
                *error = err;
                childExit->Set();
            });

        expect(!childExit->WaitOne(TimeSpan::FromSeconds(0.1))) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void Cancel()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto childExit = std::make_shared<AutoResetEvent>(false);
        auto error = std::make_shared<ErrorCode>();

        auto pwait = ProcessWait::CreateAndStart(
            getpid(),
            [=] (pid_t, ErrorCode const & err, std::uint32_t)
            {
                *error = err;
                childExit->Set();
            });

        pwait->Cancel();

        expect(childExit->WaitOne(TimeSpan::FromSeconds(1))) << fatal;
        Trace.WriteInfo(TraceType, "error = {0}", *error);
        expect(error->IsError(ErrorCodeValue::OperationCanceled)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void AutoCancel()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto childExit = std::make_shared<AutoResetEvent>(false);
        auto error = std::make_shared<ErrorCode>();
        {
            ProcessWait pwait(
                getpid(),
                [childExit, error] (pid_t, ErrorCode const & err, std::uint32_t)
                {
                    *error = err;
                    childExit->Set();
                });

            pwait.StartWait();
        }

        expect(childExit->WaitOne(TimeSpan::FromSeconds(1))) << fatal;
        Trace.WriteInfo(TraceType, "error = {0}", *error);
        expect(error->IsError(ErrorCodeValue::OperationCanceled)) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void Repeat()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::vector<ProcessWaitSPtr> waiters;
        for(unsigned int i = 0; i < 3; ++i)
        {
            auto childPid = fork();
            if (childPid == 0)
            {
                _exit(0);
            }

            Trace.WriteInfo(TraceType, "created child process {0}", childPid);

            auto childExit = std::make_shared<AutoResetEvent>(false);
            auto error = std::make_shared<ErrorCode>();

            auto pwait = ProcessWait::CreateAndStart(
                childPid,
                [childExit, error] (pid_t, ErrorCode const & err, std::uint32_t)
                {
                    *error = err;
                    childExit->Set();
                });

            waiters.emplace_back(std::move(pwait));

            expect(childExit->WaitOne(TimeSpan::FromSeconds(3))) << fatal;
            Trace.WriteInfo(TraceType, "error = {0}", *error);
            expect(error->IsSuccess()) << fatal;
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void Concurrent()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::vector<pid_t> children;
        const unsigned int total = 3;
        for(unsigned int i = 0; i < total; ++i)
        {
            auto childPid = fork();
            if (childPid == 0)
            {
                _exit(0);
            }

            Trace.WriteInfo(TraceType, "created child process {0}", childPid);
            children.push_back(childPid);
        }

        auto completeCount = std::make_shared<atomic_uint64>(0);
        auto allCompleted = std::make_shared<AutoResetEvent>(false);
        auto waiters = std::make_shared<std::vector<ProcessWaitSPtr>>();

        for(auto const childPid : children)
        {
            Threadpool::Post([childPid, completeCount, allCompleted, waiters]
            {
                auto childExit = std::make_shared<AutoResetEvent>(false);
                auto error = std::make_shared<ErrorCode>();
                auto pwait = ProcessWait::CreateAndStart(
                    childPid,
                    [childExit, error] (pid_t, ErrorCode const & err, std::uint32_t)
                    {
                        *error = err;
                        childExit->Set();
                    });

                waiters->emplace_back(std::move(pwait));

                expect(childExit->WaitOne(TimeSpan::FromSeconds(10))) << fatal;
                Trace.WriteInfo(TraceType, "error = {0}", *error);
                expect(error->IsSuccess()) << fatal;

                if(++(*completeCount) == total)
                {
                    allCompleted->Set();
                }
            });
        }

        expect(allCompleted->WaitOne(TimeSpan::FromSeconds(30))) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void LateWait()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        std::vector<pid_t> children;
        for(unsigned int i = 0; i < 3; ++i)
        {
            auto childPid = fork();
            if (childPid == 0)
            {
                _exit(0);
            }

            children.push_back(childPid);
            Trace.WriteInfo(TraceType, "created child process {0}", childPid);
        }

        for(auto const childPid : children)
        {
            auto childExit = std::make_shared<AutoResetEvent>(false);
            auto error = std::make_shared<ErrorCode>();

            auto pwait = ProcessWait::CreateAndStart(
                childPid,
                [=] (pid_t, ErrorCode const & err, std::uint32_t)
                {
                    *error = err;
                    childExit->Set();
                });

            expect(childExit->WaitOne(TimeSpan::FromSeconds(3))) << fatal;
            Trace.WriteInfo(TraceType, "error = {0}", *error);
            expect(error->IsSuccess()) << fatal;
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void RegistrationReapsChild()
    {
        ProcessWait::Setup();
        int release[2];
        expect(pipe(release) == 0) << fatal;
        auto child = fork();
        if (child == 0)
        {
            close(release[1]);
            char byte;
            while (read(release[0], &byte, 1) < 0 && opensf::os::errno_is(std::errc::interrupted)) {}
            _exit(42);
        }
        close(release[0]);
        ChildExitGate gate{child, release[1]};
        KFinally([&] {
            gateOnWait = nullptr;
            if (gate.release >= 0) { close(gate.release); }
        });
        expect(child > 0) << fatal;

        std::vector<ProcessWaitSPtr> waits;
        std::vector<std::future<bool>> results;
        auto start = [&] {
            auto done = std::make_shared<std::promise<bool>>();
            results.push_back(done->get_future());
            waits.push_back(ProcessWait::CreateAndStart(child, [child, done](pid_t pid, ErrorCode const& error, std::uint32_t status) {
                done->set_value(pid == child && error.IsSuccess() && WIFEXITED(status) && WEXITSTATUS(status) == 42);
            }));
        };
        start();
        start();
        gateOnWait = &gate;
        start();
        expect(gate.exited) << fatal;
        start(); // A subsequent waiter must still see the cached exit.

        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        for (auto& result : results)
        {
            expect(result.wait_until(deadline) == std::future_status::ready && result.get());
        }
    }

    static void DuplicateWait()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);

        auto childPid = fork();
        const int exitCode = 2; 
        if (childPid == 0)
        {
            _exit(exitCode);
        }

        for (int i = 0; i < 2; ++i)
        {
            Trace.WriteInfo(TraceType, "created child process {0}", childPid);

            auto childExit = std::make_shared<AutoResetEvent>(false);
            auto errorReported = std::make_shared<ErrorCode>();
            auto exitCodeReported = std::make_shared<std::uint32_t>(0);
            auto pidReported = std::make_shared<pid_t>(0);

            auto pwait = ProcessWait::CreateAndStart(
                childPid,
                [=] (pid_t pid, ErrorCode const & err, std::uint32_t exitCode)
                {
                    *pidReported = pid;
                    *errorReported = err;
                    *exitCodeReported = exitCode;
                    childExit->Set();
                });

            expect(childExit->WaitOne(TimeSpan::FromSeconds(3))) << fatal;
            Trace.WriteInfo(TraceType, "errorReported = {0}", *errorReported);
            expect(childPid == *pidReported) << fatal;
            expect(errorReported->IsSuccess()) << fatal;
            expect(WIFEXITED(*exitCodeReported)) << fatal;
            expect(WEXITSTATUS(*exitCodeReported) == exitCode) << fatal;
        }

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);

    }

    static void SizeLimit()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        
        ProcessWait::Test_Reset();

        auto saved = CommonConfig::GetConfig().ProcessExitCacheSizeLimit;
        KFinally([=] { CommonConfig::GetConfig().ProcessExitCacheSizeLimit = saved; });
        const unsigned int sizeLimit = 3;
        CommonConfig::GetConfig().ProcessExitCacheSizeLimit = sizeLimit;

        std::vector<pid_t> children;
        const int delta = 1;
        for(unsigned int i = 0; i < sizeLimit + delta; ++i)
        {
            auto childPid = fork();
            if (childPid == 0)
            {
                _exit(0);
            }

            children.push_back(childPid);
            Trace.WriteInfo(TraceType, "created child process {0}", childPid);
        }

        auto successCount = std::make_shared<std::atomic_uint>(0);
        for(auto const childPid : children)
        {
            auto childExit = std::make_shared<AutoResetEvent>(false);
            auto waitResult = std::make_shared<ErrorCode>();

            auto pwait = ProcessWait::CreateAndStart(
                childPid,
                [=] (pid_t, ErrorCode const & err, std::uint32_t)
                {
                    *waitResult = err;
                    childExit->Set();
                });

            if (childExit->WaitOne(TimeSpan::FromSeconds(2)) && waitResult->IsSuccess())
            {
                ++*successCount;
            }
        }
        
        Trace.WriteInfo(TraceType, "first round wait should all succeed");
        expect(successCount->load() == children.size()) << fatal;

        auto successCount2 = std::make_shared<std::atomic_uint>(0);
        for(auto const childPid : children)
        {
            auto childExit = std::make_shared<AutoResetEvent>(false);
            auto waitResult = std::make_shared<ErrorCode>();

            auto pwait = ProcessWait::CreateAndStart(
                childPid,
                [=] (pid_t, ErrorCode const & err, std::uint32_t)
                {
                    Trace.WriteInfo(TraceType, "second round wait: {0}", err);
                    *waitResult = err;
                    childExit->Set();
                });

            if (childExit->WaitOne(TimeSpan::FromSeconds(2)) && waitResult->IsSuccess())
            {
                Trace.WriteInfo(TraceType, "second round success"); 
                ++(*successCount2);
            }
        }
 
        Trace.WriteInfo(TraceType, "second round wait should see {0} failure", delta);
        expect(successCount2->load() == children.size() - delta) << fatal;
        expect(ProcessWait::Test_CacheSize() == sizeLimit) << fatal;

        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    void AgeLimitTest(TimeSpan ageLimit)
    {
        ProcessWait::Test_Reset();

        auto saved = CommonConfig::GetConfig().ProcessExitCacheAgeLimit;
        KFinally([=] { CommonConfig::GetConfig().ProcessExitCacheAgeLimit = saved; });
        CommonConfig::GetConfig().ProcessExitCacheAgeLimit = ageLimit;

        std::vector<pid_t> children;
        for(unsigned int i = 0; i < 5; ++i)
        {
            auto childPid = fork();
            if (childPid == 0)
            {
                _exit(0);
            }

            children.push_back(childPid);
            Trace.WriteInfo(TraceType, "created child process {0}", childPid);
        }

        auto successCount = std::make_shared<std::atomic_uint>(0);
        for(auto const childPid : children)
        {
            auto childExit = std::make_shared<AutoResetEvent>(false);
            auto waitResult = std::make_shared<ErrorCode>();
            auto pwait = ProcessWait::CreateAndStart(
                childPid,
                [=] (pid_t, ErrorCode const & err, std::uint32_t)
                {
                    *waitResult = err;
                    childExit->Set();
                });

            if (childExit->WaitOne(TimeSpan::FromSeconds(1)) && waitResult->IsSuccess())
            {
                ++*successCount;
            }
        }

        Trace.WriteInfo(TraceType, "first round wait should all succeed");
        expect(successCount->load() == children.size()) << fatal;

        AutoResetEvent(false).WaitOne(ageLimit + TimeSpan::FromSeconds(1));

        successCount->store(0);
        for(auto const childPid : children)
        {
            auto childExit = std::make_shared<AutoResetEvent>(false);
            auto waitResult = std::make_shared<ErrorCode>();
            auto pwait = ProcessWait::CreateAndStart(
                childPid,
                [=] (pid_t, ErrorCode const & err, std::uint32_t)
                {
                    *waitResult = err;
                    childExit->Set();
                });

            if (childExit->WaitOne(TimeSpan::FromMilliseconds(10)) && waitResult->IsSuccess())
            {
                ++*successCount;
            }
        }

        Trace.WriteInfo(TraceType, "second round wait should all fail due to event aging");
        expect(successCount->load() == 0) << fatal;
        expect(ProcessWait::Test_CacheSize() == 0) << fatal;
    }

    static void AgeLimit()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        AgeLimitTest(TimeSpan::Zero);
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void AgeLimit2()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        AgeLimitTest(TimeSpan::FromMilliseconds(1));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static void AgeLimit3()
    {
        Trace.WriteInfo("Test", "Enter test: {0}", __PRETTY_FUNCTION__);
        AgeLimitTest(TimeSpan::FromSeconds(1));
        Trace.WriteInfo("Test", "Leave test: {0}", __PRETTY_FUNCTION__);
    }

    static const boost::ut::suite<"ProcessWaitTest"> tests = []
    {
        using boost::ut::operator""_test;
        "ProcessWaitTest/OpenProcessRejectsInvalidIdsWithoutReplacingHandle"_test = []
        {
            HandleUPtr handle;
            std::uint32_t osError = 0;
            constexpr auto access = opensf::win32::Synchronize | opensf::win32::ProcessQueryLimitedInformation;
            expect(ProcessUtility::OpenProcess(access, false, ::getpid(), handle, osError).IsSuccess()) << fatal;
            auto original = handle.get();
            expect(original != nullptr) << fatal;
            for (auto pid : {0u, UINT32_MAX})
            {
                osError = 0;
                auto error = ProcessUtility::OpenProcess(access, false, pid, handle, osError);
                expect(error.IsError(ErrorCodeValue::OperationFailed));
                expect(osError == opensf::win32::InvalidParameter);
                expect(handle.get() == original);
            }
        };
        "ProcessWaitTest/Basic"_test = Basic;
        "ProcessWaitTest/SpawnAndWait"_test = SpawnAndWait;
        "ProcessWaitTest/NonChildHandle"_test = NonChildHandle;
        "ProcessWaitTest/Kill"_test = Kill;
        "ProcessWaitTest/System"_test = System;
        "ProcessWaitTest/SPtr"_test = SPtr;
        "ProcessWaitTest/ExplicitStart"_test = ExplicitStart;
        "ProcessWaitTest/TimeoutTest"_test = TimeoutTest;
        "ProcessWaitTest/Cancel"_test = Cancel;
        "ProcessWaitTest/AutoCancel"_test = AutoCancel;
        "ProcessWaitTest/Repeat"_test = Repeat;
        "ProcessWaitTest/Concurrent"_test = Concurrent;
        "ProcessWaitTest/LateWait"_test = LateWait;
        "ProcessWaitTest/RegistrationReapsChild"_test = RegistrationReapsChild;
        "ProcessWaitTest/DuplicateWait"_test = DuplicateWait;
        "ProcessWaitTest/SizeLimit"_test = SizeLimit;
        "ProcessWaitTest/AgeLimit"_test = AgeLimit;
        "ProcessWaitTest/AgeLimit2"_test = AgeLimit2;
        "ProcessWaitTest/AgeLimit3"_test = AgeLimit3;
    };
    }
}
