// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <windows.h>
#include <ktl.h>
#include <ktrace.h>

import std;

namespace
{
    BOOLEAN FabricRuntimeKInvariantCallout(LPCSTR condition, LPCSTR file, ULONG line)
    {
        KDbgPrintfInformational("KInvariant(%s) failure at file %s line %lu\n", condition, file, line);
        return TRUE;
    }
}

BOOL APIENTRY DllMain(HMODULE, DWORD reason, LPVOID)
{
    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
        EventRegisterMicrosoft_Windows_KTL();
        SetKInvariantCallout(FabricRuntimeKInvariantCallout);
        break;
    case DLL_PROCESS_DETACH:
        EventUnregisterMicrosoft_Windows_KTL();
        break;
    }
    return TRUE;
}
