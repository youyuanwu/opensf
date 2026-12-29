/*++

    (c) 2017 by Microsoft Corp. All Rights Reserved.

    paldef.h

    Description:
        Platform abstraction layer for linux

    History:

--*/

#pragma once

#include "strsafe.h"

#define SetLastError KtlSetLastError
#define GetLastError KtlGetLastError

VOID SetLastError(IN DWORD dwErrCode);
DWORD GetLastError(VOID);
