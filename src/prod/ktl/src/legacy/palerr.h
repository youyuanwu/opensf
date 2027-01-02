// Copyright (c) 2017 Microsoft Corporation. All rights reserved.
#pragma once

#include <cstdint>

import opensf.ktl.status;
import opensf.ktl.win_error;

class LinuxError
{
public:
    static ktl::StatusCode LinuxErrorToNTStatus(int LinuxError);
    static int NTStatusToLinuxError(ktl::StatusCode Status);
    static std::uint32_t LinuxErrorToWinError(int error);
};

namespace WinError
{
    std::uint32_t NTStatusToWinError(ktl::StatusCode Status);
}
