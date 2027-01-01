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
    // Windows error numbers are neither errno nor KTL status codes.
    enum : std::uint32_t
    {
        invalid_function = 1,
        file_not_found = 2,
        path_not_found = 3,
        too_many_open_files = 4,
        access_denied = 5,
        invalid_handle = 6,
        not_enough_memory = 8,
        out_of_memory = 14,
        write_protect = 19,
        crc = 23,
        seek = 25,
        write_fault = 29,
        read_fault = 30,
        gen_failure = 31,
        sharing_violation = 32,
        lock_violation = 33,
        handle_eof = 38,
        handle_disk_full = 39,
        not_supported = 50,
        file_exists = 80,
        already_assigned = 85,
        invalid_parameter = 87,
        broken_pipe = 109,
        open_failed = 110,
        disk_full = 112,
        invalid_name = 123,
        dir_not_empty = 145,
        bad_pathname = 161,
        busy = 170,
        already_exists = 183,
        filename_exced_range = 206,
        file_too_large = 223,
        directory = 267,
        net_open_failed = 570,
        abandoned_wait_0 = 735,
        operation_aborted = 995,
        no_unicode_translation = 1113,
        io_device = 1117,
        not_found = 1168,
        disk_quota_exceeded = 1295,
        internal_error = 1359,
        no_system_resources = 1450,
        timeout = 1460,
        not_enough_quota = 1816,
    };

    static std::uint32_t NTStatusToWinError(ktl::StatusCode Status);
};
