#include <unistd.h>
#include <uuid/uuid.h>
#include <time.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <malloc.h>
#include <errno.h>
#include <wchar.h>
#include <stdarg.h>
#include <string.h>
#include <execinfo.h>
#include <cxxabi.h>
#include <KXMApi.h>
#include <Unknwn.h>
#include <palio.h>
#include "ktlpal.h"
#include "palhandle.h"
#include <aio.h>
#include "ktl.h"
#include <kinternal.h>

#if defined(__ELF__)
// Standalone KTL supplies weak definitions for these operations.
#pragma weak ExitProcess
#pragma weak EventUnregister
#pragma weak InterlockedAdd64
#pragma weak InterlockedCompareExchange16
#endif




//
// Default trace level
// TODO: Add api to enable this dynamically
//
ULONG Microsoft_Windows_KTLEnableBits[1] = { 0x1a8 }; 

#define FAIL_UNIMPLEMENTED(funcname) KInvariant(FALSE)

#define WINBASEAPI extern "C"

#if !__has_builtin(__int2c)
#ifdef __aarch64__
WINBASEAPI
VOID
WINAPI __int2c(VOID)
{
    __builtin_debugtrap();
}
#else
WINBASEAPI
VOID
WINAPI __int2c(VOID)
{
    __asm__ __volatile__("int $0x2c");
}
#endif
#endif

using namespace std;

static const ULONG  _g_KPalTag = 'laPK';

static void ReleaseKxmHandle();

//* Per PAL Thread state
class KPalThreadInfo
{
public:
    HANDLE _kxmHandle = INVALID_HANDLE_VALUE;
    HANDLE _kxmIocpHandle = INVALID_HANDLE_VALUE;
    inline static thread_local KPalThreadInfo* current = nullptr;

    ~KPalThreadInfo()
    {
        if (_kxmHandle != INVALID_HANDLE_VALUE)
        {
            if (_kxmIocpHandle != INVALID_HANDLE_VALUE)
            {
                KXMUnregisterCompletionThread(_kxmHandle, _kxmIocpHandle);
            }
            ReleaseKxmHandle();
        }
        current = nullptr;
    }
};
static thread_local DWORD tls_Win32LastError = 0;

void KtlAttachThread()
{
    thread_local KPalThreadInfo info;
    KPalThreadInfo::current = &info;
}

IHandleObject::IHandleObject() {}

IHandleObject::~IHandleObject()
{
    if (_kxmHandle != INVALID_HANDLE_VALUE)
    {
        ReleaseKxmHandle();
    }
}

//* KxmHandle sharing support
static HANDLE           _g_KxmHandle = INVALID_HANDLE_VALUE;
static long             _g_KxmHandleRefCount = 0;
static KSpinLock        _g_KxmHandleLock;

HANDLE AcquireKxmHandle()
{
    K_LOCK_BLOCK(_g_KxmHandleLock)
    {
        if (_g_KxmHandle == INVALID_HANDLE_VALUE)
        {
            KInvariant(_g_KxmHandleRefCount == 0);

            _g_KxmHandle = KXMOpenDev();
            KInvariant(_g_KxmHandle != INVALID_HANDLE_VALUE);
        }

        _g_KxmHandleRefCount++;
    }

    return _g_KxmHandle;
}

void ReleaseKxmHandle()
{
    // May have to close the KxmHandle
    HANDLE      kxmHandle = INVALID_HANDLE_VALUE;
    NTSTATUS status;

    K_LOCK_BLOCK(_g_KxmHandleLock)
    {
        _g_KxmHandleRefCount--;
        if (_g_KxmHandleRefCount == 0)
        {
            kxmHandle = _g_KxmHandle;
            _g_KxmHandle = INVALID_HANDLE_VALUE;
        }
    }

    if (kxmHandle != INVALID_HANDLE_VALUE)
    {
        status = KXMCloseDev(kxmHandle);
        KInvariant(status == STATUS_SUCCESS);
    }
}

