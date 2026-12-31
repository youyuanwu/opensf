#include "ImageBuilderProcesses.h"
#include "Common/ProcessUtility.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Management::ClusterManager;

namespace
{
    void Terminate(NativeHandle process, std::uint32_t exitCode)
    {
        auto error = ProcessUtility::TryTerminateProcess(process, exitCode);
        if (!error.IsSuccess())
            Trace.WriteInfo("ImageBuilderProxy", "Failed to terminate ImageBuilder process {0}: {1}", process, error);
    }
}

void ImageBuilderProcesses::Enable()
{
    std::lock_guard guard(lock_);
    enabled_ = true;
}

bool ImageBuilderProcesses::IsEnabled() const
{
    std::lock_guard guard(lock_);
    return enabled_;
}

void ImageBuilderProcesses::Disable()
{
    std::lock_guard guard(lock_);
    enabled_ = false;
    for (auto process : active_) Terminate(process, DisabledExitCode);
    active_.clear();
}

void ImageBuilderProcesses::Abort(NativeHandle process)
{
    std::lock_guard guard(lock_);
    if (erase(active_, process)) Terminate(process, AbortedExitCode);
}

ErrorCode ImageBuilderProcesses::Start(std::wstring const & commandLine, std::vector<wchar_t> & environment,
    HandleUPtr & process, pid_t & pid)
{
    std::lock_guard guard(lock_);
    if (!enabled_) return ErrorCodeValue::ObjectClosed;

    // Allocate the registration before launching. The primary thread handle is not needed.
    active_.reserve(active_.size() + 1);
    HandleUPtr thread;
    auto error = ProcessUtility::CreateProcess(commandLine, L"", environment,
        ProcessUtility::CreateNoWindow | ProcessUtility::CreateUnicodeEnvironment, process, thread, pid);
    if (error.IsSuccess()) active_.push_back(process->Value);
    return error;
}

void ImageBuilderProcesses::Finish(HandleUPtr & process, pid_t pid, bool waitFailed)
{
    {
        std::lock_guard guard(lock_);
        if (erase(active_, process->Value) && waitFailed) Terminate(process->Value, AbortedExitCode);
    }
    if (waitFailed) ReapAfterFailedWait(pid);
    process.reset();
}
