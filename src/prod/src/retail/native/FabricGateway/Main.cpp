// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ProcessInfo.h"
#include "Common/CommonConfig.h"
#include "Common/AsyncOperation.h"
#include "Common/StopwatchTime.h"
#include "Common/RealConsole.Linux.h"
#include "Common/FabricEnvironment.h"
#include "Common/StackTrace.h"
#include "Common/FabricNodeConfig.h"
#include "Common/Environment.h"
#include "Common/StringResource.h"
#include "resources/Resources.h"
#include "Common/WaitHandle.h"
#include "Common/ProcessUtility.h"
#include "Common/ProcessTerminationService.h"
#include "FabricGateway/FabricGateway.h"
#include "FabricGatewayResource.h"
#include "Transport/TransportFwd.h"
#include "Transport/Throttle.h"
#if defined(PLATFORM_UNIX)
#include "retail/native/ShutdownSignal.h"
#endif

import std;
import opensf.common.tracing;

using namespace Common;
using namespace FabricGateway;
using namespace std;

StringLiteral const TraceTag("FabricGateway");

const unsigned int ExitCodeOpenTimeout = ErrorCodeValue::Timeout & 0x0000FFFF;
const unsigned int ExitCodeUnhandledException = ERROR_UNHANDLED_EXCEPTION;
const unsigned int ExitCodeSynchronizeAccessFailed = ERROR_ACCESS_DENIED;

GatewaySPtr gatewaySPtr;
RealConsole console;

void TraceErrorAndExitProcess(string const error, UINT exitCode)
{
    console.WriteLine(error);

    Trace.WriteError(TraceTag, "{0}", error);
    ProcessTerminationService::ExitWithCode(exitCode);
}

ErrorCode OnOpenComplete(AsyncOperationSPtr const & operation)
{
    ErrorCode e = Gateway::EndCreateAndOpen(operation, gatewaySPtr);
    if (e.IsSuccess())
    {
        Trace.WriteInfo(TraceTag, "FabricGateway started");
    }
    else
    {
        TraceErrorAndExitProcess(formatString("FabricGateway failed with error code = {0}", e), ExitCodeOpenTimeout);
    }
    return e;
}

void CreateAndOpen(AutoResetEvent & openEvent, wstring const &ipcListenAddress)
{
    Gateway::BeginCreateAndOpen(
        ipcListenAddress,
        [](ErrorCode const & error) { TraceErrorAndExitProcess(formatString("FabricGateway failed with error code = {0}", error), error.ToHResult()); },
        [&openEvent] (AsyncOperationSPtr const& operation) 
        {
            OnOpenComplete(operation); 
            openEvent.Set(); 
        });
}

void OpenGateway(wstring const &ipcListenAddress)
{
    console.WriteLine(FabricGatewayResource::GetResources().Starting);

    Transport::Throttle::Enable();
    AutoResetEvent openEvent;

    Threadpool::Post([&openEvent, ipcListenAddress]()
    {
        CreateAndOpen(openEvent, ipcListenAddress);
    });

    openEvent.WaitOne();
    console.WriteLine(FabricGatewayResource::GetResources().Started);
#if !defined(PLATFORM_UNIX)
    console.WriteLine(FabricGatewayResource::GetResources().ExitPrompt);
#endif
}

void OnCloseCompleted(AsyncOperationSPtr const& operation)
{
    GatewaySPtr & server = AsyncOperationRoot<GatewaySPtr>::Get(operation->Parent);
    ErrorCode e = server->EndClose(operation);
    if (e.IsSuccess())
    {
        Trace.WriteNoise(TraceTag, "FabricGateway close completed successfully");
    }
    else
    {
        Trace.WriteWarning(TraceTag, "FabricGateway close failed with error {0}", e);
    }
}

void Close(AutoResetEvent & closeEvent)
{
    gatewaySPtr->BeginClose(
        TimeSpan::MaxValue,
        [&closeEvent] (AsyncOperationSPtr const& operation) 
    {
        OnCloseCompleted(operation); 
        closeEvent.Set();
    },
    gatewaySPtr->CreateAsyncOperationRoot());
}

void CloseGateway()
{
    if (!gatewaySPtr)
    {
        console.WriteLine(FabricGatewayResource::GetResources().WarnShutdown);
        Trace.WriteWarning(TraceTag, "fabricgatewaySPtr is not assigned, so open has not completed yet");
        return;
    }

    console.WriteLine(FabricGatewayResource::GetResources().Closing);

    AutoResetEvent closeEvent;
    Threadpool::Post([&closeEvent]()
    {
        Close(closeEvent);
    });

    closeEvent.WaitOne();
    gatewaySPtr.reset();
    console.WriteLine(FabricGatewayResource::GetResources().Closed);
}

#if !defined(PLATFORM_UNIX)
BOOL WINAPI CtrlHandler(DWORD fdwCtrlType)
{
    switch (fdwCtrlType)
    {
    case CTRL_C_EVENT:
        console.WriteLine(FabricGatewayResource::GetResources().CtrlC);
        break;
    case CTRL_BREAK_EVENT:
        console.WriteLine(FabricGatewayResource::GetResources().CtrlBreak);
        break;
    default:
        return FALSE;
    }
    CloseGateway();
    ProcessTerminationService::ExitWithCode(ERROR_CONTROL_C_EXIT);
}
#endif

int main(int argc, __in_ecount(argc) char* argv[])
{
    CommonConfig::GetConfig(); // load configuration

    try
    {
        if (argc < 2)
        {
            Trace.WriteError(TraceTag, "Port argument missing");
            return 1;

        }

        StringCollection args;
        for (int i = 0; i < argc; i++)
        {
            args.push_back(wstring(argv[i], argv[i] + strlen(argv[i])));
        }
        
#if !defined(PLATFORM_UNIX)
        HeapSetInformation(GetProcessHeap(), HeapEnableTerminationOnCorruption, NULL, 0);
        OpenGateway(args[1]);
        SetConsoleCtrlHandler(CtrlHandler, true);
        wchar_t singleChar;
        wcin.getline(&singleChar, 1);
#else
        if (!ShutdownSignal::Install())
        {
            std::perror("FabricGateway shutdown handler");
            return EXIT_FAILURE;
        }
        OpenGateway(args[1]);
        if (!ShutdownSignal::Wait())
        {
            std::perror("FabricGateway shutdown wait");
            CloseGateway();
            return EXIT_FAILURE;
        }
#endif

        CloseGateway();
    }
    catch (exception const& e)
    {
        Trace.WriteError(TraceTag, "Unhandled exception: {0}", e.what());
        return ExitCodeUnhandledException;
    }
}
