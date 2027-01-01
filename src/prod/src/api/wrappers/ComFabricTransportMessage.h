// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include "api/wrappers/TransportCallbacks.h"

namespace Api
{
    class ComFabricTransportMessage : public IFabricTransportMessage,
        private Common::ComUnknownBase
    {
        DENY_COPY(ComFabricTransportMessage);

        COM_INTERFACE_LIST1(
            ComFabricTransportMessage,
            IID_IFabricTransportMessage,
            IFabricTransportMessage)

    public:
        static IID iid;
       
        static HRESULT ComFabricTransportMessage::ToNativeTransportMessage(
            IFabricTransportMessage *  msg,
            DeleteCallback const & callback,
            Transport::MessageUPtr & message);

        virtual ~ComFabricTransportMessage();
        ComFabricTransportMessage();
        static HRESULT Create(Transport::MessageUPtr && transportMessage, IFabricTransportMessage ** result);

        virtual void GetHeaderAndBodyBuffer(
		const FABRIC_TRANSPORT_MESSAGE_BUFFER ** headerBuffer,
		ULONG * msgBuffercount,
		const FABRIC_TRANSPORT_MESSAGE_BUFFER ** messageBuffers);

        virtual void Dispose();
       
    private:
        std::span<FABRIC_TRANSPORT_MESSAGE_BUFFER> bodybuffer_;
        Common::ReferencePointer<FABRIC_TRANSPORT_MESSAGE_BUFFER>  header_;
        Common::ScopedHeap heap_;
        std::vector<std::byte> headerBytes_;
        Transport::MessageUPtr transportMessage_;
        void SetBuffers(std::vector<Common::const_buffer> const & body, std::uint32_t headerSize);
    };
}
