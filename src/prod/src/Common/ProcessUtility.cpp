// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessUtility.h"
#if defined(PLATFORM_UNIX)
#include <spawn.h>
#include <signal.h>
#include "Common/ProcessWait.h"
#include "Common/ProcessTerminationService.h"
#endif
#include <cstdlib>
#include <ktl.h>
#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <windows.h>
#include "Common/ComProxyConfigStore.h"
#include "Common/Environment.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Handle.h"
#include "Common/StringLiteral.h"
#include "Common/Utility.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.process;

using namespace std;
using namespace Common;

StringLiteral TraceType_ProcessUtility = "ProcessUtility";

DWORD ProcessUtility::CreationFlags_SuspendedProcessWithJobBreakaway =
    CREATE_NEW_CONSOLE | 
    CREATE_UNICODE_ENVIRONMENT |
    CREATE_NEW_PROCESS_GROUP |
    CREATE_SUSPENDED |
    CREATE_BREAKAWAY_FROM_JOB;

DWORD ProcessUtility::CreationFlags_SuspendedProcessWithJobBreakawayNoWindow =
    CREATE_NO_WINDOW | 
    CREATE_UNICODE_ENVIRONMENT |
    CREATE_NEW_PROCESS_GROUP |
    CREATE_SUSPENDED |
    CREATE_BREAKAWAY_FROM_JOB;


ErrorCode ProcessUtility::OpenProcess(
    DWORD dwDesiredAccess,
    BOOL bInheritHandle,
    DWORD dwProcessId,
    __out HandleUPtr & processHandle)
{
    DWORD osErrorCode = 0;
    return OpenProcess(
        dwDesiredAccess,
        bInheritHandle,
        dwProcessId,
        processHandle,
        osErrorCode);
}

ErrorCode ProcessUtility::OpenProcess(
    DWORD dwDesiredAccess,
    BOOL bInheritHandle,
    DWORD dwProcessId,
    __out Common::HandleUPtr & processHandle,
    __out DWORD & osErrorCode)
{
#if defined(PLATFORM_UNIX)
    if (dwProcessId == 0 || !std::in_range<pid_t>(dwProcessId))
    {
        osErrorCode = ERROR_INVALID_PARAMETER;
        return ErrorCodeValue::OperationFailed;
    }
    processHandle = make_unique<Handle>(reinterpret_cast<HANDLE>(static_cast<uintptr_t>(dwProcessId)));
#else
    HANDLE result = ::OpenProcess(dwDesiredAccess, bInheritHandle, dwProcessId);

    if (result == NULL)
    {
        osErrorCode = ::GetLastError();
        WriteWarning(
            TraceType_ProcessUtility,
            "OpenProcess failed with {0}: DesiredAccess:{1}, InheritHandle={2}, ProcessId={3}",
            osErrorCode,
            dwDesiredAccess,
            bInheritHandle,
            dwProcessId);
        return ErrorCode(ErrorCodeValue::OperationFailed);
    }

    try
    {
        processHandle = make_unique<Handle>(result);
    }
    catch (...)
    {
        ::CloseHandle(result);
        throw;
    }
#endif

    return ErrorCode(ErrorCodeValue::Success);
}

pid_t ProcessUtility::GetProcessId()
{
    return static_cast<pid_t>(opensf::os::process_id());
}

DWORD ProcessUtility::GetThreadId()
{
    return static_cast<DWORD>(opensf::os::thread_id());
}

ErrorCode ProcessUtility::CreateProcess(
    wstring const & commandLine,
    wstring const & workingDirectory,
    vector<wchar_t> & environmentBlock,
    DWORD dwCreationFlags,
    __out HandleUPtr & processHandle,
    __out HandleUPtr & threadHandle)
{
    pid_t processId = 0;
    return CreateProcess(
        commandLine,
        workingDirectory,
        environmentBlock,
        dwCreationFlags,
        processHandle,
        threadHandle,
        processId);
};

