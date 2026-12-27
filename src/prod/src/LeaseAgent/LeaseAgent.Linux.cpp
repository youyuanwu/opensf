#include "LeaseAgent/LeaseAgent.h"
#include "LeaseAgent/LeaseDriverError.h"
#include <cerrno>

import std;

void LeaseWrapper::SetLeaseDriverError(DWORD error) noexcept
{
    errno = static_cast<int>(error);
}

// The in-process Linux driver has no disk-probe heartbeat.
void LeaseWrapper::LeaseAgent::TryStartHeartbeat()
{
}

void LeaseWrapper::LeaseAgent::StopHeartbeat()
{
}
