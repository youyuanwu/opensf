module;

#include <winerror.h>
#include <HandleValues.h>

export module opensf.win32.errors;

export namespace opensf::win32
{
    inline constexpr auto Success = ERROR_SUCCESS;
    inline constexpr auto Ok = S_OK;
    inline constexpr auto AccessDenied = ERROR_ACCESS_DENIED;
    inline constexpr auto AlreadyAssigned = ERROR_ALREADY_ASSIGNED;
    inline constexpr auto AlreadyExists = ERROR_ALREADY_EXISTS;
    inline constexpr auto ArithmeticOverflow = ERROR_ARITHMETIC_OVERFLOW;
    inline constexpr auto AssertionFailure = ERROR_ASSERTION_FAILURE;
    inline constexpr auto BadNetName = ERROR_BAD_NET_NAME;
    inline constexpr auto BadNetPath = ERROR_BAD_NETPATH;
    inline constexpr auto BadPathname = ERROR_BAD_PATHNAME;
    inline constexpr auto BufferOverflow = ERROR_BUFFER_OVERFLOW;
    inline constexpr auto Busy = ERROR_BUSY;
    inline constexpr auto ClusterIncompatibleVersions = ERROR_CLUSTER_INCOMPATIBLE_VERSIONS;
    inline constexpr auto ControlCExit = ERROR_CONTROL_C_EXIT;
    inline constexpr auto Directory = ERROR_DIRECTORY;
    inline constexpr auto DirNotEmpty = ERROR_DIR_NOT_EMPTY;
    inline constexpr auto DiskFull = ERROR_DISK_FULL;
    inline constexpr auto FileNotFound = ERROR_FILE_NOT_FOUND;
    inline constexpr auto FileTooLarge = ERROR_FILE_TOO_LARGE;
    inline constexpr auto FilenameExcedRange = ERROR_FILENAME_EXCED_RANGE;
    inline constexpr auto GenFailure = ERROR_GEN_FAILURE;
    inline constexpr auto InsufficientBuffer = ERROR_INSUFFICIENT_BUFFER;
    inline constexpr auto InternalError = ERROR_INTERNAL_ERROR;
    inline constexpr auto InvalidHandle = ERROR_INVALID_HANDLE;
    inline constexpr auto InvalidName = ERROR_INVALID_NAME;
    inline constexpr auto InvalidParameter = ERROR_INVALID_PARAMETER;
    inline constexpr auto IoDevice = ERROR_IO_DEVICE;
    inline constexpr auto IoPending = ERROR_IO_PENDING;
    inline constexpr auto MoreData = ERROR_MORE_DATA;
    inline constexpr auto NegativeSeek = ERROR_NEGATIVE_SEEK;
    inline constexpr auto NetNameDeleted = ERROR_NETNAME_DELETED;
    inline constexpr auto NoAccess = ERROR_NOACCESS;
    inline constexpr auto NoMoreFiles = ERROR_NO_MORE_FILES;
    inline constexpr auto NoUnicodeTranslation = ERROR_NO_UNICODE_TRANSLATION;
    inline constexpr auto NotEnoughMemory = ERROR_NOT_ENOUGH_MEMORY;
    inline constexpr auto NotFound = ERROR_NOT_FOUND;
    inline constexpr auto OpenFailed = ERROR_OPEN_FAILED;
    inline constexpr auto OperationAborted = ERROR_OPERATION_ABORTED;
    inline constexpr auto OutOfMemory = ERROR_OUTOFMEMORY;
    inline constexpr auto PathNotFound = ERROR_PATH_NOT_FOUND;
    inline constexpr auto ProcessAborted = ERROR_PROCESS_ABORTED;
    inline constexpr auto ReadFault = ERROR_READ_FAULT;
    inline constexpr auto Retry = ERROR_RETRY;
    inline constexpr auto RevisionMismatch = ERROR_REVISION_MISMATCH;
    inline constexpr auto SharingViolation = ERROR_SHARING_VIOLATION;
    inline constexpr auto Timeout = ERROR_TIMEOUT;
    inline constexpr auto UnhandledException = ERROR_UNHANDLED_EXCEPTION;
    inline constexpr auto WriteFault = ERROR_WRITE_FAULT;
    inline constexpr auto AddressFamilyNotSupported = WSAEAFNOSUPPORT;
    inline constexpr auto ConnectionAborted = WSAECONNABORTED;
    inline constexpr auto SocketFault = WSAEFAULT;
    inline constexpr auto SocketInterrupted = WSAEINTR;
    inline constexpr auto SocketInvalidArgument = WSAEINVAL;
    inline constexpr auto Infinite = INFINITE;
    inline constexpr auto NtFacilityBit = FACILITY_NT_BIT;
    inline constexpr auto FalseResult = S_FALSE;
    inline constexpr auto Unexpected = E_UNEXPECTED;
    inline constexpr auto Pending = E_PENDING;
    inline constexpr auto InvalidFunction = STG_E_INVALIDFUNCTION;

    constexpr HRESULT FromWin32(HRESULT value) { return HRESULT_FROM_WIN32(value); }
    constexpr HRESULT FromNt(HRESULT value) { return HRESULT_FROM_NT(value); }
}
