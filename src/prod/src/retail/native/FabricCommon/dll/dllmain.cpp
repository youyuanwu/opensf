// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <windows.h>
#include <tlhelp32.h>
#include "Common/Handle.h"
#include "Common/Threadpool.h"

import std;

extern HMODULE dllModule;
extern std::atomic<LONG> threadCount;
extern std::atomic<LONG> threadTestLimit;

namespace
{
    LONG InitialThreadCount()
    {
        auto snapshot = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snapshot == INVALID_HANDLE_VALUE) return 1;
        Common::Handle owner(snapshot);
        auto processId = ::GetCurrentProcessId();
        PROCESSENTRY32W entry{};
        entry.dwSize = sizeof(entry);
        if (::Process32FirstW(snapshot, &entry))
        {
            do
            {
                if (entry.th32ProcessID == processId) return entry.cntThreads;
            } while (::Process32NextW(snapshot, &entry));
        }
        return 1;
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
        dllModule = module;
        break;
    case DLL_THREAD_ATTACH:
    {
        if (threadCount < 0) threadCount = InitialThreadCount();
        ++threadCount;
        auto limit = threadTestLimit.load();
        // Fail immediately to preserve threadpool stacks.
        if (limit > 0 && limit < Common::Threadpool::ActiveCallbackCount())
            ::RaiseFailFastException(nullptr, nullptr, 0);
        break;
    }
    case DLL_THREAD_DETACH:
        --threadCount;
        break;
    }
    return TRUE;
}