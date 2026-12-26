// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricServiceCommunication_.h>
#include "Common/ComUnknownBase.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IServiceConnectionEventHandler.h"

module opensf.api.communication;

import std;
import opensf.api.proxies;

namespace Api
{
    class ComProxyServiceConnectionEventHandler :
        public Common::ComponentRoot,
        public IServiceConnectionEventHandler
    {
        DENY_COPY(ComProxyServiceConnectionEventHandler);

    public:
        ComProxyServiceConnectionEventHandler(Common::ComPointer<IFabricServiceConnectionEventHandler> const & comImpl);

        virtual ~ComProxyServiceConnectionEventHandler();

        //
        // IServiceConnectionEventHandler
        virtual void OnConnected(std::wstring const & connectionAddress) ;

        virtual void OnDisconnected(
            std::wstring const & connectionAddress,
            Common::ErrorCode const &) ;

    private:
        Common::ComPointer<IFabricServiceConnectionEventHandler> const comImpl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

// ********************************************************************************************************************
// ComProxyServiceConnectionEventHandler  Implementation
//
ComProxyServiceConnectionEventHandler::ComProxyServiceConnectionEventHandler(
    ComPointer<IFabricServiceConnectionEventHandler > const & comImpl)
    : ComponentRoot(),
    IServiceConnectionEventHandler(),
    comImpl_(comImpl)
{
}

ComProxyServiceConnectionEventHandler::~ComProxyServiceConnectionEventHandler()
{
}

void ComProxyServiceConnectionEventHandler::OnConnected(wstring const & address)
{
    comImpl_->OnConnected(address.c_str());
}

void ComProxyServiceConnectionEventHandler::OnDisconnected(wstring const & address,
                                                           ErrorCode const & error)
{
    comImpl_->OnDisconnected(address.c_str(), error.ToHResult());
}

IServiceConnectionEventHandlerPtr Api::CreateConnectionEvents(IFabricServiceConnectionEventHandler * handler)
{
    return CreateRootedProxy<IServiceConnectionEventHandler, ComProxyServiceConnectionEventHandler>(handler);
}
