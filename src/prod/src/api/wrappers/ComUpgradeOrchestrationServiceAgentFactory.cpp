// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <FabricUpgradeOrchestrationService_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IUpgradeOrchestrationServiceAgentFactory.h"
#include "api/wrappers/ComUpgradeOrchestrationServiceAgentFactory.h"

import std;
import opensf.api.agents;

using namespace std;
using namespace Common;
using namespace Api;

#if defined(PLATFORM_UNIX)
// The Linux prebuilt headers include the interface UUID but no corresponding IID unit.
extern "C" const IID IID_IFabricUpgradeOrchestrationServiceAgent = __uuidof(IFabricUpgradeOrchestrationServiceAgent);
#endif


// ********************************************************************************************************************
// ComUpgradeOrchestrationServiceAgentFactory
//

ComUpgradeOrchestrationServiceAgentFactory::ComUpgradeOrchestrationServiceAgentFactory(IUpgradeOrchestrationServiceAgentFactoryPtr const & impl)
    : impl_(impl)
{
}

ComUpgradeOrchestrationServiceAgentFactory::~ComUpgradeOrchestrationServiceAgentFactory()
{
}

HRESULT ComUpgradeOrchestrationServiceAgentFactory::CreateFabricUpgradeOrchestrationServiceAgent(
    /* [in] */ __RPC__in REFIID riid,
    /* [out, retval] */ __RPC__deref_out_opt void ** fabricUpgradeOrchestrationServiceAgent)
{
    if (riid != IID_IFabricUpgradeOrchestrationServiceAgent) { return ComUtility::OnPublicApiReturn(E_NOINTERFACE); }
    if (fabricUpgradeOrchestrationServiceAgent == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    IUpgradeOrchestrationServiceAgentPtr agentPtr;
    ErrorCode error = impl_->CreateUpgradeOrchestrationServiceAgent(agentPtr);

    if (!error.IsSuccess()) 
    {
        return ComUtility::OnPublicApiReturn(error.ToHResult());
    }

    ComPointer<IFabricUpgradeOrchestrationServiceAgent> agentCPtr = CreateAgent(agentPtr);
    *fabricUpgradeOrchestrationServiceAgent = agentCPtr.DetachNoRelease();

    return ComUtility::OnPublicApiReturn(S_OK);
}