ErrorCode ProcessUtility::CreateProcess(
    wstring const & commandLine,
    wstring const & workingDirectory,
    vector<wchar_t> & environmentBlock,
    DWORD dwCreationFlags,
    __out HandleUPtr & processHandle,
    __out HandleUPtr & threadHandle,
    pid_t & processId)
{
    processId = 0;
    processHandle.reset();
    threadHandle.reset();
#if defined(PLATFORM_UNIX)
    auto line = StringUtility::Utf16ToUtf8(commandLine);
    vector<string> arguments;
    for (size_t i = 0; i < line.size();)
    {
        i = line.find_first_not_of(" \t\r\n\f\v", i);
        if (i == string::npos) break;

        auto & argument = arguments.emplace_back();
        bool quoted = false;
        for (; i < line.size(); ++i)
        {
            char c = line[i];
            if (!quoted && isspace(static_cast<unsigned char>(c))) break;
            if (c == '"') quoted = !quoted;
            else if (c == '\\' && line[i + 1] == '"') argument += line[++i];
            else argument += c;
        }
        if (quoted) return ErrorCodeValue::InvalidArgument;
    }
    if (arguments.empty() || arguments.front().empty()) return ErrorCodeValue::InvalidArgument;
    std::replace(arguments.front().begin(), arguments.front().end(), '\\', '/');

    vector<string> environment;
    for (auto entry = environmentBlock.begin(); entry != environmentBlock.end() && *entry; )
    {
        auto end = find(entry, environmentBlock.end(), L'\0');
        if (end == environmentBlock.end()) return ErrorCodeValue::InvalidArgument;
        environment.push_back(StringUtility::Utf16ToUtf8(wstring(entry, end)));
        entry = end + 1;
    }
    auto pointers = [](vector<string> & values)
    {
        vector<char *> result;
        for (auto & value : values) result.push_back(value.data());
        result.push_back(nullptr);
        return result;
    };
    auto argv = pointers(arguments);
    auto envp = pointers(environment);
    auto directory = StringUtility::Utf16ToUtf8(workingDirectory);

    // Install the SIGCHLD watcher before a short-lived child can exit.
    ProcessWait::Setup();
    posix_spawn_file_actions_t actions;
    int error = posix_spawn_file_actions_init(&actions);
    if (error != 0) return ErrorCode::FromErrno(error);
    if (!directory.empty()) error = posix_spawn_file_actions_addchdir_np(&actions, directory.c_str());
    pid_t child = 0;
    if (error == 0)
    {
        error = posix_spawn(&child, argv.front(), &actions, nullptr, argv.data(), envp.data());
    }
    posix_spawn_file_actions_destroy(&actions);
    if (error != 0) return ErrorCode::FromErrno(error);

    auto handle = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(child));
    try
    {
        processHandle = make_unique<Handle>(handle);
        threadHandle = make_unique<Handle>(nullptr);
    }
    catch (...)
    {
        TerminateProcess(handle);
        processHandle.reset();
        throw;
    }
    processId = child;
    return ErrorCodeValue::Success;
#else
    auto retval = ErrorCode(ErrorCodeValue::OperationFailed);

    // prepare parameters for CreateProcess
    LPCTSTR lpApplicationName = NULL;
    LPTSTR lpCommandLine = const_cast<LPTSTR>(commandLine.c_str());
    LPSECURITY_ATTRIBUTES lpProcessAttributes = NULL;
    LPSECURITY_ATTRIBUTES lpThreadAttributes = NULL;
    BOOL bInheritHandles = false;

    LPVOID lpEnvironment = NULL;
    if (environmentBlock.size() != 0)
    {
        lpEnvironment = &(environmentBlock.front());
    }

    LPCTSTR lpCurrentDirectory = NULL;
    if (workingDirectory.length() != 0)
    {
        lpCurrentDirectory = workingDirectory.c_str();
    }

    STARTUPINFO startupInfo{};
    startupInfo.cb = sizeof(startupInfo);

    PROCESS_INFORMATION processInfo{};

    BOOL success = ::CreateProcessW(
        lpApplicationName,
        lpCommandLine,
        lpProcessAttributes,
        lpThreadAttributes,
        bInheritHandles,
        dwCreationFlags,
        lpEnvironment,
        lpCurrentDirectory,
        &startupInfo,
        &processInfo);

    try
    {
        if (success)
        {
            processHandle = make_unique<Handle>(processInfo.hProcess);
            threadHandle = make_unique<Handle>(processInfo.hThread);

            WriteInfo(
                TraceType_ProcessUtility,
                "CreateProcess Successful for CommandLine:{0}. ProcessId:{1} MainThreadId:{2} ProcessHandle:{3}",
                commandLine,
                processInfo.dwProcessId,
                processInfo.dwThreadId,
                processInfo.hProcess);

            retval = ErrorCode(ErrorCodeValue::Success);
            processId = processInfo.dwProcessId;
        }
        else
        {
            DWORD error = ::GetLastError();
            WriteError(
                TraceType_ProcessUtility,
                "CreateProcess failed with {0}: CommandLine:{1}",
                error, 
                commandLine);
        }
    }
    catch(...)
    {
        CleanupProcess(processHandle, &processInfo);
        CleanupCreateProcessHandles(processHandle, threadHandle, &processInfo);
        throw;
    }

    return retval;
