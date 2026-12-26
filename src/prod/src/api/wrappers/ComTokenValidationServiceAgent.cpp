// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricTokenValidationService_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComStringResult.h"
#include "api/definitions/ITokenValidationServiceAgent.h"

module opensf.api.agents;

import std;

namespace Api
{
    // {CC4AD587-CDB3-4287-861C-71EE09FC8F39}
    static const GUID CLSID_ComTokenValidationServiceAgent =
    { 0xcc4ad587, 0xcdb3, 0x4287, { 0x86, 0x1c, 0x71, 0xee, 0x9, 0xfc, 0x8f, 0x39 } };

    class ComTokenValidationServiceAgent :
        public IFabricTokenValidationServiceAgent,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComTokenValidationServiceAgent)

        BEGIN_COM_INTERFACE_LIST(ComTokenValidationServiceAgent)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricTokenValidationServiceAgent)
            COM_INTERFACE_ITEM(IID_IFabricTokenValidationServiceAgent, IFabricTokenValidationServiceAgent)
            COM_INTERFACE_ITEM(CLSID_ComTokenValidationServiceAgent, ComTokenValidationServiceAgent)
        END_COM_INTERFACE_LIST()

    public:
        ComTokenValidationServiceAgent(ITokenValidationServiceAgentPtr const & impl);
        virtual ~ComTokenValidationServiceAgent();

        ITokenValidationServiceAgentPtr const & get_Impl() const { return impl_; }

        //
        // IFabricTokenValidationServiceAgent methods
        //

        HRESULT STDMETHODCALLTYPE RegisterTokenValidationService(
            /* [in] */ FABRIC_PARTITION_ID,
            /* [in] */ FABRIC_REPLICA_ID,
            /* [in] */ IFabricTokenValidationService *,
            /* [out, retval] */ IFabricStringResult ** serviceAddress);

        HRESULT STDMETHODCALLTYPE UnregisterTokenValidationService(
            /* [in] */ FABRIC_PARTITION_ID,
            /* [in] */ FABRIC_REPLICA_ID);

    private:
        ITokenValidationServiceAgentPtr impl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;


// ********************************************************************************************************************
// ComTokenValidationServiceAgent::ComTokenValidationServiceAgent Implementation
//

ComTokenValidationServiceAgent::ComTokenValidationServiceAgent(ITokenValidationServiceAgentPtr const & impl)
    : IFabricTokenValidationServiceAgent()
    , ComUnknownBase()
    , impl_(impl)
{
}

ComTokenValidationServiceAgent::~ComTokenValidationServiceAgent()
{
    // Break lifetime cycle between TokenValidationServiceAgent and ServiceRoutingAgentProxy
    impl_->Release();
}


HRESULT STDMETHODCALLTYPE ComTokenValidationServiceAgent::RegisterTokenValidationService(
    FABRIC_PARTITION_ID partitionId,
    FABRIC_REPLICA_ID replicaId,
    IFabricTokenValidationService * comInterface,
    IFabricStringResult ** serviceAddress)
{
    if (serviceAddress == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    wstring serviceAddressResult;

    impl_->RegisterTokenValidationService(
        partitionId, 
        replicaId, 
        CreateServiceProxy(comInterface),
        serviceAddressResult);

    auto result = make_com<ComStringResult, IFabricStringResult>(serviceAddressResult);
    *serviceAddress = result.DetachNoRelease();

    return ComUtility::OnPublicApiReturn(S_OK);
}

HRESULT STDMETHODCALLTYPE ComTokenValidationServiceAgent::UnregisterTokenValidationService(
    FABRIC_PARTITION_ID partitionId,
    FABRIC_REPLICA_ID replicaId)
{
    impl_->UnregisterTokenValidationService(partitionId, replicaId);

    return ComUtility::OnPublicApiReturn(S_OK);
}

ComPointer<IFabricTokenValidationServiceAgent> Api::CreateAgent(ITokenValidationServiceAgentPtr const & impl)
{
    return make_com<ComTokenValidationServiceAgent, IFabricTokenValidationServiceAgent>(impl);
}
