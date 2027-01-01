// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessUtility.h"
#include <windows.h>
#include <psapi.h>
#include "Common/AccessToken.h"
#include "Common/Directory.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Handle.h"
#include "Common/ProcessHandle.h"
#include "Common/SecurityUtility.h"
#include "Common/Sid.h"
#include "Common/StringLiteral.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace std;
using namespace Common;

extern StringLiteral TraceType_ProcessUtility;

ErrorCode ProcessUtility::ExecuteCommandLine(wstring const & commandLine, std::uint32_t timeoutInMilliseconds)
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
            return ErrorCode::FromWin32Error(error);
        }
        jobHandle = make_unique<Handle>(handle);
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

ErrorCode ProcessUtility::GetProcessExitCode(
    Handle const & processHandle,
    __out std::uint32_t & exitCode)
{
    DWORD nativeExitCode;
    if (!::GetExitCodeProcess(processHandle.Value, &nativeExitCode))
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
    exitCode = nativeExitCode;
    return ErrorCode(ErrorCodeValue::Success);
}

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

_Use_decl_annotations_
ErrorCode ProcessUtility::GetProcessImageName(std::uint32_t processId, wstring & imageName)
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
