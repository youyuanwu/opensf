#include <cerrno>
#include <ktl.h>
#include <ktrace.h>
#include <palerr.h>

import std;

ktl::StatusCode LinuxError::LinuxErrorToNTStatus(int LinuxError)
{
    ktl::StatusCode status = ktl::status::internal_error;

    switch(LinuxError)
    {
        case ETXTBSY:
        case EROFS:
        case EPERM:
        case EACCES:
        {
            status = ktl::status::access_denied;
            break;
        }

        case EDQUOT:
        {
            status = ktl::status::quota_exceeded;
            break;
        }

        case EEXIST:
        {
            status = ktl::status::object_name_collision;
            break;
        }

        case EFAULT:
        {
            status = ktl::status::object_path_invalid;
            break;
        }

        case EISDIR:
        {
            status = ktl::status::file_is_a_directory;
            break;
        }

        case ELOOP:
        {
            status = ktl::status::reparse_point_not_resolved;
            break;
        }

        case ENFILE:
        case EMFILE:
        {
            status = ktl::status::insufficient_resources;
            break;
        }

        case ENAMETOOLONG:
        {
            status = ktl::status::object_path_syntax_bad;
            break;
        }

        case ENXIO:
        case ENOENT:
        {
            status = ktl::status::object_name_not_found;
            break;
        }

        case ENOSPC:
        {
            status = ktl::status::disk_full;
            break;
        }

        case ENOMEM:
        {
            status = ktl::status::insufficient_resources;
            break;
        }

        case ENOTEMPTY:
            return ktl::status::directory_not_empty;

        case ENOTDIR:
        {
            status = ktl::status::not_a_directory;
            break;
        }

        case ECONNREFUSED:
        {
            status = ktl::status::pipe_disconnected;
            break;
        }

        case EPIPE:
        case ECONNRESET:
        {
            status = ktl::status::pipe_broken;
            break;
        }

        case EBADF:
        {
            status = ktl::status::invalid_handle;
            break;
        }

        case EINVAL:
        {
            status = ktl::status::invalid_parameter;
            break;
        }

        case EIO:
        {
            status = ktl::status::unexpected_io_error;
            break;
        }

        case ESPIPE:
        {
            status = ktl::status::nonexistent_sector;
            break;
        }

        case  EILSEQ:
        {
            status = ktl::status::request_out_of_sequence;
            break;
        }

        default:
        {
            KTraceFailedAsyncRequest(status, NULL, LinuxError, 0);
        }
    }

    return status;
}

int LinuxError::NTStatusToLinuxError(ktl::StatusCode Status)
{
    int linuxerr = EIO;

    switch(Status)
    {
        case ktl::status::file_closed:
        {
            linuxerr = ESTALE;
            break;
        }

        case ktl::status::timeout:
        {
            linuxerr = ETIMEDOUT;
            break;
        }

        case ktl::status::invalid_parameter:
        {
            linuxerr = EINVAL;
            break;
        }

        case ktl::status::invalid_handle:
        {
            linuxerr = EBADF;
            break;
        }

        case ktl::status::no_memory:
        case ktl::status::insufficient_resources:
        {
            linuxerr = ENOMEM;
            break;
        }

        case ktl::status::resource_in_use:
        {
            linuxerr = EAGAIN;
            break;
        }

        case ktl::status::open_failed:
        {
            linuxerr = ENOENT;
            break;
        }

        case ktl::status::invalid_device_request:
        {
            linuxerr = EIO;
            break;
        }

        case ktl::status::encountered_write_in_progress:
        {
            linuxerr = EBUSY;
            break;
        }

        case ktl::status::not_found:
        {
            linuxerr = ENXIO;
            break;
        }

        default:
        {
            KAssert(false);
            break;
        }
    }
    return linuxerr;
}

std::uint32_t LinuxError::LinuxErrorToWinError(int error)
{
    std::uint32_t winerror = WinError::gen_failure;

    switch(error)
    {
        case ETXTBSY:
        case EROFS:
        case EPERM:
        case EACCES:
        {
            winerror = WinError::access_denied;
            break;
        }

        case EEXIST:
        {
            winerror = WinError::already_exists;
            break;
        }

        case EFAULT:
        {
            winerror = WinError::bad_pathname;
            break;
        }

        case EISDIR:
        {
            winerror = WinError::access_denied;
            break;
        }

        case ENFILE:
        case EMFILE:
        {
            winerror = WinError::no_system_resources;
            break;
        }

        case ENAMETOOLONG:
        {
            winerror = WinError::filename_exced_range;
            break;
        }

        case ENXIO:
        case ENOENT:
        {
            winerror = WinError::file_not_found;
            break;
        }

        case ENOMEM:
        case ENOSPC:
        {
            winerror = WinError::no_system_resources;
            break;
        }

        case ENOTDIR:
        {
            winerror = WinError::directory;
            break;
        }

        case EPIPE:
        case ECONNRESET:
        {
            winerror = WinError::broken_pipe;
            break;
        }

        case EBADF:
        {
            winerror = WinError::invalid_handle;
            break;
        }

        case ESTALE:
        {
            winerror = WinError::abandoned_wait_0;
            break;
        }

        case EINVAL:
        {
            winerror = WinError::invalid_parameter;
            break;
        }

        case ETIMEDOUT:
        {
            winerror = WinError::timeout;
            break;
        }

        case EIO:
        {
            winerror = WinError::io_device;
            break;
        }

        case EAGAIN:
        {
            winerror = WinError::internal_error;
            break;
        }

        case ESPIPE:
        {
            winerror = WinError::seek;
        }

        default:
        {
            KAssert(false);
        }
    }
    return winerror;
}

std::uint32_t WinError::NTStatusToWinError(ktl::StatusCode Status)
{
    std::uint32_t winerror = WinError::gen_failure;

    switch (Status)
    {
        case ktl::status::success:
        {
            winerror = 0;
            break;
        }

        case ktl::status::timeout:
        {
            winerror = WinError::timeout;
            break;
        }

        case ktl::status::unsuccessful:
        {
            winerror = WinError::gen_failure;
            break;
        }

        case ktl::status::no_memory:
        {
            winerror = WinError::not_enough_memory;
            break;
        }

        case ktl::status::insufficient_resources:
        {
            winerror = WinError::no_system_resources;
            break;
        }

        case ktl::status::invalid_device_request:
        {
            winerror = WinError::invalid_function;
            break;
        }

        case ktl::status::invalid_parameter:
        {
            winerror = WinError::invalid_parameter;
            break;
        }

        case ktl::status::cancelled:
        {
            winerror = WinError::operation_aborted;
            break;
        }

        case ktl::status::resource_in_use:
        {
            winerror = WinError::internal_error;
            break;
        }

        case ktl::status::invalid_handle:
        {
            winerror = WinError::invalid_handle;
            break;
        }

        case ktl::status::file_closed:
        {
            winerror = WinError::abandoned_wait_0;
            break;
        }

        case ktl::status::open_failed:
        {
            winerror = WinError::net_open_failed;
            break;
        }

        case ktl::status::encountered_write_in_progress:
        {
            winerror = WinError::busy;
            break;
        }

        case ktl::status::access_denied:
        {
            winerror = WinError::access_denied ;
            break;
        }

        case ktl::status::object_name_not_found:
        {
            winerror = WinError::file_not_found;
            break;
        }

        case ktl::status::not_found:
        {
            winerror = WinError::not_found;
            break;
        }

        default:
        {
            KAssert(false);
        }
    }
    return winerror;
}
