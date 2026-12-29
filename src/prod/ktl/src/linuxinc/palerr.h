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
    // SF error numbers published by KXM. These are neither errno nor KTL status codes.
    enum : std::uint32_t
    {
        invalid_function = 1,
        file_not_found = 2,
        access_denied = 5,
        invalid_handle = 6,
        not_enough_memory = 8,
        seek = 25,
        gen_failure = 31,
        not_supported = 50,
        already_assigned = 85,
        invalid_parameter = 87,
        broken_pipe = 109,
        bad_pathname = 161,
        busy = 170,
        already_exists = 183,
        filename_exced_range = 206,
        directory = 267,
        net_open_failed = 570,
        abandoned_wait_0 = 735,
        operation_aborted = 995,
        io_device = 1117,
        not_found = 1168,
        internal_error = 1359,
        no_system_resources = 1450,
        timeout = 1460,
    };

    static std::uint32_t NTStatusToWinError(ktl::StatusCode Status);
};
