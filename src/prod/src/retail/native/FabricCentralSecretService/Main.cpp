//----------------------------------------------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#include <Unknwn.h>
#include <winerror.h>
import opensf.fabricruntime.internal;
#include "Management/CentralSecretService/SecretReplicaTypes.h"
#include "Management/Common/ServiceFactoryTypes.h"
#include "Hosting2/ApplicationHostContainer.h"
#include "Common/TraceTextFileSink.h"
#include "retail/native/ServiceHost.h"

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Hosting2;
using namespace Management::CentralSecretService;


StringLiteral const TraceComponent("CentralSecretServiceMain");

#if !defined(PLATFORM_UNIX)
void WaitForDebugger(int argc, __in_ecount(argc) wchar_t* argv[])
{
    bool waitForDebugger = false;

    for (int i = 0; i < argc; i++)
    {
        if (Common::StringUtility::AreEqualCaseInsensitive(L"-WaitForDebugger", argv[i]))
        {
            waitForDebugger = true;
        }
    }

    if (!waitForDebugger)
    {
        return;
    }

    Trace.WriteInfo(TraceComponent, "Waiting for debugger to be attached ...");

    while (!ServiceHost::IsDebuggerAttached())
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

int __cdecl wmain(int argc, __in_ecount(argc) wchar_t* argv[])
#else
int main(int argc, char* argv[])
#endif
{
    try
    {
        if (TraceTextFileSink::IsEnabled())
        {
            TraceTextFileSink::SetOption(L"m");
        }

        Trace.WriteInfo(TraceComponent, "wmain(): Starting...");

#if !defined(PLATFORM_UNIX)        
        WaitForDebugger(argc, argv);
#endif

        ComPointer<IFabricRuntime> fabricRuntimeCPtr;
        ComPointer<IFabricCodePackageActivationContext> activationContextCPtr;

        // Get FabricRuntime and CodePackageActivationContext
        HRESULT hrRuntime = Hosting2::ApplicationHostContainer::FabricCreateRuntime(IID_IFabricRuntime, fabricRuntimeCPtr.VoidInitializationAddress());
        if (FAILED(hrRuntime))
        {
            Trace.WriteError(TraceComponent, "wmain(): Failed to create IFabricRuntime. Error:{0}", hrRuntime);
            return hrRuntime;
        }

        HRESULT hrContext = Hosting2::ApplicationHostContainer::FabricGetActivationContext(IID_IFabricCodePackageActivationContext, activationContextCPtr.VoidInitializationAddress());
        if (FAILED(hrContext))
        {
            Trace.WriteError(TraceComponent, "wmain(): Failed to create IFabricCodePackageActivationContext. Error:{0}", hrContext);
            return hrContext;
        }

        // Create CentralSecretServiceFactory and Initialize the factory
        FabricNodeConfigSPtr fabricNodeConfig = make_shared<FabricNodeConfig>();
        auto exitEvent = ServiceHost::CreateExitEvent();
        auto factorySPtr  = make_shared<CentralSecretServiceFactory>(
            fabricRuntimeCPtr,
            fabricNodeConfig,
            wstring(activationContextCPtr->get_WorkDirectory()),
            exitEvent);
        auto error = factorySPtr->Initialize();
        if(!error.IsSuccess())
        {
            Trace.WriteError(TraceComponent, "wmain(): Failed to create CentralSecretServiceFactory. Error:{0}", error);
            return error.ToHResult();
        }

        Trace.WriteInfo(TraceComponent, "wmain(): Main thread waiting for exit event (e.g. Ctrl+C) ...");
        auto exitCode = ServiceHost::WaitForExit(*exitEvent);
        Trace.WriteInfo(TraceComponent, "wmain(): Exiting with '{0}'", exitCode);
        return exitCode;
    }
    catch (exception const& e)
    {
        Trace.WriteError(TraceComponent, "wmain(): Exiting... Unhandled exception:{0}", e.what());
        return 3;
    }
}