#endif
}

#if !defined(PLATFORM_UNIX)
ErrorCode ProcessUtility::ExecuteCommandLine(wstring const & commandLine, DWORD timeoutInMilliseconds)
{
    HandleUPtr procHandle;
    HandleUPtr threadHandle;
    vector<wchar_t> envBlock(0);

    auto error = ProcessUtility::CreateProcessW(
        commandLine,
        Directory::GetCurrentDirectoryW(),
        envBlock,
        CREATE_UNICODE_ENVIRONMENT | CREATE_NO_WINDOW,
        procHandle,
        threadHandle);

    if (!error.IsSuccess())
    {
        WriteWarning(
            TraceType_ProcessUtility,
            "ExecuteCommandLine failed with {0} executing the command \"{1}\"",
            error,
            commandLine);

        return error;
    }

    ::WaitForSingleObject(procHandle->Value, timeoutInMilliseconds);
    DWORD exitCode;
    ::GetExitCodeProcess(procHandle->Value, &exitCode);

    return ErrorCode::FromHResult(exitCode);
}
#endif

#if defined(PLATFORM_UNIX)

ErrorCode ProcessUtility::GetStatusOutput(string const & cmdline, string & output)
{
    vector<string> lines;
    auto error = GetStatusOutput(cmdline, lines);
    StringWriterA sw(output);
    for(auto const & line : lines)
    {
        sw.WriteLine(line);
    }

    return error;
}

ErrorCode ProcessUtility::GetStatusOutput(string const & cmdline, vector<string> & outputLines)
{
    outputLines.clear();

    auto file = popen(cmdline.c_str(), "re");
    if (!file) return ErrorCode::FromErrno();

    char* line = nullptr;
    KFinally([=] { if(line) free(line); });

    size_t len = 0;
    while(getline(&line, &len, file) != -1)
    {
        for (int i = len - 1; i >= 0; --i) //newline may not be at the end
        {
            if (line[i] == '\n')
            {
                line[i] = 0; //erase newline
                break;
            }
        }
        outputLines.emplace_back(line);
    }

    auto status = pclose(file);
    return ErrorCode(ErrorCodeValue::Enum(status));
}

#else
ErrorCode ProcessUtility::CreateAnnonymousJob(
    bool allowBreakaway,
    __out HandleUPtr & jobHandle)
{
    auto retval = ErrorCode(ErrorCodeValue::OperationFailed);

    jobHandle.reset();

    // create job object
    HANDLE handle = NULL;
    try
    {
        handle = ::CreateJobObjectW(NULL, NULL);
        if (!handle)
        {
            DWORD error = ::GetLastError();
            WriteError(
                TraceType_ProcessUtility,
                "CreateJobObject failed with {0}.",
                error);
        }
        else
        {
            jobHandle = make_unique<Handle>(handle);
        }
    }
    catch(...)
    {
        if (handle)
        {
            ::CloseHandle(handle);
        }
        throw;
    }

    JOBOBJECT_EXTENDED_LIMIT_INFORMATION jobInfo{};

    if (allowBreakaway)
    {
        jobInfo.BasicLimitInformation.LimitFlags |= JOB_OBJECT_LIMIT_BREAKAWAY_OK;
    }
    jobInfo.BasicLimitInformation.LimitFlags |= JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;


    // set required limits on the job object
    if (!::SetInformationJobObject(
        jobHandle->Value,
        ::JobObjectExtendedLimitInformation,
        &jobInfo,
        sizeof(jobInfo)))
    {
        DWORD error = ::GetLastError();
        WriteError(
            TraceType_ProcessUtility,
            "SetInformationJobObject failed with {0}: JobHandle={1}",
            error,
            jobHandle->Value);

        jobHandle.reset();
    }
    else
    {
        retval = ErrorCode(ErrorCodeValue::Success);
    }

    return retval;
}

