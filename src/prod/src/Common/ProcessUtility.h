// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <sys/types.h>
#if !defined(PLATFORM_UNIX)
#include <windows.h>
#endif
#include "Common/ErrorCode.h"
#include "Common/Handle.h"
#include "Common/NativeHandle.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"

#if defined(PLATFORM_UNIX)
#pragma push_macro("CreateProcess")
#pragma push_macro("GetCommandLine")
#undef CreateProcess
#undef GetCommandLine
#endif

namespace Common
{
    class ProcessHandle;

    struct ProcessUtility : TextTraceComponent<Common::TraceTaskCodes::Common>
    {
    public:
        static Common::ErrorCode OpenProcess(
            std::uint32_t dwDesiredAccess,
            int bInheritHandle,
            std::uint32_t dwProcessId,
            /* [out] */ Common::HandleUPtr & processHandle,
            /* [out] */ std::uint32_t & osErrorCode);

        static Common::ErrorCode OpenProcess(
            std::uint32_t dwDesiredAccess,
            int bInheritHandle,
            std::uint32_t dwProcessId,
            /* [out] */ Common::HandleUPtr & processHandle);

        static Common::ErrorCode CreateProcessW(
            std::wstring const & commandLine,
            std::wstring const & workingDirectory,
            std::vector<wchar_t> & environmentBlock,
            std::uint32_t dwCreationFlags,
            /* [out] */ Common::HandleUPtr & processHandle,
            /* [out] */ Common::HandleUPtr & threadHandle,
            pid_t & processId);

        static Common::ErrorCode CreateProcessW(
            std::wstring const & commandLine,
            std::wstring const & workingDirectory,
            std::vector<wchar_t> & environmentBlock,
            std::uint32_t dwCreationFlags,
            /* [out] */ Common::HandleUPtr & processHandle,
            /* [out] */ Common::HandleUPtr & threadHandle);

        static pid_t GetProcessId();
        static std::uint32_t GetThreadId();

#if defined(PLATFORM_UNIX)
        static Common::ErrorCode CreateProcess(
            std::wstring const & commandLine, std::wstring const & workingDirectory,
            std::vector<wchar_t> & environmentBlock, std::uint32_t flags,
            HandleUPtr & process, HandleUPtr & thread, pid_t & pid)
        {
            return CreateProcessW(commandLine, workingDirectory, environmentBlock, flags, process, thread, pid);
        }

        static Common::ErrorCode CreateProcess(
            std::wstring const & commandLine, std::wstring const & workingDirectory,
            std::vector<wchar_t> & environmentBlock, std::uint32_t flags,
            HandleUPtr & process, HandleUPtr & thread)
        {
            return CreateProcessW(commandLine, workingDirectory, environmentBlock, flags, process, thread);
        }

        static std::wstring GetCommandLine(std::wstring const & exePath, std::wstring const & arguments)
        {
            return GetCommandLineW(exePath, arguments);
        }

        // Legacy callers supply shell syntax. New code should pass argv directly.
        static Common::ErrorCode GetStatusOutput(std::string const & cmdline, std::string & output)
        {
            return GetCommandOutput({"/bin/sh", "-c", cmdline}, output);
        }
        static Common::ErrorCode GetStatusOutput(std::string const & cmdline, std::vector<std::string> & outputLines)
        {
            return GetCommandOutput({"/bin/sh", "-c", cmdline}, outputLines);
        }
#else
        static Common::ErrorCode GetProcessImageName(std::uint32_t processId, _Out_ std::wstring & imageName);

        static Common::ErrorCode ExecuteCommandLine(std::wstring const & commandLine, std::uint32_t timeoutInMilliseconds = INFINITE);

        static Common::ErrorCode CreateAnnonymousJob(
            bool allowBreakaway,
            __out Common::HandleUPtr & jobHandle);
       
        static Common::ErrorCode AssociateProcessToJob(
            Common::HandleUPtr const & jobHandle,
            Common::HandleUPtr const & processHandle);

        static Common::ErrorCode ResumeProcess(
            Common::HandleUPtr const & processHandle,
            Common::HandleUPtr const & threadHandle);
#endif

        // performs a hard kill on the process, this is used as a last 
        // resort to clean up the process 
        static void TerminateProcess(
            Common::HandleUPtr const & processHandle);
        static void TerminateProcess(NativeHandle processHandle);
        static Common::ErrorCode TryTerminateProcess(NativeHandle processHandle, std::uint32_t exitCode);
        
        static constexpr std::uint32_t CreateUnicodeEnvironment = 0x00000400;
        static constexpr std::uint32_t CreateNoWindow = 0x08000000;
        static std::uint32_t CreationFlags_SuspendedProcessWithJobBreakaway;
        static std::uint32_t CreationFlags_SuspendedProcessWithJobBreakawayNoWindow;

        static Common::ErrorCode ParseCommandLine(std::wstring const & commandLine, std::wstring & exePath, std::wstring & arguments);
        static std::wstring GetCommandLineW(std::wstring const & exePath, std::wstring const & arguments);

#if !defined(PLATFORM_UNIX)
        static Common::ErrorCode GetProcessExitCode(
            Common::Handle const & processHandle,
            __out std::uint32_t & exitCode);

        // enables synchronize access on the current process to all the users
        static Common::ErrorCode EnableSynchronizeAccess();

        // enables synchronize access on the specified process to the specified well known user
        static Common::ErrorCode EnableSynchronizeAccess(ProcessHandle const & processHandle, WELL_KNOWN_SID_TYPE wellKnownSidType);

        static Common::ErrorCode GetProcessSidString(__out std::wstring & stringSid);

        static Common::ErrorCode GetProcessSidString(ProcessHandle const & processHandle, __out std::wstring & stringSid);
#endif

        // creates default environment block that can be used by FabricNode to fork child processes
        // the environment block contains information about the default configuration store loaded by FabricNode
        static Common::ErrorCode CreateDefaultEnvironmentBlock(/* [out] */ std::vector<wchar_t> & envBlock);

    private:
        static ErrorCode GetCommandOutput(std::vector<std::string> const & args, std::string & output);
        static ErrorCode GetCommandOutput(std::vector<std::string> const & args, std::vector<std::string> & outputLines);
    };
}

#if defined(PLATFORM_UNIX)
#pragma pop_macro("GetCommandLine")
#pragma pop_macro("CreateProcess")
#endif