// Event APIs
ULONG EVNTAPI EventRegister(
        IN LPCGUID ProviderId,
        PENABLECALLBACK EnableCallback,
        PVOID CallbackContext,
        OUT PREGHANDLE RegHandle
)
{
    return 0;
}

ULONG
EventUnregister(
        _In_ REGHANDLE RegHandle
)
{
    return 0;
}

VOID EventDataDescCreate(
        PEVENT_DATA_DESCRIPTOR EventDataDescriptor,
        VOID const* DataPtr,
        ULONG DataSize
)
{
    return;
}

ULONG EVNTAPI EventWrite(
        _In_ REGHANDLE RegHandle,
        _In_ PCEVENT_DESCRIPTOR EventDescriptor,
        _In_ ULONG UserDataCount,
        _In_reads_opt_(UserDataCount) PEVENT_DATA_DESCRIPTOR UserData
)
{
    return 0;
}

NTSTATUS
NTAPI
NtQuerySystemInformation(
    _In_ SYSTEM_INFORMATION_CLASS SystemInformationClass,
    _Out_ PVOID SystemInformation,
    _In_ ULONG SystemInformationLength,
    _Out_ PULONG ReturnLength
)
{
    FAIL_UNIMPLEMENTED(__func__);
    return NTSTATUS();
}

//------------------------------------------------------------------------------

BOOL 
WINAPI 
CloseHandle(IN OUT HANDLE hObject)
{
    IHandleObject::SPtr closingObj = Ktl::Move(ResolveHandle<IHandleObject>(hObject));
    BOOL result = closingObj->Close();
    closingObj->Release(); // Backs out HANDLE ref count when HANDLE object was created
    return result;
}

VOID 
WINAPI 
SetLastError(IN DWORD dwErrCode)
{
    tls_Win32LastError = dwErrCode;
}

VOID WINAPI ExitProcess(
  _In_ UINT uExitCode
)
{
    exit(uExitCode);
}

ULONG
DbgPrintEx (
    _In_ ULONG ComponentId,
    _In_ ULONG Level,
    _In_ PCSTR Format,
         ...)
{
#if DEBUGOUT_TO_CONSOLE
    //
    // TODO: Figure out the right place to send all of this output. Is
    //       it a separate file ? syslog ?  stderr ? Remove this when
    //       tracing is working ?
    //
    va_list args;
    va_start(args, Format);
    
    vprintf(Format, args);
    va_end(args);
#endif
    return 0;
}

EXTERN_GUID(IID_IUnknown, 0x00000000, 0x0000, 0x0000, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46);

// declared in pal_missing.h
extern "C"
BOOL EventEnabled(
  _In_ REGHANDLE RegHandle,
  _In_ PCEVENT_DESCRIPTOR EventDescriptor
)
{
    return TRUE;
}

errno_t memcpy_s(void *dest, size_t destsz, const void *src, size_t count)
{
    // Following the spec: http://en.cppreference.com/w/c/string/byte/memcpy we must check for the following errors:
    // - dest or src is a null pointer
    // - destsz or count is greater than RSIZE_MAX (below we don't explictly check for this because no overflows should be possible as no indexing is performed)
    // - count is greater than destsz (buffer overflow would occur)
    // - the source and the destination objects overlap

    if (dest == NULL || src == NULL)
    {
        return EFAULT;
    }

    if (destsz < 0 || count < 0)
    {
        return EINVAL;
    }

    if (count > destsz)
    {
        return ERANGE;
    }

    // In the PAL implementation, an assert is used below
    // IMO (dadmello) the bounds check needs to be present in all compiled versions
    // And thus instead of aborting we simply return an appropriate error
    UINT_PTR x = (UINT_PTR)dest, y = (UINT_PTR)src;
    if ((y + count) > x && (x + count) > y)
    {
        return EINVAL;
    }

    KMemCpySafe(dest, destsz, src, count);

    return 0;
}

HANDLE WINAPI TlsGetKxmHandle()
{
    auto info = KPalThreadInfo::current;
    if (!info) {
        return nullptr;
    }

    if (info->_kxmHandle == INVALID_HANDLE_VALUE) {
        info->_kxmHandle = AcquireKxmHandle();
    }

    return info->_kxmHandle;
}


