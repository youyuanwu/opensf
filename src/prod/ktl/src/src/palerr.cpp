#include <cerrno>
#include <ktl.h>
#include <ktrace.h>
#include <palerr.h>

NTSTATUS LinuxError::LinuxErrorToNTStatus(int LinuxError)
{
    NTSTATUS status = STATUS_INTERNAL_ERROR;

    switch(LinuxError)
    {
        case ETXTBSY:
        case EROFS:
        case EPERM:
        case EACCES:
        {
            status = STATUS_ACCESS_DENIED;
            break;
        }

        case EDQUOT:
        {
            status = STATUS_QUOTA_EXCEEDED;
            break;
        }

        case EEXIST:
        {
            status = STATUS_OBJECT_NAME_COLLISION;
            break;
        }

        case EFAULT:
        {
            status = STATUS_OBJECT_PATH_INVALID;
            break;
        }

        case EISDIR:
        {
            status = STATUS_FILE_IS_A_DIRECTORY;
            break;
        }

        case ELOOP:
        {
            status = STATUS_REPARSE_POINT_NOT_RESOLVED;
            break;
        }

        case ENFILE:
        case EMFILE:
        {
            status = STATUS_INSUFFICIENT_RESOURCES;
            break;
        }

        case ENAMETOOLONG:
        {
            status = STATUS_OBJECT_PATH_SYNTAX_BAD;
            break;
        }

        case ENXIO:
        case ENOENT:
        {
            status = STATUS_OBJECT_NAME_NOT_FOUND;
            break;
        }

        case ENOSPC:
        {
            status = STATUS_DISK_FULL;
            break;
        }

        case ENOMEM:
        {
            status = STATUS_INSUFFICIENT_RESOURCES;
            break;
        }

        case ENOTEMPTY:
            return STATUS_DIRECTORY_NOT_EMPTY;

        case ENOTDIR:
        {
            status = STATUS_NOT_A_DIRECTORY;
            break;
        }

        case ECONNREFUSED:
        {
            status = STATUS_PIPE_DISCONNECTED;
            break;
        }

        case EPIPE:
        case ECONNRESET:
        {
            status = STATUS_PIPE_BROKEN;
            break;
        }

        case EBADF:
        {
            status = STATUS_INVALID_HANDLE;
            break;
        }

        case EINVAL:
        {
            status = STATUS_INVALID_PARAMETER;
            break;
        }

        case EIO:
        {
            status = STATUS_UNEXPECTED_IO_ERROR;
            break;
        }

        case ESPIPE:
        {
            status = STATUS_NONEXISTENT_SECTOR;
            break;
        }

        case  EILSEQ:
        {
            status = STATUS_REQUEST_OUT_OF_SEQUENCE;
            break;
        }

        default:
        {
            KTraceFailedAsyncRequest(status, NULL, LinuxError, 0);
        }
    }

    return status;
}

int LinuxError::NTStatusToLinuxError(NTSTATUS Status)
{
    int linuxerr = EIO;

    switch(Status)
    {
        case STATUS_FILE_CLOSED:
        {
            linuxerr = ESTALE;
            break;
        }

        case STATUS_TIMEOUT:
        {
            linuxerr = ETIMEDOUT;
            break;
        }

        case STATUS_INVALID_PARAMETER:
        {
            linuxerr = EINVAL;
            break;
        }

        case STATUS_INVALID_HANDLE:
        {
            linuxerr = EBADF;
            break;
        }

        case STATUS_NO_MEMORY:
        case STATUS_INSUFFICIENT_RESOURCES:
        {
            linuxerr = ENOMEM;
            break;
        }

        case STATUS_RESOURCE_IN_USE:
        {
            linuxerr = EAGAIN;
            break;
        }

        case STATUS_OPEN_FAILED:
        {
            linuxerr = ENOENT;
            break;
        }

        case STATUS_INVALID_DEVICE_REQUEST:
        {
            linuxerr = EIO;
            break;
        }

        case STATUS_ENCOUNTERED_WRITE_IN_PROGRESS:
        {
            linuxerr = EBUSY;
            break;
        }

        case STATUS_NOT_FOUND:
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

std::uint32_t WinError::NTStatusToWinError(NTSTATUS Status)
{
    std::uint32_t winerror = ERROR_GEN_FAILURE;

    switch (Status)
    {
        case STATUS_SUCCESS:
        {
            winerror = NO_ERROR;
            break;
        }

        case STATUS_TIMEOUT:
        {
            winerror = ERROR_TIMEOUT;
            break;
        }

        case STATUS_UNSUCCESSFUL:
        {
            winerror = ERROR_GEN_FAILURE;
            break;
        }

        case STATUS_NO_MEMORY:
        {
            winerror = ERROR_NOT_ENOUGH_MEMORY;
            break;
        }

        case STATUS_INSUFFICIENT_RESOURCES:
        {
            winerror = ERROR_NO_SYSTEM_RESOURCES;
            break;
        }

        case STATUS_INVALID_DEVICE_REQUEST:
        {
            winerror = ERROR_INVALID_FUNCTION;
            break;
        }

        case STATUS_INVALID_PARAMETER:
        {
            winerror = ERROR_INVALID_PARAMETER;
            break;
        }

        case STATUS_CANCELLED:
        {
            winerror = ERROR_OPERATION_ABORTED;
            break;
        }

        case STATUS_RESOURCE_IN_USE:
        {
            winerror = ERROR_INTERNAL_ERROR;
            break;
        }

        case STATUS_INVALID_HANDLE:
        {
            winerror = ERROR_INVALID_HANDLE;
            break;
        }

        case STATUS_FILE_CLOSED:
        {
            winerror = ERROR_ABANDONED_WAIT_0;
            break;
        }

        case STATUS_OPEN_FAILED:
        {
            winerror = ERROR_NET_OPEN_FAILED;
            break;
        }

        case STATUS_ENCOUNTERED_WRITE_IN_PROGRESS:
        {
            winerror = ERROR_BUSY;
            break;
        }

        case STATUS_ACCESS_DENIED:
        {
            winerror = ERROR_ACCESS_DENIED ;
            break;
        }

        case STATUS_OBJECT_NAME_NOT_FOUND:
        {
            winerror = ERROR_FILE_NOT_FOUND;
            break;
        }

        case STATUS_NOT_FOUND:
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
