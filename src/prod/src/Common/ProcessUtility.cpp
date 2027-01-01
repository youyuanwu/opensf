// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessUtility.h"
#include <opensf/utf16.h>
#include "Common/ComBaseImports.h"
#include "Common/ConfigStore.h"
import opensf.common.com.config;
import opensf.fabriccommon.internal;
#include "Common/Environment.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Handle.h"
#include "Common/ProcessInfo.h"
#include "Common/ProcessTerminationService.h"
#include "Common/ProcessWait.h"
#include "Common/StringLiteral.h"
#include "Common/Utility.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.child_process;
import opensf.os.process;
import opensf.win32.errors;

using namespace Common;

StringLiteral TraceType_ProcessUtility = "ProcessUtility";

namespace
{
    HandleUPtr TakeHandle(opensf::os::process_handle & handle)
    {
        auto result = std::make_unique<Handle>(handle.get());
        handle.release();
        return result;
    }
}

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
    HandleUPtr & processHandle,
    std::uint32_t & osErrorCode)
{
    auto handle = opensf::os::open_process(dwDesiredAccess, bInheritHandle != 0, dwProcessId);
    if (!handle)
    {
        osErrorCode = handle.error() == std::errc::invalid_argument
            ? opensf::win32::InvalidParameter : static_cast<std::uint32_t>(handle.error().value());
        WriteWarning(TraceType_ProcessUtility,
            "OpenProcess failed with {0}: DesiredAccess:{1}, InheritHandle={2}, ProcessId={3}",
            osErrorCode, dwDesiredAccess, bInheritHandle, dwProcessId);
        return ErrorCodeValue::OperationFailed;
    }
    processHandle = TakeHandle(*handle);
    return ErrorCodeValue::Success;
}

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
    HandleUPtr & processHandle,
    HandleUPtr & threadHandle,
    pid_t & processId)
{
    processId = 0;
    processHandle.reset();
    threadHandle.reset();

    // Install the child watcher before even a short-lived process can exit.
    ProcessWait::Setup();
    auto launch = [&](auto create) -> std::expected<opensf::os::child_process, std::error_code>
    {
        if constexpr (std::same_as<opensf::os::process_string, std::wstring>)
        {
            return create(commandLine, workingDirectory, environmentBlock, dwCreationFlags);
        }
        else
        {
            auto line = opensf::utf16::to_utf8(commandLine);
            auto directory = opensf::utf16::to_utf8(workingDirectory);
            auto environment = opensf::utf16::to_utf8(std::wstring_view(environmentBlock));
            if (!line || !directory || !environment)
                return std::unexpected(std::make_error_code(std::errc::invalid_argument));
            return create(*line, *directory, *environment, dwCreationFlags);
        }
    };
    auto child = launch(opensf::os::create_process);
    if (!child)
    {
        auto error = child.error();
        if (error == std::errc::invalid_argument) { return ErrorCodeValue::InvalidArgument; }
        WriteError(TraceType_ProcessUtility, "CreateProcess failed with {0}", error.value());
        return ErrorCode::FromWin32Error(error.value());
    }

    auto handle = child->process.get();
    try
    {
        processHandle = TakeHandle(child->process);
        threadHandle = TakeHandle(child->thread);
        WriteInfo(TraceType_ProcessUtility,
            "CreateProcess successful. ProcessId:{0} MainThreadId:{1} ProcessHandle:{2}",
            child->id, child->thread_id, handle);
        processId = static_cast<pid_t>(child->id);
    }
    catch (...)
    {
        TerminateProcess(handle);
        processHandle.reset();
        threadHandle.reset();
        throw;
    }
    return ErrorCodeValue::Success;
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
}

ErrorCode ProcessUtility::GetCommandOutput(std::vector<std::string> const & args, std::string & output)
{
    std::vector<std::string> lines;
    auto error = GetCommandOutput(args, lines);
    StringWriterA writer(output);
    for (auto const & line : lines) { writer.WriteLine(line); }
    return error;
}

ErrorCode ProcessUtility::GetCommandOutput(std::vector<std::string> const & args, std::vector<std::string> & lines)
{
    lines.clear();
    auto output = opensf::os::capture_process(args);
    if (!output)
    {
        if (output.error() == std::errc::timed_out) { return ErrorCodeValue::Timeout; }
        return ErrorCode::FromErrno(output.error().value());
    }
    std::istringstream stream(std::move(output->out));
    for (std::string line; std::getline(stream, line);) { lines.push_back(std::move(line)); }
    return ErrorCode(static_cast<ErrorCodeValue::Enum>(output->status));
}

ErrorCode ProcessUtility::TryTerminateProcess(NativeHandle processHandle, std::uint32_t exitCode)
{
    if (opensf::os::requires_self_exit(processHandle))
        ProcessTerminationService::ExitWithCode(static_cast<int>(exitCode));
    auto error = opensf::os::terminate_process(processHandle, exitCode);
    if (!error) { return ErrorCodeValue::Success; }
    if (error == std::errc::bad_file_descriptor || error == std::errc::no_such_process)
        return ErrorCode::FromWin32Error(opensf::win32::InvalidHandle);
    if (error == std::errc::operation_not_permitted) { return ErrorCode::FromWin32Error(opensf::win32::AccessDenied); }
    if (error.category() == std::generic_category()) { return ErrorCode::FromWin32Error(opensf::win32::InternalError); }
    return ErrorCode::FromWin32Error(error.value());
}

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
