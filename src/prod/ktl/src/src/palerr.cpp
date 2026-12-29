#include <cerrno>
#include <ktl.h>
#include <ktrace.h>
#include <palerr.h>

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
    std::uint32_t winerror = ERROR_GEN_FAILURE;

    switch(error)
    {
        case ETXTBSY:
        case EROFS:
        case EPERM:
        case EACCES:
        {
            winerror = ERROR_ACCESS_DENIED;
            break;
        }

        case EEXIST:
        {
            winerror = ERROR_ALREADY_EXISTS;
            break;
        }

        case EFAULT:
        {
            winerror = ERROR_BAD_PATHNAME;
            break;
        }

        case EISDIR:
        {
            winerror = ERROR_ACCESS_DENIED;
            break;
        }

        case ENFILE:
        case EMFILE:
        {
            winerror = ERROR_NO_SYSTEM_RESOURCES;
            break;
        }

        case ENAMETOOLONG:
        {
            winerror = ERROR_FILENAME_EXCED_RANGE;
            break;
        }

        case ENXIO:
        case ENOENT:
        {
            winerror = ERROR_FILE_NOT_FOUND;
            break;
        }

        case ENOMEM:
        case ENOSPC:
        {
            winerror = ERROR_NO_SYSTEM_RESOURCES;
            break;
        }

        case ENOTDIR:
        {
            winerror = ERROR_DIRECTORY;
            break;
        }

        case EPIPE:
        case ECONNRESET:
        {
            winerror = ERROR_BROKEN_PIPE;
            break;
        }

        case EBADF:
        {
            winerror = ERROR_INVALID_HANDLE;
            break;
        }

        case ESTALE:
        {
            winerror = ERROR_ABANDONED_WAIT_0;
            break;
        }

        case EINVAL:
        {
            winerror = ERROR_INVALID_PARAMETER;
            break;
        }

        case ETIMEDOUT:
        {
            winerror = ERROR_TIMEOUT;
            break;
        }

        case EIO:
        {
            winerror = ERROR_IO_DEVICE;
            break;
        }

        case EAGAIN:
        {
            winerror = ERROR_INTERNAL_ERROR;
            break;
        }

        case ESPIPE:
        {
            winerror = ERROR_SEEK;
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
    std::uint32_t winerror = ERROR_GEN_FAILURE;

    switch (Status)
    {
        case ktl::status::success:
        {
            winerror = NO_ERROR;
            break;
        }

        case ktl::status::timeout:
        {
            winerror = ERROR_TIMEOUT;
            break;
        }

        case ktl::status::unsuccessful:
        {
            winerror = ERROR_GEN_FAILURE;
            break;
        }

        case ktl::status::no_memory:
        {
            winerror = ERROR_NOT_ENOUGH_MEMORY;
            break;
        }

        case ktl::status::insufficient_resources:
        {
            winerror = ERROR_NO_SYSTEM_RESOURCES;
            break;
        }

        case ktl::status::invalid_device_request:
        {
            winerror = ERROR_INVALID_FUNCTION;
            break;
        }

        case ktl::status::invalid_parameter:
        {
            winerror = ERROR_INVALID_PARAMETER;
            break;
        }

        case ktl::status::cancelled:
        {
            winerror = ERROR_OPERATION_ABORTED;
            break;
        }

        case ktl::status::resource_in_use:
        {
            winerror = ERROR_INTERNAL_ERROR;
            break;
        }

        case ktl::status::invalid_handle:
        {
            winerror = ERROR_INVALID_HANDLE;
            break;
        }

        case ktl::status::file_closed:
        {
            winerror = ERROR_ABANDONED_WAIT_0;
            break;
        }

        case ktl::status::open_failed:
        {
            winerror = ERROR_NET_OPEN_FAILED;
            break;
        }

        case ktl::status::encountered_write_in_progress:
        {
            winerror = ERROR_BUSY;
            break;
        }

        case ktl::status::access_denied:
        {
            winerror = ERROR_ACCESS_DENIED ;
            break;
        }

        case ktl::status::object_name_not_found:
        {
            winerror = ERROR_FILE_NOT_FOUND;
            break;
        }

        case ktl::status::not_found:
        {
            winerror = ERROR_NOT_FOUND;
            break;
        }

        default:
        {
            KAssert(false);
        }
    }
    return winerror;
}
