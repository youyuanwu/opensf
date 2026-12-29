/*++

    (c) 2017 by Microsoft Corp. All Rights Reserved.

    palerr.h

    Description:
        Platform abstraction layer for linux - error mapping

    History:

--*/

#pragma once

#include "KtlStatus.h"

class LinuxError {

  public:
    static ktl::StatusCode LinuxErrorToNTStatus(int LinuxError);
    static int NTStatusToLinuxError(ktl::StatusCode Status);
    static std::uint32_t LinuxErrorToWinError(int error);
};

class WinError {

  public:
    static std::uint32_t NTStatusToWinError(ktl::StatusCode Status);
};
