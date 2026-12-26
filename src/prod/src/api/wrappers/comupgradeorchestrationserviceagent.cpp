// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricUpgradeOrchestrationService_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComStringResult.h"
#include "api/definitions/IUpgradeOrchestrationServiceAgent.h"

module opensf.api.agents;

import std;

namespace Api
{
    // {A9B2FFB2-236D-4223-AF0B-84AB2C902788}
    static const GUID CLSID_ComUpgradeOrchestrationServiceAgent =
    { 0xa9b2ffb2, 0x236d, 0x4223, { 0xaf, 0xb, 0x84, 0xab, 0x2c, 0x90, 0x27, 0x88 } };

    class ComUpgradeOrchestrationServiceAgent :
        public IFabricUpgradeOrchestrationServiceAgent,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComUpgradeOrchestrationServiceAgent)

            BEGIN_COM_INTERFACE_LIST(ComUpgradeOrchestrationServiceAgent)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricUpgradeOrchestrationServiceAgent)
            COM_INTERFACE_ITEM(IID_IFabricUpgradeOrchestrationServiceAgent, IFabricUpgradeOrchestrationServiceAgent)
            COM_INTERFACE_ITEM(CLSID_ComUpgradeOrchestrationServiceAgent, ComUpgradeOrchestrationServiceAgent)
        END_COM_INTERFACE_LIST()

    public:
        ComUpgradeOrchestrationServiceAgent(IUpgradeOrchestrationServiceAgentPtr const & impl);
        virtual ~ComUpgradeOrchestrationServiceAgent();

        IUpgradeOrchestrationServiceAgentPtr const & get_Impl() const { return impl_; }

        //
        // IFabricFaultAnalysisServiceAgent methods
        //

        HRESULT STDMETHODCALLTYPE RegisterUpgradeOrchestrationService(
            /* [in] */ FABRIC_PARTITION_ID,
            /* [in] */ FABRIC_REPLICA_ID,
            /* [in] */ IFabricUpgradeOrchestrationService *,
            /* [out, retval] */ IFabricStringResult ** serviceAddress);

        HRESULT STDMETHODCALLTYPE UnregisterUpgradeOrchestrationService(
            /* [in] */ FABRIC_PARTITION_ID,
            /* [in] */ FABRIC_REPLICA_ID);

    private:
        IUpgradeOrchestrationServiceAgentPtr impl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComUpgradeOrchestrationServiceAgent::ComUpgradeOrchestrationServiceAgent Implementation
//

ComUpgradeOrchestrationServiceAgent::ComUpgradeOrchestrationServiceAgent(IUpgradeOrchestrationServiceAgentPtr const & impl)
    : IFabricUpgradeOrchestrationServiceAgent()
    , ComUnknownBase()
    , impl_(impl)
{
}

ComUpgradeOrchestrationServiceAgent::~ComUpgradeOrchestrationServiceAgent()
{
    // Break lifetime cycle between TSAgent and ServiceRoutingAgentProxy
    impl_->Release();
}

HRESULT STDMETHODCALLTYPE ComUpgradeOrchestrationServiceAgent::RegisterUpgradeOrchestrationService(
    FABRIC_PARTITION_ID partitionId,
    FABRIC_REPLICA_ID replicaId,
    IFabricUpgradeOrchestrationService * comInterface,
    IFabricStringResult ** serviceAddress)
{
    if (serviceAddress == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    wstring serviceAddressResult;

    impl_->RegisterUpgradeOrchestrationService(
        partitionId, 
        replicaId, 
        CreateServiceProxy(comInterface),
        serviceAddressResult);

    auto result = make_com<ComStringResult, IFabricStringResult>(serviceAddressResult);
    *serviceAddress = result.DetachNoRelease();

    return ComUtility::OnPublicApiReturn(S_OK);
}

HRESULT STDMETHODCALLTYPE ComUpgradeOrchestrationServiceAgent::UnregisterUpgradeOrchestrationService(
    FABRIC_PARTITION_ID partitionId,
    FABRIC_REPLICA_ID replicaId)
{
    impl_->UnregisterUpgradeOrchestrationService(partitionId, replicaId);

    return ComUtility::OnPublicApiReturn(S_OK);
}

ComPointer<IFabricUpgradeOrchestrationServiceAgent> Api::CreateAgent(IUpgradeOrchestrationServiceAgentPtr const & impl)
{
    return make_com<ComUpgradeOrchestrationServiceAgent, IFabricUpgradeOrchestrationServiceAgent>(impl);
}