//** WIN32: IO Completion Port API (Partial)
class IocpHandle : public IHandleObject
{
    K_RUNTIME_TYPED(IocpHandle);
    K_FORCE_SHARED(IocpHandle);

public:
    HANDLE      _kxmIocpHandle = INVALID_HANDLE_VALUE;

    static IocpHandle::SPtr Create()
    {
        return _new(_g_KPalTag, KtlSystemCoreImp::TryGetDefaultKtlSystemCore()->PagedAllocator()) IocpHandle();
    }

    BOOL Close() override
    {
        bool result;
        if (_kxmIocpHandle != INVALID_HANDLE_VALUE)
        {
            result = KXMCloseIoCompletionPort(_kxmHandle, _kxmIocpHandle);
            KInvariant(result == true);
            _kxmIocpHandle = INVALID_HANDLE_VALUE;
        }
        return TRUE;
    }
};

IocpHandle::IocpHandle() {}
IocpHandle::~IocpHandle()
{
    KInvariant(_kxmIocpHandle == INVALID_HANDLE_VALUE);         // Not CLOSED
}

HANDLE WINAPI CreateIoCompletionPort(
    _In_     HANDLE      FileHandle,
    _In_opt_ HANDLE      ExistingCompletionPort,
    _In_     ULONG_PTR   CompletionKey,
    _In_     DWORD       NumberOfConcurrentThreads)
{
    HANDLE hdl;
    IocpHandle::SPtr iocpObj = IocpHandle::Create();

    if (iocpObj == nullptr)
    {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return INVALID_HANDLE_VALUE;
    }

    iocpObj->_kxmHandle = AcquireKxmHandle();
    KInvariant(iocpObj->_kxmHandle != INVALID_HANDLE_VALUE);

    if (ExistingCompletionPort != NULL)
    {
        ExistingCompletionPort = ResolveHandle<IocpHandle>(ExistingCompletionPort)->_kxmIocpHandle;
    }

    hdl = FileHandle == INVALID_HANDLE_VALUE ? INVALID_HANDLE_VALUE : ((NtFileHandle *)FileHandle)->GetKXMFileDescriptor();

    iocpObj->_kxmIocpHandle = KXMCreateIoCompletionPort(iocpObj->_kxmHandle,
                                                        hdl,
                                                        ExistingCompletionPort,
                                                        CompletionKey,
                                                        NumberOfConcurrentThreads);
    if (iocpObj->_kxmIocpHandle == INVALID_HANDLE_VALUE)
    {
        return INVALID_HANDLE_VALUE;
    }

    return (HANDLE)iocpObj.Detach();               // See CloseHandle() - Returned HANDLE has ref count held for it
}

BOOL WINAPI GetQueuedCompletionStatus(
    _In_  HANDLE       CompletionPort,
    _Out_ LPDWORD      lpNumberOfBytes,
    _Out_ PULONG_PTR   lpCompletionKey,
    _Out_ LPOVERLAPPED *lpOverlapped,
    _In_  DWORD        dwMilliseconds)
{
    IocpHandle::SPtr iocpObj = Ktl::Move(ResolveHandle<IocpHandle>(CompletionPort));

    KPalThreadInfo&     thisThreadInfo = *KPalThreadInfo::current;
    if (thisThreadInfo._kxmHandle == INVALID_HANDLE_VALUE)
    {
        // Thread has never registered with Kxm
        thisThreadInfo._kxmHandle = AcquireKxmHandle();
        KInvariant(iocpObj->_kxmHandle != INVALID_HANDLE_VALUE);

        if(thisThreadInfo._kxmIocpHandle == INVALID_HANDLE_VALUE)
        {
            if(KXMRegisterCompletionThread(thisThreadInfo._kxmHandle, iocpObj->_kxmIocpHandle) == false)
            {
                return FALSE;
            }

            //Store iocpHandle, used while unregistering thread.
            thisThreadInfo._kxmIocpHandle = iocpObj->_kxmIocpHandle;
        }
    }

    return KXMGetQueuedCompletionStatus(thisThreadInfo._kxmHandle,
                                        iocpObj->_kxmIocpHandle,
                                        lpNumberOfBytes,
                                        lpCompletionKey,
                                        lpOverlapped,
                                        dwMilliseconds);
}

