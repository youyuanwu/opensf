// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>

namespace Transport
{
    class ReceiveBuffer
    {
        DENY_COPY(ReceiveBuffer);

    public:
        using Buffers = std::vector<ReceiveDescriptor>;

        ReceiveBuffer(TcpConnection* connectionPtr);
        virtual ~ReceiveBuffer() = default;

        Buffers const & GetBuffers(size_t count);
        void Commit(size_t count);
        auto ReceivedByteTotal() const { return receivedByteTotal_; }

        virtual Common::SfStatus GetNextMessage(/* [out] */ MessageUPtr & message, Common::StopwatchTime recvTime) = 0;
        virtual void ConsumeCurrentMessage() = 0;

    protected:
        bool DecodeFrames();

        TcpConnection* const connectionPtr_;
        std::uint64_t receiveCount_ = 0;
        std::uint64_t receivedByteTotal_ = 0;
        Common::bique<std::byte> receiveQueue_;
        Common::bique<std::byte>* msgBuffers_;
        Buffers buffers_;
        std::uint32_t currentFrameMissing_ = 0;
        bool haveFrameHeader_ = false;
        bool firstFrameHeaderSaved_ = false;

        Common::bique<std::byte> decrypted_;
    };
}