ErrorCode ProcessUtility::ResumeProcess(
    HandleUPtr const & processHandle,
    HandleUPtr const & threadHandle)
{
    auto prevSuspendCount = ::ResumeThread(threadHandle->Value);

    // > 1 indicates that suspended count did not get decremented to 0 after this call. Process still suspended.
    // == -1 indicates that the API failed.
    if (prevSuspendCount > 1 || prevSuspendCount == -1)
    {
        DWORD error = ::GetLastError();
        WriteError(
            TraceType_ProcessUtility,
            "ResumeProcess failed with {0}: ProcessHandle:{1} ThreadHandle:{2} PreviousSuspendCount:{3}",
            error,
            processHandle->Value,
            threadHandle->Value,
            prevSuspendCount);

        return ErrorCode(ErrorCodeValue::OperationFailed);
    }
    else
    {
        return ErrorCode(ErrorCodeValue::Success);
    }
}
#endif

void ProcessUtility::TerminateProcess(HandleUPtr const & processHandle)
{
    if ((processHandle) && (processHandle->Value))
    {
        TerminateProcess(processHandle->Value);
    }
}

void ProcessUtility::TerminateProcess(HANDLE processHandle)
{
    auto error = TryTerminateProcess(processHandle, ErrorCodeValue::ProcessDeactivated & 0xffff);
    if (!error.IsSuccess())
    {
        WriteNoise(
            TraceType_ProcessUtility,
            "TerminateProcess failed: ProcessHandle:{0}, error:{1}",
            processHandle,
            error);
    }
}

ErrorCode ProcessUtility::TryTerminateProcess(HANDLE processHandle, UINT exitCode)
{
#if defined(PLATFORM_UNIX)
    auto pid = reinterpret_cast<uintptr_t>(processHandle);
    // A Linux process handle is a PID, never a descriptor or a process group.
    if (pid == 0 || !std::in_range<pid_t>(pid)) return ErrorCode::FromWin32Error(ERROR_INVALID_HANDLE);
    if (pid == opensf::os::process_id()) ProcessTerminationService::ExitWithCode(static_cast<int>(exitCode));
    if (::kill(static_cast<pid_t>(pid), SIGKILL) != 0)
    {
        if (errno == ESRCH) return ErrorCode::FromWin32Error(ERROR_INVALID_HANDLE);
        if (errno == EPERM) return ErrorCode::FromWin32Error(ERROR_ACCESS_DENIED);
        return ErrorCode::FromWin32Error(ERROR_INTERNAL_ERROR);
    }
#else
    if (!::TerminateProcess(processHandle, exitCode)) return ErrorCode::FromWin32Error();
#endif
    return ErrorCodeValue::Success;
}

void ProcessUtility::CleanupProcess(
    HandleUPtr const & processHandle,
    LPPROCESS_INFORMATION lpProcessInformation)
{
    if (processHandle)
    {
        TerminateProcess(processHandle->Value);
    }
    else
    {
        if (lpProcessInformation->hProcess)
        {
            TerminateProcess(lpProcessInformation->hProcess);
        }
    }
}

#if !defined(PLATFORM_UNIX)
ErrorCode ProcessUtility::AssociateProcessToJob(
    HandleUPtr const & jobHandle,
    HandleUPtr const & processHandle)
{
    if (!::AssignProcessToJobObject(jobHandle->Value, processHandle->Value))
    {
        DWORD error = ::GetLastError();
        WriteError(
            TraceType_ProcessUtility,
            "AssignProcessToJobObject failed with {0}: JobHandle:{1} ProcessHandle:{2}",
            error,
            jobHandle->Value,
            processHandle->Value);

        return ErrorCode(ErrorCodeValue::OperationFailed);
    }
    else
    {
        return ErrorCode(ErrorCodeValue::Success);
    }
}
#endif

void ProcessUtility::CleanupCreateProcessHandles(
    HandleUPtr & processHandle,
    HandleUPtr & threadHandle,
    LPPROCESS_INFORMATION lpProcessInformation)
{
#if defined(PLATFORM_UNIX)
    processHandle.reset();
    threadHandle.reset();
#else
    if (processHandle) 
    {
        processHandle.reset();
    }
    else
    {
        if (lpProcessInformation && lpProcessInformation->hProcess)
        {
            ::CloseHandle(lpProcessInformation->hProcess);
        }
    }

    if (threadHandle)
    {
        threadHandle.reset();
    }
    else
    {
        if (lpProcessInformation && lpProcessInformation->hThread)
        {
            ::CloseHandle(lpProcessInformation->hThread);
        }
    }
#endif
}

