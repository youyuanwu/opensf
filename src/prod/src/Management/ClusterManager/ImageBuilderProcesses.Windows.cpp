#include "ImageBuilderProcesses.h"

using namespace Common;
using namespace Management::ClusterManager;

DWORD const ImageBuilderProcesses::DisabledExitCode = ErrorCodeValue::ImageBuilderDisabled & 0xffff;
DWORD const ImageBuilderProcesses::AbortedExitCode = ErrorCodeValue::ImageBuilderAborted & 0xffff;

void ImageBuilderProcesses::ReapAfterFailedWait(pid_t)
{
    // Closing the process handle is sufficient on Windows.
}
