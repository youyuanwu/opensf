// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessUtility.h"
import opensf.win32.errors;
#include <sys/types.h>
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Handle.h"
#include "Common/ProcessTerminationService.h"
#include "Common/ProcessWait.h"

import std;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.os.child_process;
import opensf.os.process;

using namespace Common;

ErrorCode ProcessUtility::OpenProcess(
    std::uint32_t dwDesiredAccess,
    int bInheritHandle,
    std::uint32_t dwProcessId,
    /* [out] */ Common::HandleUPtr & processHandle,
    /* [out] */ std::uint32_t & osErrorCode)
{
    if (dwProcessId == 0 || !std::in_range<pid_t>(dwProcessId))
    {
        osErrorCode = opensf::win32::InvalidParameter;
        return ErrorCodeValue::OperationFailed;
    }
    processHandle = std::make_unique<Handle>(reinterpret_cast<NativeHandle>(static_cast<std::uintptr_t>(dwProcessId)));

    return ErrorCode(ErrorCodeValue::Success);
}

ErrorCode ProcessUtility::CreateProcessW(
    std::wstring const & commandLine,
    std::wstring const & workingDirectory,
    std::vector<wchar_t> & environmentBlock,
    std::uint32_t dwCreationFlags,
    /* [out] */ HandleUPtr & processHandle,
    /* [out] */ HandleUPtr & threadHandle,
    pid_t & processId)
{
    processId = 0;
    processHandle.reset();
    threadHandle.reset();
    auto line = StringUtility::Utf16ToUtf8(commandLine);
    std::vector<std::string> arguments;
    for (std::size_t i = 0; i < line.size();)
    {
        i = line.find_first_not_of(" \t\r\n\f\v", i);
        if (i == std::string::npos) break;

        auto & argument = arguments.emplace_back();
        bool quoted = false;
        for (; i < line.size(); ++i)
        {
            char c = line[i];
            if (!quoted && std::isspace(static_cast<unsigned char>(c))) break;
            if (c == '"') quoted = !quoted;
            else if (c == '\\' && line[i + 1] == '"') argument += line[++i];
            else argument += c;
        }
        if (quoted) return ErrorCodeValue::InvalidArgument;
    }
    if (arguments.empty() || arguments.front().empty()) return ErrorCodeValue::InvalidArgument;
    std::replace(arguments.front().begin(), arguments.front().end(), '\\', '/');

    std::vector<std::string> environment;
    for (auto entry = environmentBlock.begin(); entry != environmentBlock.end() && *entry; )
    {
        auto end = std::find(entry, environmentBlock.end(), L'\0');
        if (end == environmentBlock.end()) return ErrorCodeValue::InvalidArgument;
        environment.push_back(StringUtility::Utf16ToUtf8(std::wstring(entry, end)));
        entry = end + 1;
    }
    auto directory = StringUtility::Utf16ToUtf8(workingDirectory);

    // Install the SIGCHLD watcher before a short-lived child can exit.
    ProcessWait::Setup();
    auto child = opensf::os::spawn_process(arguments, environment, directory);
    if (!child) { return ErrorCode::FromErrno(child.error().value()); }

    auto handle = reinterpret_cast<NativeHandle>(static_cast<std::uintptr_t>(*child));
    try
    {
        processHandle = std::make_unique<Handle>(handle);
        threadHandle = std::make_unique<Handle>(nullptr);
    }
    catch (...)
    {
        TerminateProcess(handle);
        processHandle.reset();
        throw;
    }
    processId = *child;
    return ErrorCodeValue::Success;
}

ErrorCode ProcessUtility::GetStatusOutput(std::string const & cmdline, std::string & output)
{
    std::vector<std::string> lines;
    auto error = GetStatusOutput(cmdline, lines);
    StringWriterA sw(output);
    for(auto const & line : lines)
    {
        sw.WriteLine(line);
    }

    return error;
}

ErrorCode ProcessUtility::GetStatusOutput(std::string const & cmdline, std::vector<std::string> & outputLines)
{
    outputLines.clear();

    auto output = opensf::os::capture_shell_output(cmdline);
    if (!output) { return ErrorCode::FromErrno(output.error().value()); }
    outputLines = std::move(output->lines);
    return ErrorCode(static_cast<ErrorCodeValue::Enum>(output->status));
}

ErrorCode ProcessUtility::TryTerminateProcess(NativeHandle processHandle, std::uint32_t exitCode)
{
    auto pid = reinterpret_cast<std::uintptr_t>(processHandle);
    // A Linux process handle is a PID, never a descriptor or a process group.
    if (pid == 0 || !std::in_range<pid_t>(pid)) return ErrorCode::FromWin32Error(opensf::win32::InvalidHandle);
    if (pid == opensf::os::process_id()) ProcessTerminationService::ExitWithCode(static_cast<int>(exitCode));
    if (auto error = opensf::os::terminate_process(static_cast<pid_t>(pid)))
    {
        if (error == std::errc::no_such_process) return ErrorCode::FromWin32Error(opensf::win32::InvalidHandle);
        if (error == std::errc::operation_not_permitted) return ErrorCode::FromWin32Error(opensf::win32::AccessDenied);
        return ErrorCode::FromWin32Error(opensf::win32::InternalError);
    }
    return ErrorCodeValue::Success;
}
