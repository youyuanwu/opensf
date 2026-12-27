#pragma once

#include <memory>
#include "Common/WaitHandle.h"

namespace ServiceHost
{
    std::shared_ptr<Common::ManualResetEvent> CreateExitEvent();
    int WaitForExit(Common::ManualResetEvent & factoryFailure);
    bool IsDebuggerAttached();
}
