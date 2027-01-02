// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Transport/ConnectionTypes.h"
#include "Transport/SecurityContextDeclarations.h"
#include "Transport/TransportSecurity.h"
#include "Transport/LTFrameHeader.h"
#include "Transport/LTReceiveBuffer.h"

import std;
import opensf.common.tracing;
import opensf.transport.tls;

using namespace Transport;
using namespace Common;

static StringLiteral const TraceType("LTRecvBuf");

LTReceiveBuffer::LTReceiveBuffer(TcpConnection* connectionPtr) : ReceiveBuffer(connectionPtr)
{
}

void LTReceiveBuffer::AssembleMessage(MessageUPtr & message, StopwatchTime recvTime, bool hasFrameHeader)
{
    // have a message; construct a message around the buffers
    auto loc = msgBuffers_->begin();
    auto start = hasFrameHeader? (loc + sizeof(LTFrameHeader)) : loc;
    auto end = loc + static_cast<std::size_t>(currentFrame_.FrameSize);

    ByteBiqueRange headerRange(start, start, false);
    ByteBiqueRange bodyRange(start, end, false);

    std::size_t bodyLength = end - start;
    std::size_t bodyBufferToReserve = (bodyLength + connectionPtr_->receiveChunkSize_ - 1) / connectionPtr_->receiveChunkSize_ + 1;

    // construct the message with refs to the headers and body
    message = std::make_unique<Message>(std::move(headerRange), std::move(bodyRange), recvTime, bodyBufferToReserve);
}

Common::SfStatus LTReceiveBuffer::GetNextMessage(MessageUPtr & message, StopwatchTime recvTime)
{
    message = nullptr;

    for(;;)
    {
        std::size_t totalBufferUsed = receiveQueue_.end() - receiveQueue_.begin();

        TcpConnection::WriteNoise(
            TraceType, connectionPtr_->TraceId(),
            "GetNextMessage: enter: totalBufferUsed = {0}",
            totalBufferUsed);

        auto securityContext = connectionPtr_->securityContext_.get();
        if (securityContext)
        {
            if (!securityContext->NegotiationSucceeded())
            {
                if (!totalBufferUsed)
                {
                    return opensf::abi::Pending;
                }

                // Lease has no outer negotiation frame. Leave coalesced application records
                // in the receive queue instead of passing them to the SSC handshake.
                if (securityContext->TransportSecurity().UsesSscTls())
                {
                    std::array<std::byte, opensf::transport::tls::record_header_size> header;
                    if (totalBufferUsed < header.size()) return opensf::abi::Pending;
                    auto cursor = receiveQueue_.begin();
                    for (auto & byte : header)
                    {
                        byte = *cursor;
                        ++cursor;
                    }
                    auto size = opensf::transport::tls::record_size(header);
                    if (!size) return opensf::abi::Unsuccessful;
                    if (totalBufferUsed < *size) return opensf::abi::Pending;
                    totalBufferUsed = *size;
                }

                currentFrame_.FrameSize = totalBufferUsed;
                AssembleMessage(message, recvTime, false);
                return FabricSerializationStatus::Success;
            }

            Invariant(securityContext->TransportSecurity().SecurityProvider == SecurityProvider::Ssl);
            // The last handshake read may also have put the first lease record in the TLS BIO.
            if (totalBufferUsed > 0 || msgBuffers_ != &decrypted_)
            {
                if (!DecodeFrames()) return opensf::abi::Unsuccessful;
            }

            totalBufferUsed = decrypted_.cend() - decrypted_.cbegin();
            TcpConnection::WriteNoise(
                TraceType, connectionPtr_->TraceId(),
                "GetNextMessage: finished security processing: totalBufferUsed = {0}",
                totalBufferUsed);
        }

        if (!haveFrameHeader_)
        {
            if (totalBufferUsed < sizeof(LTFrameHeader))
            {
                return opensf::abi::Pending;
            }

            // copy frame header
            auto iter = msgBuffers_->begin();
            std::byte * dest = static_cast<std::byte*>(static_cast<void*>(&currentFrame_));
            std::size_t toCopy = sizeof(LTFrameHeader);
            while (toCopy > 0)
            {
                std::size_t copyFromCurrentFragment = (iter.fragment_size() <= toCopy) ? iter.fragment_size() : toCopy;
                auto destLimit = static_cast<std::byte*>(static_cast<void*>(&currentFrame_)) + sizeof(currentFrame_)-dest;

                Invariant(destLimit >= 0);
                Common::CopyBuffer(dest, static_cast<std::size_t>(destLimit), &(*iter),  copyFromCurrentFragment);

                dest += copyFromCurrentFragment;
                iter += copyFromCurrentFragment;
                toCopy -= copyFromCurrentFragment;
            }

            haveFrameHeader_ = true;
        }

        if (currentFrame_.FrameSize == sizeof(currentFrame_))
        {
            TcpConnection::WriteNoise(TraceType, connectionPtr_->TraceId(), "received empty connect frame");
            ConsumeCurrentMessage();
            continue;
        }

        if (totalBufferUsed < static_cast<std::size_t>(currentFrame_.FrameSize))
        {
            currentFrameMissing_ = currentFrame_.FrameSize - static_cast<std::uint32_t>(totalBufferUsed);
            return opensf::abi::Pending; //incomplete message
        }

        currentFrameMissing_ = 0;

        // have a message; construct a message around the buffers
        AssembleMessage(message, recvTime);
        //LINUXTODO handle LT_FRAMETYPE_CONNECT within transport
        return FabricSerializationStatus::Success;
    }
}

void LTReceiveBuffer::ConsumeCurrentMessage()
{
    auto end = msgBuffers_->begin() + static_cast<std::size_t>(currentFrame_.FrameSize);
    msgBuffers_->truncate_before(end);

    haveFrameHeader_ = false;
}

