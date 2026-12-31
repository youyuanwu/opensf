#include "ImageBuilderProcesses.h"
#include <cstdint>
#include "Common/ProcessWait.h"
#include <signal.h>

import std;

using namespace Common;
using namespace Management::ClusterManager;

std::uint32_t const ImageBuilderProcesses::DisabledExitCode = ErrorCodeValue::ImageBuilderDisabled & 0xff;
std::uint32_t const ImageBuilderProcesses::AbortedExitCode = SIGKILL;

void ImageBuilderProcesses::ReapAfterFailedWait(pid_t pid)
{
    // A timed-out ProcessWait unregisters before invoking its callback. Keep a
    // replacement alive until ProcessWait consumes the terminated child's status.
    auto wait = ProcessWait::Create();
    wait->StartWait(pid, [wait](pid_t, ErrorCode const & result, std::uint32_t) { result.ReadValue(); });
}
