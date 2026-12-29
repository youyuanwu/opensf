// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include <vector>
#include <sys/types.h>
#include <windows.h>
#include "Common/ErrorCode.h"
#include "Common/Handle.h"
#include "Common/TextTraceComponent.h"
#include "Common/TraceTaskCodes.h"

namespace Common
{
    class ProcessHandle;

    struct ProcessUtility : TextTraceComponent<Common::TraceTaskCodes::Common>
    {
    public:
        static Common::ErrorCode OpenProcess(
            DWORD dwDesiredAccess,
            BOOL bInheritHandle,
            DWORD dwProcessId,
            __out Common::HandleUPtr & processHandle,
            __out DWORD & osErrorCode);

        static Common::ErrorCode OpenProcess(
            DWORD dwDesiredAccess,
            BOOL bInheritHandle,
            DWORD dwProcessId,
            __out Common::HandleUPtr & processHandle);

        static Common::ErrorCode CreateProcess(
            std::wstring const & commandLine,
            std::wstring const & workingDirectory,
            std::vector<wchar_t> & environmentBlock,
            DWORD dwCreationFlags,
            __out Common::HandleUPtr & processHandle,
            __out Common::HandleUPtr & threadHandle,
            pid_t & processId);

        static Common::ErrorCode CreateProcess(
            std::wstring const & commandLine,
            std::wstring const & workingDirectory,
            std::vector<wchar_t> & environmentBlock,
            DWORD dwCreationFlags,
            __out Common::HandleUPtr & processHandle,
            __out Common::HandleUPtr & threadHandle);

        static pid_t GetProcessId();
        static DWORD GetThreadId();

#if defined(PLATFORM_UNIX)
        static Common::ErrorCode GetStatusOutput(std::string const & cmdline, std::string & output);
        static Common::ErrorCode GetStatusOutput(std::string const & cmdline, std::vector<std::string> & outputLines);
#else
        static Common::ErrorCode GetProcessImageName(DWORD processId, _Out_ std::wstring & imageName);

        static Common::ErrorCode ExecuteCommandLine(std::wstring const & commandLine, DWORD timeoutInMilliseconds = INFINITE);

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
        static void TerminateProcess(HANDLE processHandle);
        static Common::ErrorCode TryTerminateProcess(HANDLE processHandle, UINT exitCode);
        
        static constexpr DWORD CreateUnicodeEnvironment = 0x00000400;
        static constexpr DWORD CreateNoWindow = 0x08000000;
        static DWORD CreationFlags_SuspendedProcessWithJobBreakaway;
        static DWORD CreationFlags_SuspendedProcessWithJobBreakawayNoWindow;

        static Common::ErrorCode ParseCommandLine(std::wstring const & commandLine, std::wstring & exePath, std::wstring & arguments);
        static std::wstring GetCommandLine(std::wstring const & exePath, std::wstring const & arguments);

#if !defined(PLATFORM_UNIX)
        static Common::ErrorCode GetProcessExitCode(
            Common::Handle const & processHandle,
            __out DWORD & exitCode);

        // enables synchronize access on the current process to all the users
        static Common::ErrorCode EnableSynchronizeAccess();

        // enables synchronize access on the specified process to the specified well known user
        static Common::ErrorCode EnableSynchronizeAccess(ProcessHandle const & processHandle, WELL_KNOWN_SID_TYPE wellKnownSidType);

        static Common::ErrorCode GetProcessSidString(__out std::wstring & stringSid);

        static Common::ErrorCode GetProcessSidString(ProcessHandle const & processHandle, __out std::wstring & stringSid);
#endif

        // creates default environment block that can be used by FabricNode to fork child processes
        // the environment block contains information about the default configuration store loaded by FabricNode
        static Common::ErrorCode CreateDefaultEnvironmentBlock(__out std::vector<wchar_t> & envBlock);

#if !defined(PLATFORM_UNIX)
    private:
         static void CleanupProcess(
            Common::HandleUPtr const & processHandle,
            LPPROCESS_INFORMATION lpProcessInformation);

         static void CleanupCreateProcessHandles(
            Common::HandleUPtr & processHandle,
            Common::HandleUPtr & threadHandle,
            LPPROCESS_INFORMATION lpProcessInformation);
#endif
    };
}
