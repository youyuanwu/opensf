// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

//
// External Header Files required by public Testability header files
//

#include "Transport/IpcTypes.h"
#include "Common/AsyncFabricComponent.h"
#include "Common/FabricNodeConfig.h"
#include "Common/JobQueue.h"
#include "ServiceModel/federation/NodeInstance.h"
#include "query/HandlerTypes.h"
#include "Hosting2/HostingPointerTypes.h"
#include "Hosting2/ILegacyHostingHandler.h"
#include "Federation/FederationPointers.h"
#include "client/ClientPointers.h"
//
// Testability Public Header Files
//
#include "Testability/ITestabilitySubsystem.h"
#include "Testability/TestabilityPointers.h"

namespace Testability
{
    struct TestabilitySubsystemConstructorParameters
    {
        Federation::FederationSubsystemSPtr Federation;
        Transport::IpcServer * IpcServer;
        std::wstring NodeWorkingDirectory;
        Common::FabricNodeConfigSPtr NodeConfig;
        Common::ComponentRoot const * Root;
        std::wstring DeploymentFolder;
        Hosting2::IHostingSubsystemWPtr HostingSubSytem;
    };

    typedef ITestabilitySubsystemSPtr TestabilitySubsystemFactoryFunctionPtr(TestabilitySubsystemConstructorParameters & parameters);

    TestabilitySubsystemFactoryFunctionPtr TestabilitySubsystemFactory;
}
