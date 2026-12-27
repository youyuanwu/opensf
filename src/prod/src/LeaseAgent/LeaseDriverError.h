#pragma once

#include <windows.h>

namespace LeaseWrapper
{
    // Publish a failure from a local check using the lease driver's last-error contract.
    void SetLeaseDriverError(DWORD error) noexcept;
}
