// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessUtility.h"
#include "Common/ComBaseImports.h"
#include "Common/ConfigStore.h"
import opensf.common.com.config;
import opensf.fabriccommon.internal;
#include "Common/Environment.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Handle.h"
#include "Common/ProcessInfo.h"
#include "Common/StringLiteral.h"
#include "Common/Utility.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;

using namespace Common;

StringLiteral TraceType_ProcessUtility = "ProcessUtility";

static constexpr std::uint32_t CreateNewConsole = 0x00000010;
static constexpr std::uint32_t CreateSuspended = 0x00000004;
static constexpr std::uint32_t CreateNewProcessGroup = 0x00000200;
static constexpr std::uint32_t CreateBreakawayFromJob = 0x01000000;

std::uint32_t ProcessUtility::CreationFlags_SuspendedProcessWithJobBreakaway =
    CreateNewConsole |
    CreateUnicodeEnvironment |
    CreateNewProcessGroup |
    CreateSuspended |
    CreateBreakawayFromJob;

std::uint32_t ProcessUtility::CreationFlags_SuspendedProcessWithJobBreakawayNoWindow =
    CreateNoWindow |
    CreateUnicodeEnvironment |
    CreateNewProcessGroup |
    CreateSuspended |
    CreateBreakawayFromJob;

ErrorCode ProcessUtility::OpenProcess(
    std::uint32_t dwDesiredAccess,
    int bInheritHandle,
    std::uint32_t dwProcessId,
    /* [out] */ HandleUPtr & processHandle)
{
    std::uint32_t osErrorCode = 0;
    return OpenProcess(
        dwDesiredAccess,
        bInheritHandle,
        dwProcessId,
        processHandle,
        osErrorCode);
}

pid_t ProcessUtility::GetProcessId()
{
    return static_cast<pid_t>(ProcessInfo::CurrentProcessId());
}

std::uint32_t ProcessUtility::GetThreadId()
{
    return ProcessInfo::CurrentThreadId();
}

ErrorCode ProcessUtility::CreateProcessW(
    std::wstring const & commandLine,
    std::wstring const & workingDirectory,
    std::vector<wchar_t> & environmentBlock,
    std::uint32_t dwCreationFlags,
    /* [out] */ HandleUPtr & processHandle,
    /* [out] */ HandleUPtr & threadHandle)
{
    pid_t processId = 0;
    return CreateProcessW(
        commandLine,
        workingDirectory,
        environmentBlock,
        dwCreationFlags,
        processHandle,
        threadHandle,
        processId);
};

void ProcessUtility::TerminateProcess(HandleUPtr const & processHandle)
{
    if ((processHandle) && (processHandle->Value))
    {
        TerminateProcess(processHandle->Value);
    }
}

void ProcessUtility::TerminateProcess(NativeHandle processHandle)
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

ErrorCode ProcessUtility::ParseCommandLine(std::wstring const & commandLine, std::wstring & exePath, std::wstring & arguments)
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
        std::size_t i = commandLine.find_first_of(L'"', 1);
        if (i == std::string::npos)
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
        std::size_t i = commandLine.find_first_of(L' ', 1);
        if (i == std::string::npos)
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

std::wstring ProcessUtility::GetCommandLineW(std::wstring const & exePath, std::wstring const & arguments)
{
    std::wstring commandLine = L"";

    if (arguments.length() == 0)
    {
        if (!StringUtility::StartsWith<std::wstring>(exePath, L"\""))
        {
            commandLine.append(L"\"");
        }
        commandLine.append(exePath);

        if (!StringUtility::EndsWith<std::wstring>(exePath, L"\""))
        {
            commandLine.append(L"\"");
        }

    }
    else
    {
        if (!StringUtility::StartsWith<std::wstring>(exePath, L"\""))
        {
            commandLine.append(L"\"");
        }
        commandLine.append(exePath);

        if (!StringUtility::EndsWith<std::wstring>(exePath, L"\""))
        {
            commandLine.append(L"\"");
        }
        commandLine.append(L" ");
        commandLine.append(arguments);
    }

    return commandLine;
}

ErrorCode ProcessUtility::CreateDefaultEnvironmentBlock(/* [out] */ std::vector<wchar_t> & envBlock)
{
    EnvironmentMap envMap;
    if (!Environment::GetEnvironmentMap(envMap)) { return ErrorCode(ErrorCodeValue::OperationFailed); }

    std::wstring configStoreEnvVarName;
    std::wstring configStoreEnvVarValue;

    auto error = ComProxyConfigStore::FabricGetConfigStoreEnvironmentVariable(configStoreEnvVarName, configStoreEnvVarValue);
    if (!error.IsSuccess()) { return error; }
    if (!configStoreEnvVarName.empty())
    {
        envMap[configStoreEnvVarName] = configStoreEnvVarValue;
    }

    Environment::ToEnvironmentBlock(envMap, envBlock);
    return ErrorCode(ErrorCodeValue::Success);
}