BOOL WINAPI PostQueuedCompletionStatus(
    _In_     HANDLE       CompletionPort,
    _In_     DWORD        dwNumberOfBytesTransferred,
    _In_     ULONG_PTR    dwCompletionKey,
    _In_opt_ LPOVERLAPPED lpOverlapped)
{
    IocpHandle::SPtr iocpObj = Ktl::Move(ResolveHandle<IocpHandle>(CompletionPort));
    KInvariant(_g_KxmHandle != INVALID_HANDLE_VALUE);

    return KXMPostQueuedCompletionStatus(_g_KxmHandle,
                                         iocpObj->_kxmIocpHandle,
                                         dwNumberOfBytesTransferred,
                                         dwCompletionKey,
                                         lpOverlapped);
}

DWORD
GetLastError(VOID)
{
    return tls_Win32LastError;
}

VOID
DebugBreak(
       VOID)
{
    return;
}

HANDLE GetCurrentProcess()
{
    return (HANDLE)getpid();
}

RPCRTAPI
_Must_inspect_result_
RPC_STATUS
RPC_ENTRY
UuidCreate (
    OUT ::GUID __RPC_FAR * Uuid
    )
{
    uuid_generate((unsigned char *)Uuid);
    return RPC_S_OK;
}

NTSTATUS NtQueryVolumeInformationFile(
  _In_  HANDLE               FileHandle,
  _Out_ PIO_STATUS_BLOCK     IoStatusBlock,
  _Out_ PVOID                FsInformation,
  _In_  ULONG                Length,
  _In_  FS_INFORMATION_CLASS FsInformationClass
)
{
    FAIL_UNIMPLEMENTED(__func__);
}

NTSTATUS WINAPI NtOpenDirectoryObject(
  _Out_ PHANDLE            DirectoryHandle,
  _In_  ACCESS_MASK        DesiredAccess,
  _In_  POBJECT_ATTRIBUTES ObjectAttributes
)
{
    FAIL_UNIMPLEMENTED(__func__);
}

NTSTATUS WINAPI NtOpenSymbolicLinkObject(
  _Out_ PHANDLE            LinkHandle,
  _In_  ACCESS_MASK        DesiredAccess,
  _In_  POBJECT_ATTRIBUTES ObjectAttributes
)
{
    FAIL_UNIMPLEMENTED(__func__);
}

NTSTATUS WINAPI NtQuerySymbolicLinkObject(
  _In_      HANDLE          LinkHandle,
  _Inout_   PUNICODE_STRING LinkTarget,
  _Out_opt_ PULONG          ReturnedLength
)
{
    FAIL_UNIMPLEMENTED(__func__);
}

NTSTATUS WINAPI NtQueryDirectoryObject(
  _In_      HANDLE  DirectoryHandle,
  _Out_opt_ PVOID   Buffer,
  _In_      ULONG   Length,
  _In_      BOOLEAN ReturnSingleEntry,
  _In_      BOOLEAN RestartScan,
  _Inout_   PULONG  Context,
  _Out_opt_ PULONG  ReturnLength
)
{
    FAIL_UNIMPLEMENTED(__func__);
}

ULONG RtlRandomEx(
  _Inout_ PULONG Seed
)
{
    std::srand(*Seed);
    *Seed = std::rand() % MAXLONG;
    return *Seed;
}

BOOL WINAPI VirtualProtect(
  _In_  LPVOID lpAddress,
  _In_  SIZE_T dwSize,
  _In_  DWORD  flNewProtect,
  _Out_ PDWORD lpflOldProtect
)
{
    int prot = 0;
    switch(flNewProtect) {
      case PAGE_EXECUTE: {
        prot = PROT_EXEC;
      } break;
      case PAGE_EXECUTE_READ: {
        prot = PROT_EXEC | PROT_READ;
      } break;
      case PAGE_EXECUTE_READWRITE: {
        prot = PROT_EXEC | PROT_READ | PROT_WRITE;
      } break;
      case PAGE_NOACCESS: {
        prot = PROT_NONE;
      } break;
      case PAGE_READONLY: {
        prot = PROT_READ;
      } break;
      case PAGE_READWRITE: {
        prot = PROT_READ | PROT_WRITE;
      } break;
      default:
        ASSERT(false);
        break;
    }
    int ret = mprotect(lpAddress, dwSize, prot);
    return ret == 0;
}

