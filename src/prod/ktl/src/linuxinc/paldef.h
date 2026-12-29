/*++

    (c) 2017 by Microsoft Corp. All Rights Reserved.

    paldef.h

    Description:
        Platform abstraction layer for linux

    History:

--*/

#pragma once

#include "strsafe.h"

#define CloseHandle KtlCloseHandle
#define SetLastError KtlSetLastError
#define GetLastError KtlGetLastError

BOOL CloseHandle(IN OUT HANDLE hObject);
VOID SetLastError(IN DWORD dwErrCode);
DWORD GetLastError(VOID);
