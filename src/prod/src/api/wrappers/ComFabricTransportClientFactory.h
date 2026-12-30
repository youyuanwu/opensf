// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "api/wrappers/TransportCallbacks.h"

namespace Api
{
    class ComFabricTransportClientFactory 
    {
    public:
        ComFabricTransportClientFactory( /* [in] */ IFabricTransportMessageDisposer *diposeProcessor);
        virtual ~ComFabricTransportClientFactory();

        static ComFabricTransportClientFactory& GetComFabricTransportClientFactory( /* [in] */ IFabricTransportMessageDisposer *diposeProcessor);

        /* [entry] */ HRESULT CreateFabricTransportClient(
            /* [in] */ REFIID riid,
            /* [in] */ LPCWSTR connectionAddress,
            /* [in] */ const FABRIC_TRANSPORT_SETTINGS *settings,
            /* [in] */ IFabricTransportCallbackMessageHandler *notificationHandler,
            /* [in] */ IFabricTransportClientEventHandler *connectionEventHandler,
            /* [out, retval][nullable_result] */ IFabricTransportClient ** client);

    private:
        IServiceCommunicationClientFactoryPtr impl_;
        std::unique_ptr<Common::BatchJobQueue<ComFabricTransportMessageCPtr, Common::ComponentRoot>> disposeQueue_;
        Common::ComPointer<IFabricTransportMessageDisposer>  comDisposerImpl_;

    };
}