BOOL
SymInitialize(
        _In_ HANDLE hProcess,
        _In_opt_ PCSTR UserSearchPath,
        _In_ BOOL fInvadeProcess
)
{
    // assume the symbol is within the executable
    ASSERT(UserSearchPath == 0);
    return TRUE;
}

USHORT WINAPI CaptureStackBackTrace(
        _In_      ULONG  FramesToSkip,
        _In_      ULONG  FramesToCapture,
        _Out_     PVOID  *BackTrace,
        _Out_opt_ PULONG BackTraceHash
)
{
    int captured = backtrace(BackTrace, FramesToCapture);
    ASSERT(captured > FramesToSkip);

    if (FramesToSkip)
    {
        for (int i = FramesToSkip; i < captured; i++)
            BackTrace[i - FramesToSkip] = BackTrace[i];
    }
    return captured - FramesToSkip;
}

BOOL
SymFromAddr(
    __in HANDLE hProcess,
    __in DWORD64 Address,
    __out_opt PDWORD64 Displacement,
    __inout PSYMBOL_INFO Symbol
)
{
    BOOL found = FALSE;
    void * addrs[1] = { (void*)Address };
    char** symbols = backtrace_symbols(addrs, 1);
    Symbol->Name[0] = 0;
    if (symbols && symbols[0])
    {
        strncpy(Symbol->Name, symbols[0], Symbol->MaxNameLen);
        found = TRUE;
    }
    return found;
}

BOOL WINAPI SymGetLineFromAddr64(
    _In_  HANDLE           hProcess,
    _In_  DWORD64          dwAddr,
    _Out_ PDWORD           pdwDisplacement,
    _Out_ PIMAGEHLP_LINE64 Line
)
{
    Line->FileName = 0;
    Line->LineNumber = 0;
    return TRUE;
}

ULONG RtlNtStatusToDosError( __in  NTSTATUS Status )
{
    return (ULONG) Status;
}

int _wcsicmp(const WCHAR *s1, const WCHAR*s2)
{
    return wcscasecmp(s1, s2);
}

SHORT
InterlockedCompareExchange16 (
    __inout SHORT volatile *Destination,
    __in SHORT ExChange,
    __in SHORT Comperand
    )
{
    return ktl::detail::compare_exchange(Destination, ExChange, Comperand);
}

LONGLONG
InterlockedAdd64 (
    LONGLONG volatile *lpAddend,
    LONGLONG addent
    )
{
    return std::atomic_ref(*lpAddend) += addent;
}


CHAR InterlockedExchange8(CHAR volatile *Target, CHAR Value)
{
    return ktl::detail::exchange(Target, Value);
}


#define MAXUSHORT   0xffff
#define MAX_USTRING ( sizeof(WCHAR) * (MAXUSHORT/sizeof(WCHAR)) )

VOID
KtlInitUnicodeString (
    __out PUNICODE_STRING DestinationString,
    __in_opt PCWSTR SourceString
)
{
    ULONG length;
    DestinationString->Buffer = (PWSTR)SourceString;
    if (ARGUMENT_PRESENT(SourceString)) {
        length = (ULONG)wcslen( SourceString ) * sizeof( WCHAR);

        KAssert(length < MAX_USTRING);

        if (length >= MAX_USTRING) {
            length = MAX_USTRING - sizeof(UNICODE_NULL);
        }

        DestinationString->Length = (USHORT)length;
        DestinationString->MaximumLength = (USHORT)(length + sizeof(UNICODE_NULL));

    } else {
        DestinationString->MaximumLength = 0;
        DestinationString->Length = 0;
    }
}
