#include <Unknwn.h>
#include <ktl.h>

EXTERN_GUID(IID_IUnknown, 0x00000000, 0x0000, 0x0000, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46);

static thread_local DWORD lastError = 0;

VOID WINAPI SetLastError(DWORD error)
{
    lastError = error;
}

DWORD GetLastError()
{
    return lastError;
}
