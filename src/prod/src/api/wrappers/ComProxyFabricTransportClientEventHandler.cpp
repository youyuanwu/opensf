// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricTransport_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IServiceConnectionEventHandler.h"

module opensf.api.communication;

import std;
import opensf.api.proxies;

namespace Api
{
    class ComProxyFabricTransportClientEventHandler :
        public Common::ComponentRoot,
        public IServiceConnectionEventHandler
    {
        DENY_COPY(ComProxyFabricTransportClientEventHandler);

    public:
        ComProxyFabricTransportClientEventHandler(Common::ComPointer<IFabricTransportClientEventHandler> const & comImpl);

        virtual ~ComProxyFabricTransportClientEventHandler();

        //
        // IServiceConnectionEventHandler
        virtual void OnConnected(std::wstring const & connectionAddress) ;

        virtual void OnDisconnected(
            std::wstring const & connectionAddress,
            Common::ErrorCode const &) ;

    private:
        Common::ComPointer<IFabricTransportClientEventHandler> const comImpl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComProxyFabricTransportClientEventHandler  Implementation
//
ComProxyFabricTransportClientEventHandler::ComProxyFabricTransportClientEventHandler(
    ComPointer<IFabricTransportClientEventHandler > const & comImpl)
    : ComponentRoot(),
    IServiceConnectionEventHandler(),
    comImpl_(comImpl)
{
}

ComProxyFabricTransportClientEventHandler::~ComProxyFabricTransportClientEventHandler()
{
}

void ComProxyFabricTransportClientEventHandler::OnConnected(wstring const & address)
{
    comImpl_->OnConnected(address.c_str());
}

void ComProxyFabricTransportClientEventHandler::OnDisconnected(wstring const & address,
                                                           ErrorCode const & error)
{
    comImpl_->OnDisconnected(address.c_str(), error.ToHResult());
}

IServiceConnectionEventHandlerPtr Api::CreateConnectionEvents(IFabricTransportClientEventHandler * handler)
{
    return CreateRootedProxy<IServiceConnectionEventHandler, ComProxyFabricTransportClientEventHandler>(handler);
}
