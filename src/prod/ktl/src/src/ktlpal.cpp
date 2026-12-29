#include <KXMApi.h>
#include <Unknwn.h>
#include "ktl.h"
#include "palhandle.h"
#include <aio.h>
#include <kinternal.h>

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

BOOL 
WINAPI 
CloseHandle(IN OUT HANDLE hObject)
{
    IHandleObject::SPtr closingObj = std::move(ResolveHandle<IHandleObject>(hObject));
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

EXTERN_GUID(IID_IUnknown, 0x00000000, 0x0000, 0x0000, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46);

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
    if (ExistingCompletionPort)
    {
        auto port = ResolveHandle<IocpHandle>(ExistingCompletionPort);
        auto result = KXMCreateIoCompletionPort(port->_kxmHandle, FileHandle, port->_kxmIocpHandle,
                                                CompletionKey, NumberOfConcurrentThreads);
        return result && result != INVALID_HANDLE_VALUE ? ExistingCompletionPort : nullptr;
    }

    IocpHandle::SPtr iocpObj = IocpHandle::Create();

    if (iocpObj == nullptr)
    {
        SetLastError(ERROR_NOT_ENOUGH_MEMORY);
        return INVALID_HANDLE_VALUE;
    }

    iocpObj->_kxmHandle = AcquireKxmHandle();
    KInvariant(iocpObj->_kxmHandle != INVALID_HANDLE_VALUE);

    iocpObj->_kxmIocpHandle = KXMCreateIoCompletionPort(iocpObj->_kxmHandle,
                                                        FileHandle,
                                                        ExistingCompletionPort,
                                                        CompletionKey,
                                                        NumberOfConcurrentThreads);
    if (!iocpObj->_kxmIocpHandle || iocpObj->_kxmIocpHandle == INVALID_HANDLE_VALUE)
    {
        iocpObj->_kxmIocpHandle = INVALID_HANDLE_VALUE;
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
    IocpHandle::SPtr iocpObj = std::move(ResolveHandle<IocpHandle>(CompletionPort));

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
    IocpHandle::SPtr iocpObj = std::move(ResolveHandle<IocpHandle>(CompletionPort));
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
