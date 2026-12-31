// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Transport/ComponentImports.h"
#include "Transport/Message.h"

module opensf.communication.tcp.protocol;

import std;
import opensf.common.formatting;

namespace Communication::TcpServiceCommunication
{
    class ServiceCommunicationErrorHeader
        : public Transport::MessageHeader<Transport::MessageHeaderId::ServiceCommunicationError>,
        public Serialization::FabricSerializable
    {

    public:
        ServiceCommunicationErrorHeader(int errorCodeValue)
            :errorCodeValue_(errorCodeValue)
        {
        }
        ServiceCommunicationErrorHeader();

        virtual ~ServiceCommunicationErrorHeader() {};

        __declspec(property(get = get_ErrorCodeValue)) int ErrorCodeValue;
        int get_ErrorCodeValue() const { return errorCodeValue_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_01(errorCodeValue_);

    private:
        int errorCodeValue_;
    };

    class IsAsyncOperationHeader : public Transport::MessageHeader<Transport::MessageHeaderId::IsAsyncOperationHeader>, public Serialization::FabricSerializable
    {

    public:
        IsAsyncOperationHeader(bool isAsyncOperation)
            :isAsync_(isAsyncOperation)
        {
        }
        IsAsyncOperationHeader()
        {
        }

        __declspec(property(get = get_IsAsyncOperation)) bool IsAsyncOperation;
        bool get_IsAsyncOperation() const { return isAsync_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_01(isAsync_);

    private:
        bool isAsync_;
    };

    class TcpClientIdHeader : public Transport::MessageHeader<Transport::MessageHeaderId::TcpClientIdHeader>, public Serialization::FabricSerializable
    {
        DENY_COPY_ASSIGNMENT(TcpClientIdHeader);

    public:
        TcpClientIdHeader() = default;
        TcpClientIdHeader(std::wstring const & clientId)
            :clientId_(clientId)
        {
        }

        TcpClientIdHeader(TcpClientIdHeader && rhs)
            :TcpClientIdHeader(rhs.ClientId)
        {
        }

        TcpClientIdHeader & operator=(TcpClientIdHeader && rhs)
        {
            if (this != &rhs)
            {
                this->clientId_ = rhs.ClientId;
            }
            return *this;
        }

        __declspec(property(get = getClientId)) std::wstring const & ClientId;
        std::wstring const & getClientId() const { return clientId_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &);

        FABRIC_FIELDS_01(clientId_);

    private:
        std::wstring clientId_;
    };

    class ServiceLocationActorHeader : public Transport::MessageHeader<Transport::MessageHeaderId::ServiceLocationActor>,
        public Serialization::FabricSerializable
    {
        DENY_COPY_ASSIGNMENT(ServiceLocationActorHeader);
        DEFAULT_COPY_CONSTRUCTOR(ServiceLocationActorHeader);
    public:

        ServiceLocationActorHeader() {}

        ServiceLocationActorHeader(std::wstring const & servicePath) :
            servicePath_(servicePath)
        {
        }

        ServiceLocationActorHeader & operator=(ServiceLocationActorHeader && rhs)
        {
            if (this != &rhs)
            {
                this->servicePath_ = rhs.Actor;
            }
            return *this;
        }

        __declspec(property(get = get_Actor)) std::wstring const & Actor;
        std::wstring  const & get_Actor() const { return servicePath_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_01(servicePath_);

    private:
        std::wstring servicePath_;
    };
}

using namespace Common;
using namespace Transport;
using namespace Communication::TcpServiceCommunication;

Serialization::Status Protocol::AddError(MessageHeaders & headers, int value)
{
    return headers.Add(ServiceCommunicationErrorHeader(value));
}

bool Protocol::TryReadError(MessageHeaders & headers, ErrorCode & error)
{
    ServiceCommunicationErrorHeader header;
    if (!headers.TryReadFirst(header)) { return false; }
    error = ErrorCode(static_cast<ErrorCodeValue::Enum>(header.ErrorCodeValue));
    return true;
}

Serialization::Status Protocol::AddAsyncOperation(MessageHeaders & headers, bool isAsync)
{
    return headers.Add(IsAsyncOperationHeader(isAsync));
}

bool Protocol::IsAsyncOperation(MessageHeaders & headers)
{
    IsAsyncOperationHeader header;
    return headers.TryReadFirst(header) && header.IsAsyncOperation;
}

Serialization::Status Protocol::AddClientId(MessageHeaders & headers, std::wstring const & clientId)
{
    return headers.Add(TcpClientIdHeader(clientId));
}

bool Protocol::TryReadClientId(MessageHeaders & headers, std::wstring & clientId)
{
    TcpClientIdHeader header;
    if (!headers.TryReadFirst(header)) { return false; }
    clientId = header.ClientId;
    return true;
}

Serialization::Status Protocol::AddServiceLocation(MessageHeaders & headers, std::wstring const & location)
{
    return headers.Add(ServiceLocationActorHeader(location));
}

bool Protocol::TryReadServiceLocation(MessageHeaders & headers, std::wstring & location)
{
    ServiceLocationActorHeader header;
    if (!headers.TryReadFirst(header)) { return false; }
    location = header.Actor;
    return true;
}

Serialization::Status Protocol::SerializeClientId(Serialization::IFabricSerializableStream & stream, std::wstring const & clientId)
{
    return MessageHeaders::Serialize(stream, TcpClientIdHeader(clientId));
}

Serialization::Status Protocol::SerializeServiceLocation(Serialization::IFabricSerializableStream & stream, std::wstring const & location)
{
    return MessageHeaders::Serialize(stream, ServiceLocationActorHeader(location));
}

ServiceCommunicationErrorHeader::ServiceCommunicationErrorHeader()
    : errorCodeValue_(ErrorCodeValue::Success)
{
}

void ServiceCommunicationErrorHeader::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w << errorCodeValue_;
}

void ServiceLocationActorHeader::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("{0}", servicePath_);
}

void TcpClientIdHeader::WriteTo(TextWriter & w, FormatOptions const &)
{
    w.Write("{0}", clientId_);
}

bool ServiceCommunicationHelper::IsCannotConnectErrorDuringUserRequest(ErrorCode const & error)
{
    return
        !IsItNonRetryableErrorDuringUserRequest(error);
}

bool ServiceCommunicationHelper::IsCannotConnectErrorDuringConnect(ErrorCode const & error)
{
    return
        !IsItNonRetryableErrorDuringConnect(error);
}

MessageUPtr ServiceCommunicationHelper::CreateReplyMessageWithError(ErrorCode const & errorCode)
{
    MessageUPtr reply = std::make_unique<Message>();
    Protocol::AddError(reply->Headers, errorCode.ReadValue());
    return reply;
 }

bool ServiceCommunicationHelper::IsItNonRetryableErrorDuringConnect(ErrorCode const & error)
{
    //If its Timeout or MessageTooLarge for Connect Request , then we consider it as Retryable Error after re-resolving. 
    //For case like if replicator is the listening server, then we see Timeout as error.
    //Another case is where unknown transport is listening and sent large message , then we see error as MessageTooLarge
    return
        (error.IsError(ErrorCodeValue::ConnectionDenied) ||
            error.IsError(ErrorCodeValue::ServerAuthenticationFailed) ||
            error.IsError(ErrorCodeValue::InvalidCredentials) ||
            error.IsError(ErrorCodeValue::EndpointNotFound) ||
            error.IsError(ErrorCodeValue::NotPrimary) ||
            error.IsError(ErrorCodeValue::ServiceTooBusy));
}

bool ServiceCommunicationHelper::IsItNonRetryableErrorDuringUserRequest(ErrorCode const & error)
{
    return IsItNonRetryableErrorDuringConnect(error) ||
        error.IsError(ErrorCodeValue::Timeout) ||
            error.IsError(ErrorCodeValue::MessageTooLarge);
}
