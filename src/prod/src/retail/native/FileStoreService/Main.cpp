// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <Unknwn.h>
#include <winerror.h>
import opensf.fabricruntime.internal;
#include "Management/FileStoreService/FileReplicaTypes.h"
#include "Management/Common/ServiceFactoryTypes.h"
#include "Hosting2/ApplicationHostContainer.h"
#include "Common/TraceTextFileSink.h"
#include "retail/native/ServiceHost.h"
#if defined(PLATFORM_UNIX)
#include <sys/stat.h>
#endif

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Hosting2;
using namespace Management::FileStoreService;


StringLiteral const TraceComponent("FileStoreServiceMain");

#if !defined(PLATFORM_UNIX)
void WaitForDebugger(int argc, __in_ecount(argc) wchar_t* argv[])
#else
void WaitForDebugger(int argc, __in_ecount(argc) char* argv[])
#endif
{
    bool waitForDebugger = false;

    for (int i = 0; i < argc; i++)
    {
#if !defined(PLATFORM_UNIX)
        if (Common::StringUtility::AreEqualCaseInsensitive(L"-WaitForDebugger", argv[i]))
#else
        if (Common::StringUtility::AreEqualCaseInsensitive("-WaitForDebugger", argv[i]))
#endif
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

#if !defined(PLATFORM_UNIX)
int __cdecl wmain(int argc, __in_ecount(argc) wchar_t* argv[])
{
#else
int main(int argc, char* argv[])
{
    umask(0002);
#endif
    try
    {
        Trace.WriteInfo(TraceComponent, "wmain(): Starting...");

        WaitForDebugger(argc, argv);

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

        ComPointer<IFabricNodeContextResult2> nodeContextCPtr;
        hrContext = Hosting2::ApplicationHostContainer::FabricGetNodeContext(nodeContextCPtr.VoidInitializationAddress());
        if (FAILED(hrContext))
        {
            Trace.WriteWarning(TraceComponent, "wmain(): Failed to create IFabricNodeContextResult2. Error:{0}", hrContext);
            return hrContext;
        }

        // Create FileStoreServiceFactory and Initialize the factory
        FabricNodeConfigSPtr fabricNodeConfig = make_shared<FabricNodeConfig>();
        auto exitEvent = ServiceHost::CreateExitEvent();
        auto factorySPtr  = make_shared<FileStoreServiceFactory>(
            fabricRuntimeCPtr,
            fabricNodeConfig,
            wstring(activationContextCPtr->get_WorkDirectory()),
            nodeContextCPtr->get_NodeContext()->IPAddressOrFQDN,
            exitEvent);
        auto error = factorySPtr->Initialize();
        if(!error.IsSuccess())
        {
            Trace.WriteError(TraceComponent, "wmain(): Failed to create FileStoreServiceFactory. Error:{0}", error);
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
