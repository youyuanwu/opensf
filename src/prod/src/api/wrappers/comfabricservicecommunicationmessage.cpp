// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Common/ComImports.h"
#include "Transport/Message.h"
#include "api/wrappers/TcpServiceMessageHeaders.h"
#include "api/wrappers/ComFabricServiceCommunicationMessage.h"

import std;

using namespace Api;
using namespace Common;
using namespace Transport;

ComFabricServiceCommunicationMessage::ComFabricServiceCommunicationMessage()
:IFabricServiceCommunicationMessage(), ComUnknownBase(), heap_(), body_(), headers_(), bodyBytes_()
{
}  

HRESULT ComFabricServiceCommunicationMessage::Create(
    MessageUPtr const & transportMessage, IFabricServiceCommunicationMessage ** result)
{
    if (!result) { return E_POINTER; }
    *result = nullptr;
    if (!transportMessage) { return E_POINTER; }

    TcpServiceMessageHeader header;
    bool const hasHeader = transportMessage->Headers.TryReadFirst(header);
    if (hasHeader && !std::in_range<ULONG>(header.Headers.size()))
    {
        return opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow);
    }
    std::vector<const_buffer> buffers;
    transportMessage->GetBody(buffers);
    std::size_t size = 0;
    for (auto const & buffer : buffers)
    {
        if (buffer.size() && !buffer.data()) { return E_POINTER; }
        if (buffer.size() > UINT32_MAX - size)
        {
            return opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow);
        }
        size += buffer.size();
    }

    auto wrapper = make_com<ComFabricServiceCommunicationMessage>();
    if (hasHeader) { wrapper->SetHeaderBuffer(header.Headers); }
    wrapper->SetBodyBuffer(buffers, size);
    *result = wrapper.DetachNoRelease();
    return S_OK;
}
ComFabricServiceCommunicationMessage::~ComFabricServiceCommunicationMessage()
{
}

FABRIC_MESSAGE_BUFFER *   ComFabricServiceCommunicationMessage::Get_Body()
{
    return body_.GetRawPointer();
}

FABRIC_MESSAGE_BUFFER * ComFabricServiceCommunicationMessage::Get_Headers()
{
    return headers_.GetRawPointer();
}

HRESULT ComFabricServiceCommunicationMessage::ToNativeTransportMessage(
    IFabricServiceCommunicationMessage *  msg,
    /*[out, retval]*/ MessageUPtr & message)
{
    if (!msg) { return E_POINTER; }
    void * state = nullptr;

    FABRIC_MESSAGE_BUFFER * body = msg->Get_Body();
    FABRIC_MESSAGE_BUFFER * headers = msg->Get_Headers();
    if (body && body->BufferSize && !body->Buffer) { return E_POINTER; }
    if (headers && headers->BufferSize && !headers->Buffer) { return E_POINTER; }

    std::vector<Common::const_buffer> buffers;

    if (body){
        buffers.push_back(Common::const_buffer(body->Buffer, body->BufferSize));
    }
    //
    // Addref the communication message, so that it is not cleaned up till the transport message is
    // destructed.
    //
    ComPointer<IFabricServiceCommunicationMessage> serviceCommunicationMsgCPtr;
    serviceCommunicationMsgCPtr.SetAndAddRef(msg);

    message = std::make_unique<Message>(
        buffers,
        [serviceCommunicationMsgCPtr](std::vector<Common::const_buffer> const &, void *){},
        state);

    if (headers != nullptr &&  headers->BufferSize > 0){
        TcpServiceMessageHeader serviceHeader{ reinterpret_cast<std::byte const *>(headers->Buffer), headers->BufferSize };
        message->Headers.Add(serviceHeader);
    }
    return S_OK;
}

void ComFabricServiceCommunicationMessage::SetHeaderBuffer(/* [in] */ std::vector<std::byte> const & vector)
{
    headers_ = heap_.AddItem<FABRIC_MESSAGE_BUFFER>();
    auto initData = heap_.AddArray<std::uint8_t>(vector.size());
    if (!vector.empty()) std::memcpy(initData.GetRawArray(), vector.data(), vector.size());
    headers_->Buffer = initData.GetRawArray();
    headers_->BufferSize = static_cast<ULONG>(vector.size());
}

void ComFabricServiceCommunicationMessage::SetBodyBuffer(std::vector<Common::const_buffer> const & body, std::size_t size)
{
    bodyBytes_.reserve(size);
    for (auto const & buffer : body)
    {
        if (buffer.size() > 0)
        {
            bodyBytes_.insert(bodyBytes_.end(), buffer.cbegin(), buffer.cend());
        }
    }

    body_ = heap_.AddItem<FABRIC_MESSAGE_BUFFER>();

    body_->Buffer = reinterpret_cast<unsigned char *>(bodyBytes_.data());
    body_->BufferSize = static_cast<ULONG>(size);
}

