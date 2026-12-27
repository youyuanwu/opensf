// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricGatewayResourceManager_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "Common/ComStringResult.h"
#include "api/definitions/IGatewayResourceManagerAgent.h"

module opensf.api.agents;

import std;

namespace Api
{
    // {B051C95A-EEAC-47B9-8801-48486E96F976}
    static const GUID CLSID_ComGatewayResourceManagerAgent =
    {0xb051c95a,0xeeac,0x47b9,{0x88,0x1,0x48,0x48,0x6e,0x96,0xf9,0x76}};

    class ComGatewayResourceManagerAgent :
        public IFabricGatewayResourceManagerAgent,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComGatewayResourceManagerAgent)

        BEGIN_COM_INTERFACE_LIST(ComGatewayResourceManagerAgent)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricGatewayResourceManagerAgent)
            COM_INTERFACE_ITEM(IID_IFabricGatewayResourceManagerAgent, IFabricGatewayResourceManagerAgent)
            COM_INTERFACE_ITEM(CLSID_ComGatewayResourceManagerAgent, ComGatewayResourceManagerAgent)
        END_COM_INTERFACE_LIST()

    public:
        ComGatewayResourceManagerAgent(IGatewayResourceManagerAgentPtr const & impl);
        virtual ~ComGatewayResourceManagerAgent();

        IGatewayResourceManagerAgentPtr const & get_Impl() const { return impl_; }

        //
        // IFabricGatewayResourceManagerAgent methods
        //

        HRESULT STDMETHODCALLTYPE RegisterGatewayResourceManager(
            /* [in] */ FABRIC_PARTITION_ID,
            /* [in] */ FABRIC_REPLICA_ID,
            /* [in] */ IFabricGatewayResourceManager *,
            /* [out, retval] */ IFabricStringResult ** serviceAddress);

        HRESULT STDMETHODCALLTYPE UnregisterGatewayResourceManager(
            /* [in] */ FABRIC_PARTITION_ID,
            /* [in] */ FABRIC_REPLICA_ID);

    private:

        IGatewayResourceManagerAgentPtr impl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComGatewayResourceManagerAgent::ComGatewayResourceManagerAgent Implementation
//

ComGatewayResourceManagerAgent::ComGatewayResourceManagerAgent(IGatewayResourceManagerAgentPtr const & impl)
    : IFabricGatewayResourceManagerAgent()
    , ComUnknownBase()
    , impl_(impl)
{
}

ComGatewayResourceManagerAgent::~ComGatewayResourceManagerAgent()
{
    // Break lifetime cycle between TSAgent and ServiceRoutingAgentProxy
    impl_->Release();
}

HRESULT STDMETHODCALLTYPE ComGatewayResourceManagerAgent::RegisterGatewayResourceManager(
    FABRIC_PARTITION_ID partitionId,
    FABRIC_REPLICA_ID replicaId,
    IFabricGatewayResourceManager * comInterface,
    IFabricStringResult ** serviceAddress)
{
    if (serviceAddress == NULL) { return ComUtility::OnPublicApiReturn(E_POINTER); }

    wstring serviceAddressResult;

    impl_->RegisterGatewayResourceManager(
        partitionId, 
        replicaId, 
        CreateServiceProxy(comInterface),
        serviceAddressResult);

    auto result = make_com<ComStringResult, IFabricStringResult>(serviceAddressResult);
    *serviceAddress = result.DetachNoRelease();

    return ComUtility::OnPublicApiReturn(S_OK);
}

HRESULT STDMETHODCALLTYPE ComGatewayResourceManagerAgent::UnregisterGatewayResourceManager(
    FABRIC_PARTITION_ID partitionId,
    FABRIC_REPLICA_ID replicaId)
{
    impl_->UnregisterGatewayResourceManager(partitionId, replicaId);

    return ComUtility::OnPublicApiReturn(S_OK);
}

ComPointer<IFabricGatewayResourceManagerAgent> Api::CreateAgent(IGatewayResourceManagerAgentPtr const & impl)
{
    return make_com<ComGatewayResourceManagerAgent, IFabricGatewayResourceManagerAgent>(impl);
}
