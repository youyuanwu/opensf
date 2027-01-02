// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Transport/ConnectionTypes.h"
#include "Transport/SecurityContextDeclarations.h"

import std;
import opensf.common.formatting;

using namespace Transport;
using namespace Common;

static StringLiteral const TraceType("RecvBuf");

ReceiveBuffer::ReceiveBuffer(TcpConnection* connectionPtr)
: connectionPtr_(connectionPtr)
, receiveQueue_(connectionPtr->receiveChunkSize_)
, msgBuffers_(&receiveQueue_)
, decrypted_(connectionPtr->receiveChunkSize_)
{
}

bool ReceiveBuffer::DecodeFrames()
{
    msgBuffers_ = &decrypted_;
    do
    {
        auto status = connectionPtr_->securityContext_->DecodeMessage(receiveQueue_, decrypted_);
        if (FAILED(status)) return false;
        if (status != SEC_I_CONTINUE_NEEDED) break;

        // Serialize control extraction with Prepare(), never with the TLS receive lock held.
        {
            AcquireWriteLock grab(connectionPtr_->lock_);
            if (!connectionPtr_->CanSendMessagesAlreadyQueued() ||
                !connectionPtr_->sendBuffer_->EnqueueTlsControl(false).IsSuccess())
                return false;
        }
        if (!connectionPtr_->Send(nullptr, TimeSpan::MaxValue, false).IsSuccess()) return false;
    } while (!receiveQueue_.empty());
    return true;
}

ReceiveBuffer::Buffers const & ReceiveBuffer::GetBuffers(std::size_t count)
{
    if (count < currentFrameMissing_)
    {
        count = currentFrameMissing_;
    }

    receiveQueue_.reserve_back(count);
    buffers_.resize(0);

    std::size_t len = 0;

    Common::bique<std::byte>::iterator walker = receiveQueue_.end();

    while (walker < receiveQueue_.uninitialized_end())
    {
        buffers_.emplace_back(walker.fragment_begin(), walker.fragment_size());
        len += walker.fragment_size();
        walker += walker.fragment_size();
    }

    ASSERT_IF(len == 0, "empty receive buffers");

    return buffers_;
}

void ReceiveBuffer::Commit(std::size_t count)
{
    receiveQueue_.no_fill_advance_back(count);
    receivedByteTotal_ += count;
}

