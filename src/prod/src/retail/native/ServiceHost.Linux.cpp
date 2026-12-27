#include "retail/native/ServiceHost.h"
#include "retail/native/ShutdownSignal.h"

import std;

namespace
{
    class FactoryFailure final : public Common::ManualResetEvent
    {
        // Factory errors and process signals must wake the same blocking wait.
        void OnSetEvent() override { ShutdownSignal::Request(0); }
    };
}

std::shared_ptr<Common::ManualResetEvent> ServiceHost::CreateExitEvent()
{
    if (!ShutdownSignal::Install()) throw std::system_error(errno, std::generic_category(), "shutdown handler");
    return std::make_shared<FactoryFailure>();
}

int ServiceHost::WaitForExit(Common::ManualResetEvent & factoryFailure)
{
    if (!ShutdownSignal::Wait()) throw std::system_error(errno, std::generic_category(), "shutdown wait");
    return factoryFailure.IsSet() ? 2 : 0;
}

bool ServiceHost::IsDebuggerAttached()
{
    std::ifstream status("/proc/self/status");
    for (std::string key; status >> key; status.ignore(std::numeric_limits<std::streamsize>::max(), '\n'))
    {
        if (key == "TracerPid:")
        {
            int pid;
            return (status >> pid) && pid > 0;
        }
    }
    return false;
}
