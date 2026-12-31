// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#if !defined(PLATFORM_UNIX)
#include "stdafx.h"
#include <chrono>
#include <thread>

using namespace std;
using namespace Common;

const wstring ProcessSyncEventName = L"HostingProcessSync";

void StringConsoleOut();
void SetEvent();
void SetCtrlHandler(bool returnVal);
BOOL WINAPI CtrlCHandlerRoutine(__in  DWORD dwCtrlType);
bool CtrlCAction;
RealConsole console;

int __cdecl wmain(int argc, __in_ecount(argc) wchar_t* argv[])
{
    wstring arg = L"";
    if (argc >= 2)
    {
        arg = argv[1];
    }
    else
    {
        exit(-1);
    }

    if (StringUtility::AreEqualCaseInsensitive(arg, L"consoleWrite"))
    {
        StringConsoleOut();
    }
    else if(StringUtility::AreEqualCaseInsensitive(arg, L"CtrlCExit"))
    {
        SetCtrlHandler(false);
    }
    else if(StringUtility::AreEqualCaseInsensitive(arg, L"CtrlCBlock"))
    {
        SetCtrlHandler(true);
    }
}

void StringConsoleOut()
{
    for (int i = 0; i < 1000; i++)
    {
        console.WriteLine("Writing test data to console");
    }
    SetEvent();
    exit(0);
}

void SetCtrlHandler(bool returnVal)
{
    CtrlCAction = returnVal;
    ::SetConsoleCtrlHandler(
        &CtrlCHandlerRoutine,
        true);

    SetEvent();

    // Wait to receive the ctrl signal
    std::this_thread::sleep_for(std::chrono::seconds(20));
    exit(0);
}

BOOL WINAPI CtrlCHandlerRoutine(__in  DWORD)
{
    return CtrlCAction;
}

void SetEvent()
{
    HandleUPtr handle = make_unique<Handle>(
    ::CreateEventW(
        NULL,
        true,
        false,
        ProcessSyncEventName.c_str()));
    ::SetEvent(handle->Value);
}
#else
#include <charconv>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <strings.h>
#include <unistd.h>

volatile sig_atomic_t CtrlCAction = false;
int syncEventFD = -1;

void StringConsoleOut()
{
    for (int i = 0; i < 1; i++)
    {
        fprintf(stdout, "HostingTestProcess %d: Writing test data to console\n", getpid());
        fprintf(stdout, "HostingTestProcess %d: Writing test data to stdout\n", getpid());
        fprintf(stderr, "HostingTestProcess %d: Writing test data to stderr\n", getpid());
    }

    fflush(stdout);
    fflush(stderr);
    exit(0);
}

void signal_parent()
{
    if (syncEventFD == -1)
    {
        return;
    }

    std::uint64_t value = 1;
    int res = write(syncEventFD, &value, sizeof(value));
    if (res == -1)
    {
        fprintf(stderr, "HostingTestProcess %d: Error while signalling parent. Exiting.\n", getpid());
        exit(-1);
    }
}

void sigint_handler(int sig)
{
    if(CtrlCAction)
        _exit(0);
}

void SetCtrlHandler(bool returnVal)
{
    CtrlCAction = returnVal;
    signal(SIGINT, sigint_handler);

    // sigint_handler is set.
    // Signal readiness to parent before looping.
    signal_parent();

    for (;;) pause();
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "HostingTestProcess %d: argc should be >=2. Exiting.\n", getpid());
        exit(-1);
    }

    if (argc >= 3)
    {
        std::string_view argument(argv[2]);
        auto end = argument.data() + argument.size();
        auto [ptr, error] = std::from_chars(argument.data(), end, syncEventFD);
        if (error != std::errc{} || ptr != end)
        {
            return EXIT_FAILURE;
        }
    }

    if (strcasecmp(argv[1], "consoleWrite") == 0)
    {
        StringConsoleOut();
    }
    else if (strcasecmp(argv[1], "CtrlCExit") == 0)
    {
        SetCtrlHandler(true);
    }
    else if (strcasecmp(argv[1], "CtrlCBlock") == 0)
    {
        SetCtrlHandler(false);
    }
    else
    {
        fprintf(stderr, "HostingTestProcess: unknown command %s\n", argv[1]);
        return EXIT_FAILURE;
    }
}
#endif
