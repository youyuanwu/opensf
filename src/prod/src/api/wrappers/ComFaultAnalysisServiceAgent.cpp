// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricFaultAnalysisService_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComStringResult.h"
#include "api/definitions/IFaultAnalysisServiceAgent.h"

module opensf.api.agents;

import std;

namespace Api
{
    // {14aaebfc-62fb-4469-82d3-f79e7181416a}
    static const GUID CLSID_ComFaultAnalysisServiceAgent =
        {0x14aaebfc,0x62fb,0x4469,{0x82,0xd3,0xf7,0x9e,0x71,0x81,0x41,0x6a}};

    class ComFaultAnalysisServiceAgent :
        public IFabricFaultAnalysisServiceAgent,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComFaultAnalysisServiceAgent)

        BEGIN_COM_INTERFACE_LIST(ComFaultAnalysisServiceAgent)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricFaultAnalysisServiceAgent)
            COM_INTERFACE_ITEM(IID_IFabricFaultAnalysisServiceAgent, IFabricFaultAnalysisServiceAgent)
            COM_INTERFACE_ITEM(CLSID_ComFaultAnalysisServiceAgent, ComFaultAnalysisServiceAgent)
        END_COM_INTERFACE_LIST()

    public:
        ComFaultAnalysisServiceAgent(IFaultAnalysisServiceAgentPtr const & impl);
        virtual ~ComFaultAnalysisServiceAgent();

        IFaultAnalysisServiceAgentPtr const & get_Impl() const { return impl_; }

        //
        // IFabricFaultAnalysisServiceAgent methods
        //

        HRESULT STDMETHODCALLTYPE RegisterFaultAnalysisService(
            /* [in] */ FABRIC_PARTITION_ID,
            /* [in] */ FABRIC_REPLICA_ID,
            /* [in] */ IFabricFaultAnalysisService *,
            /* [out, retval] */ IFabricStringResult ** serviceAddress);

        HRESULT STDMETHODCALLTYPE UnregisterFaultAnalysisService(
            /* [in] */ FABRIC_PARTITION_ID,
            /* [in] */ FABRIC_REPLICA_ID);

    private:

        IFaultAnalysisServiceAgentPtr impl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComFaultAnalysisServiceAgent::ComFaultAnalysisServiceAgent Implementation
//

ComFaultAnalysisServiceAgent::ComFaultAnalysisServiceAgent(IFaultAnalysisServiceAgentPtr const & impl)
    : IFabricFaultAnalysisServiceAgent()
    , ComUnknownBase()
    , impl_(impl)
{
}

ComFaultAnalysisServiceAgent::~ComFaultAnalysisServiceAgent()
{
    // Break lifetime cycle between TSAgent and ServiceRoutingAgentProxy
    impl_->Release();
}

HRESULT STDMETHODCALLTYPE ComFaultAnalysisServiceAgent::RegisterFaultAnalysisService(
    FABRIC_PARTITION_ID partitionId,
    FABRIC_REPLICA_ID replicaId,
    IFabricFaultAnalysisService * comInterface,
    IFabricStringResult ** serviceAddress)
{
    if (serviceAddress == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    wstring serviceAddressResult;

    impl_->RegisterFaultAnalysisService(
        partitionId, 
        replicaId, 
        CreateServiceProxy(comInterface),
        serviceAddressResult);

    auto result = make_com<ComStringResult, IFabricStringResult>(serviceAddressResult);
    *serviceAddress = result.DetachNoRelease();

    return ComUtility::OnPublicApiReturn(S_OK);
}

HRESULT STDMETHODCALLTYPE ComFaultAnalysisServiceAgent::UnregisterFaultAnalysisService(
    FABRIC_PARTITION_ID partitionId,
    FABRIC_REPLICA_ID replicaId)
{
    impl_->UnregisterFaultAnalysisService(partitionId, replicaId);

    return ComUtility::OnPublicApiReturn(S_OK);
}

ComPointer<IFabricFaultAnalysisServiceAgent> Api::CreateAgent(IFaultAnalysisServiceAgentPtr const & impl)
{
    return make_com<ComFaultAnalysisServiceAgent, IFabricFaultAnalysisServiceAgent>(impl);
}
