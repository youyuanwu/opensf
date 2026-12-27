#include "retail/native/ServiceHost.h"
#include "Common/Global.h"

import std;

namespace
{
    auto shutdownRequested = Common::make_global<Common::ManualResetEvent>();

    BOOL WINAPI RequestShutdown(DWORD reason)
    {
        if (reason != CTRL_C_EVENT && reason != CTRL_BREAK_EVENT) return FALSE;
        return shutdownRequested->Set().IsSuccess();
    }
}

std::shared_ptr<Common::ManualResetEvent> ServiceHost::CreateExitEvent()
{
    if (!::SetConsoleCtrlHandler(RequestShutdown, TRUE))
        throw std::system_error(::GetLastError(), std::system_category(), "shutdown handler");
    return std::make_shared<Common::ManualResetEvent>();
}

int ServiceHost::WaitForExit(Common::ManualResetEvent & factoryFailure)
{
    HANDLE handles[] = {factoryFailure.GetHandle(), shutdownRequested->GetHandle()};
    auto result = ::WaitForMultipleObjects(2, handles, FALSE, INFINITE);
    if (result == WAIT_FAILED) throw std::system_error(::GetLastError(), std::system_category(), "shutdown wait");
    return result == WAIT_OBJECT_0 ? 2 : 0;
}

bool ServiceHost::IsDebuggerAttached()
{
    return ::IsDebuggerPresent();
}
