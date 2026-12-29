#include "ImageBuilderProcesses.h"
#include "Common/ProcessWait.h"
#include <signal.h>

using namespace Common;
using namespace Management::ClusterManager;

Win32ULong const ImageBuilderProcesses::DisabledExitCode = ErrorCodeValue::ImageBuilderDisabled & 0xff;
Win32ULong const ImageBuilderProcesses::AbortedExitCode = SIGKILL;

void ImageBuilderProcesses::ReapAfterFailedWait(pid_t pid)
{
    // A timed-out ProcessWait unregisters before invoking its callback. Keep a
    // replacement alive until ProcessWait consumes the terminated child's status.
    auto wait = ProcessWait::Create();
    wait->StartWait(pid, [wait](pid_t, ErrorCode const & result, Win32ULong) { result.ReadValue(); });
}
