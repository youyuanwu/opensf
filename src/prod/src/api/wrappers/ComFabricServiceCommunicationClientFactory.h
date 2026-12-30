// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Api
{
    class ComFabricServiceCommunicationClientFactory
    {
    public:
        ComFabricServiceCommunicationClientFactory(IServiceCommunicationClientFactoryPtr const & impl);
        virtual ~ComFabricServiceCommunicationClientFactory();

        /* [entry] */ HRESULT CreateFabricServiceCommunicationClient(
            /* [in] */ REFIID riid,
            /* [in] */ LPCWSTR connectionAddress,
            /* [in] */ const FABRIC_SERVICE_TRANSPORT_SETTINGS *settings,
            /* [in] */ IFabricCommunicationMessageHandler *notificationHandler,
            /* [in] */ IFabricServiceConnectionEventHandler *connectionEventHandler,
            /* [out, retval][nullable_result] */ IFabricServiceCommunicationClient ** client);

    private:
        IServiceCommunicationClientFactoryPtr impl_;
    };
}
