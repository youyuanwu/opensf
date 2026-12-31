// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Common/ComImports.h"
#include "Transport/Message.h"
#include "api/wrappers/FabricTransportMessageHeader.h"
#include "api/wrappers/ComFabricTransportMessage.h"

import std;

using namespace Api;
using namespace Common;
using namespace Transport;

ComFabricTransportMessage::ComFabricTransportMessage()
    :IFabricTransportMessage(), ComUnknownBase(), heap_(), bodybuffer_(), header_(), headerBytes_()
{
}

HRESULT ComFabricTransportMessage::Create(MessageUPtr && transportMessage, IFabricTransportMessage ** result)
{
    if (!result) { return E_POINTER; }
    *result = nullptr;
    if (!transportMessage) { return E_POINTER; }
    FabricTransportMessageHeader header;
    std::uint32_t const headerSize = transportMessage->Headers.TryReadFirst(header) ? header.HeaderSize : 0;
    std::vector<const_buffer> body;
    transportMessage->GetBody(body);
    if (!std::in_range<ULONG>(body.size()))
    {
        return opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow);
    }
    std::size_t remaining = headerSize;
    for (auto const & buffer : body)
    {
        if (buffer.size() && !buffer.data()) { return E_POINTER; }
        auto const prefix = std::min(remaining, buffer.size());
        remaining -= prefix;
        if (!std::in_range<ULONG>(buffer.size() - prefix))
        {
            return opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow);
        }
    }
    if (remaining) { return E_INVALIDARG; }

    auto wrapper = make_com<ComFabricTransportMessage>();
    wrapper->transportMessage_ = std::move(transportMessage);
    wrapper->SetBuffers(body, headerSize);
    *result = wrapper.DetachNoRelease();
    return S_OK;
}

ComFabricTransportMessage::~ComFabricTransportMessage()
{
}

void ComFabricTransportMessage:: GetHeaderAndBodyBuffer(
	const FABRIC_TRANSPORT_MESSAGE_BUFFER ** headerBuffer,
	ULONG * msgBufferCount,
	const FABRIC_TRANSPORT_MESSAGE_BUFFER ** msgBuffers) 
{
	*headerBuffer = header_.GetRawPointer();
	*msgBufferCount = static_cast<ULONG>(this->bodybuffer_.GetCount());
	*msgBuffers = this->bodybuffer_.GetRawArray();
}

void ComFabricTransportMessage::Dispose() {
    //no-op
}

HRESULT ComFabricTransportMessage::ToNativeTransportMessage(
    IFabricTransportMessage *  msg,
    DeleteCallback const & callback,
    /*[out, retval]*/ MessageUPtr & message)
{
    if (!msg) { return E_POINTER; }
    FABRIC_TRANSPORT_MESSAGE_BUFFER const * headers = nullptr;
    FABRIC_TRANSPORT_MESSAGE_BUFFER const * bodybuffers = nullptr;
    ULONG bufferCount = 0;
    msg->GetHeaderAndBodyBuffer(&headers, &bufferCount, &bodybuffers);
    if (bufferCount && !bodybuffers) { return E_POINTER; }

    void * state = nullptr;
    std::vector<Common::const_buffer> buffers;
    std::uint32_t const headerSize = headers ? headers->BufferSize : 0;
    if (headerSize > 0)
    {
        if (!headers->Buffer) { return E_POINTER; }
        buffers.emplace_back(headers->Buffer, headerSize);
    }

    std::size_t totalSize = headerSize;
    for (std::size_t i = 0; i < bufferCount; ++i)
    {
        auto const & buffer = bodybuffers[i];
        if (buffer.BufferSize && !buffer.Buffer) { return E_POINTER; }
        if (buffer.BufferSize > UINT32_MAX - totalSize)
        {
            return opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow);
        }
        totalSize += buffer.BufferSize;
        buffers.emplace_back(buffer.Buffer, buffer.BufferSize);
    }
    
    //
    // Addref the communication message, so that it is not cleaned up till the transport message is
    // destructed.
    //
    ComPointer<IFabricTransportMessage> fabricTransportMsgCPtr;
    fabricTransportMsgCPtr.SetAndAddRef(msg);

    if (buffers.size() > 0)
    {
        message = std::make_unique<Message>(
            buffers,
            [fabricTransportMsgCPtr, callback](std::vector<Common::const_buffer> const & , void *) {
            if (callback)
            {
                callback(fabricTransportMsgCPtr);
            }

        },
            state);
    }
    else
    {
        message = std::make_unique<Message>(
            buffers,
            [fabricTransportMsgCPtr](std::vector<Common::const_buffer> const &, void *) {},
            state);
     }
    
    if (headerSize > 0)
    {
        FabricTransportMessageHeader messageHeader{ headerSize };
        message->Headers.Add(messageHeader);
    };
    return S_OK;
}

void ComFabricTransportMessage::SetBuffers(std::vector<const_buffer> const & body, std::uint32_t headerSize)
{
    std::size_t index = 0;
    std::size_t offset = 0;
    if (headerSize > 0)
    {
        header_ = heap_.AddItem<FABRIC_TRANSPORT_MESSAGE_BUFFER>();
        header_->BufferSize = headerSize;
        if (headerSize <= body.front().size())
        {
            header_->Buffer = reinterpret_cast<unsigned char *>(const_cast<std::byte *>(body.front().data()));
            if (headerSize == body.front().size()) { ++index; }
            else { offset = headerSize; }
        }
        else
        {
            headerBytes_.reserve(headerSize);
            while (headerBytes_.size() < headerSize)
            {
                auto const & buffer = body[index];
                auto const take = std::min(buffer.size(), headerSize - headerBytes_.size());
                if (take > 0)
                {
                    headerBytes_.insert(headerBytes_.end(), buffer.cbegin(), buffer.cbegin() + take);
                }
                if (take == buffer.size()) { ++index; }
                else { offset = take; }
            }
            header_->Buffer = reinterpret_cast<unsigned char *>(headerBytes_.data());
        }
    }

    auto const count = body.size() - index;
    bodybuffer_ = heap_.AddArray<FABRIC_TRANSPORT_MESSAGE_BUFFER>(count);
    for (std::size_t i = 0; i < count; ++i)
    {
        auto buffer = body[index + i];
        if (i == 0 && offset) { buffer += offset; }
        bodybuffer_[i].Buffer = reinterpret_cast<unsigned char *>(const_cast<std::byte *>(buffer.data()));
        bodybuffer_[i].BufferSize = static_cast<ULONG>(buffer.size());
    }
}