#if !defined(PLATFORM_UNIX)
ErrorCode ProcessUtility::GetProcessExitCode(
    Handle const & processHandle,
    __out DWORD & exitCode)
{
    if (!::GetExitCodeProcess(processHandle.Value, &exitCode))
    {
        DWORD error = ::GetLastError();

        /*
            Getting exit code of the process should not fail except
            in scenarios where the parent is going down due to assert
            (Example: Fabric.exe is crashing at which point GetExitCode of
             the host processes return 5 (AccessDenied))

            Special case that to not trace at error to avoid drowning out
            the actual error trace in noise
        */

        if (error == ERROR_ACCESS_DENIED)
        {
            WriteWarning(
                TraceType_ProcessUtility,
                "GetExitCodeProcess failed with {0}: ProcessHandle:{1}",
                error,
                processHandle.Value);
        }
        else
        {
            WriteError(
                TraceType_ProcessUtility,
                "GetExitCodeProcess failed with {0}: ProcessHandle:{1}",
                error,
                processHandle.Value);            
        }

        return ErrorCode(ErrorCodeValue::OperationFailed);
    }
    else
    {
        return ErrorCode(ErrorCodeValue::Success);
    }
}
#endif

ErrorCode ProcessUtility::ParseCommandLine(wstring const & commandLine, wstring & exePath, wstring & arguments)
{
    if (commandLine.empty()) 
    { 
        WriteWarning(
            TraceType_ProcessUtility,
            "ParseCommandLine: Invalid CommandLine {0}",
            commandLine);
        return ErrorCode::FromHResult(E_INVALIDARG); 
    }

    arguments = L"";
    if (commandLine[0] == L'"')
    {
        // find next quote
        size_t i = commandLine.find_first_of(L'"', 1);
        if (i == string::npos)
        {
             WriteWarning(
                TraceType_ProcessUtility,
                "ParseCommandLine: Invalid CommandLine {0}",
                commandLine);
            return ErrorCode::FromHResult(E_INVALIDARG);
        }

        exePath = commandLine.substr(1, i - 1);
        if (commandLine.length() > (i+1))
        {
            arguments = commandLine.substr(i+1);
            StringUtility::TrimWhitespaces(arguments);
        }
    }
    else
    {
        size_t i = commandLine.find_first_of(L' ', 1);
        if (i == string::npos)
        {
            exePath = commandLine;
        }
        else
        {
            exePath = commandLine.substr(0, i);
            if (commandLine.length() > (i+1))
            {
                arguments = commandLine.substr(i+1);
                StringUtility::TrimWhitespaces(arguments);
            }
        }
    }

    return ErrorCode(ErrorCodeValue::Success);
}

wstring ProcessUtility::GetCommandLine(wstring const & exePath, wstring const & arguments)
{
    wstring commandLine = L"";

    if (arguments.length() == 0)
    {
        if (!StringUtility::StartsWith<wstring>(exePath, L"\""))
        {
            commandLine.append(L"\"");
        }
        commandLine.append(exePath);

        if (!StringUtility::EndsWith<wstring>(exePath, L"\""))
        {
            commandLine.append(L"\"");
        }

    }
    else
    {
        if (!StringUtility::StartsWith<wstring>(exePath, L"\""))
        {
            commandLine.append(L"\"");
        }
        commandLine.append(exePath);

        if (!StringUtility::EndsWith<wstring>(exePath, L"\""))
        {
            commandLine.append(L"\"");
        }
        commandLine.append(L" ");
        commandLine.append(arguments);
    }

    return commandLine;
}


#if !defined(PLATFORM_UNIX)
// enables synchronize access on the current process to all the users
ErrorCode ProcessUtility::EnableSynchronizeAccess()
{
    ProcessHandle thisProcess(::GetCurrentProcess(), false);
    return ProcessUtility::EnableSynchronizeAccess(thisProcess, WinWorldSid);
}

