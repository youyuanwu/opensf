// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Api
{
    class ComFabricTransportListenerFactory
    {
    public:
        ComFabricTransportListenerFactory(IServiceCommunicationListenerFactory  & impl);

        virtual ~ComFabricTransportListenerFactory();

        HRESULT CreateFabricTransportListener(
            /* [in] */ REFIID riid,
            /* [in] */ const FABRIC_TRANSPORT_SETTINGS *settings,
            /* [in] */ const FABRIC_TRANSPORT_LISTEN_ADDRESS * address,
            /* [in] */ IFabricTransportMessageHandler *clientRequestHandler,
            /* [in] */ IFabricTransportConnectionHandler *clientConnectionHandler,
            /* [in] */ IFabricTransportMessageDisposer *diposeProcessor,
            /* [out, retval][nullable_result] */ IFabricTransportListener ** listener);

    private:
        IServiceCommunicationListenerFactory & impl_;
        ComFabricTransportListenerFactory& operator=(const ComFabricTransportListenerFactory &tmp);
        std::wstring GetListenerAddress(std::wstring const & ipAddressOrFQDN,
                                        ULONG port);
    };
}