// enables synchronize access on the specified process to the specified well known user
ErrorCode ProcessUtility::EnableSynchronizeAccess(ProcessHandle const & processHandle, WELL_KNOWN_SID_TYPE wellKnownSidType)
{
    WriteNoise(
        TraceType_ProcessUtility,
        "Enabling SYNCHRONIZE access to everyone for ProcessHandle={0}", 
        processHandle.Value); 

    SidSPtr sid;
    auto error = BufferedSid::CreateSPtr(wellKnownSidType, sid);
    WriteTrace(
        error.ToLogLevel(),
        TraceType_ProcessUtility,
        "CreateSid: ErrorCode={0}", 
        error);
    if (!error.IsSuccess()) { return error; }

    error = SecurityUtility::UpdateProcessAcl(processHandle, sid, SYNCHRONIZE);
    WriteTrace(
        error.ToLogLevel(),
        TraceType_ProcessUtility,
        "UpdateProcessAcl: ErrorCode={0}",
        error); 
    return error;
}
#endif


#if !defined(PLATFORM_UNIX)
ErrorCode ProcessUtility::GetProcessSidString(__out wstring & stringSid)
{
    ProcessHandle thisProcess(::GetCurrentProcess(), false);
    return ProcessUtility::GetProcessSidString(thisProcess, stringSid);
}

ErrorCode ProcessUtility::GetProcessSidString(ProcessHandle const & processHandle, __out wstring & stringSid)
{
    WriteNoise(
        TraceType_ProcessUtility,
        "GetProcessSidString: ProcessHandle={0}", 
        processHandle.Value);

    AccessTokenSPtr accessToken;
    auto error = AccessToken::CreateProcessToken(processHandle.Value, TOKEN_QUERY, accessToken);
    WriteTrace(
        error.ToLogLevel(),
        TraceType_ProcessUtility,
        "CreateProcessToken: ErrorCode={0}", 
        error);
    if (!error.IsSuccess()) { return error; }

    SidSPtr sid;
    error = accessToken->GetUserSid(sid);
    WriteTrace(
        error.ToLogLevel(),
        TraceType_ProcessUtility,
        "AccessToken::GetUserSid: ErrorCode={0}", 
        error);
    if (!error.IsSuccess()) { return error; }

    error = sid->ToString(stringSid);
    WriteTrace(
        error.ToLogLevel(),
        TraceType_ProcessUtility,
        "Sid::ToString: ErrorCode={0}", 
        error);
    if (!error.IsSuccess()) { return error; }

    WriteNoise(
        TraceType_ProcessUtility,
        "GetProcessSidString: stringSid={0}", 
        stringSid);
    return ErrorCode(ErrorCodeValue::Success);
}
#endif

ErrorCode ProcessUtility::CreateDefaultEnvironmentBlock(__out vector<wchar_t> & envBlock)
{
    EnvironmentMap envMap;
    if (!Environment::GetEnvironmentMap(envMap)) { return ErrorCode(ErrorCodeValue::OperationFailed); }

    wstring configStoreEnvVarName;
    wstring configStoreEnvVarValue;

    auto error = ComProxyConfigStore::FabricGetConfigStoreEnvironmentVariable(configStoreEnvVarName, configStoreEnvVarValue);
    if (!error.IsSuccess()) { return error; }
    if (!configStoreEnvVarName.empty())
    {
        envMap[configStoreEnvVarName] = configStoreEnvVarValue;
    }

    Environment::ToEnvironmentBlock(envMap, envBlock);
    return ErrorCode(ErrorCodeValue::Success);
}

#if !defined(PLATFORM_UNIX)
_Use_decl_annotations_
ErrorCode ProcessUtility::GetProcessImageName(DWORD processId, wstring & imageName)
{
    imageName.clear();

    HandleUPtr process;
    ErrorCode error = ProcessUtility::OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId, process);
    if (!error.IsSuccess())
    {
        return error;
    }

    vector<WCHAR> buffer(1024);
    for (int i = 0; i < 3; ++ i)
    {
        if (::GetProcessImageFileName(process->Value, buffer.data(), (DWORD)buffer.size()) > 0)
        {
            imageName = buffer.data();
            return ErrorCode();
        }

        DWORD lastError = ::GetLastError();
        if (lastError != ERROR_INSUFFICIENT_BUFFER)
        {
            return ErrorCode::FromWin32Error(lastError);
        }

        buffer.resize(buffer.size() * 2);
    }

    return ErrorCodeValue::OperationFailed;
}
#endif
