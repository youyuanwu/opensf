// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <string>
#include "Transport/TransportFwd.h"

namespace Common { class ErrorCode; }
namespace Transport { class MessageHeaders; }

export module opensf.communication.tcp.protocol;
import std;

import opensf.common.components;

export namespace Communication::TcpServiceCommunication
{
    class Constants
    {
    public:
        static wchar_t const ListenAddressPathDelimiter;
        static wchar_t const FabricServiceCommunicationAction[];
        static wchar_t const ConnectAction[];
        static wchar_t const ConnectActorDelimiter;
    };

    class ServiceCommunicationHelper
    {
    public:
        static bool IsCannotConnectErrorDuringUserRequest(Common::ErrorCode const & errorCode);
        static bool IsCannotConnectErrorDuringConnect(Common::ErrorCode const & errorCode);
        static bool IsItNonRetryableErrorDuringConnect(Common::ErrorCode const & errorCode);
        static bool IsItNonRetryableErrorDuringUserRequest(Common::ErrorCode const & errorCode);
        static Transport::MessageUPtr CreateReplyMessageWithError(Common::ErrorCode const & errorCode);
    };

    namespace Protocol
    {
        Serialization::Status AddError(Transport::MessageHeaders & headers, int value);
        bool TryReadError(Transport::MessageHeaders & headers, Common::ErrorCode & error);
        Serialization::Status AddAsyncOperation(Transport::MessageHeaders & headers, bool isAsync);
        bool IsAsyncOperation(Transport::MessageHeaders & headers);
        Serialization::Status AddClientId(Transport::MessageHeaders & headers, std::wstring const & clientId);
        bool TryReadClientId(Transport::MessageHeaders & headers, std::wstring & clientId);
        Serialization::Status AddServiceLocation(Transport::MessageHeaders & headers, std::wstring const & location);
        bool TryReadServiceLocation(Transport::MessageHeaders & headers, std::wstring & location);
        Serialization::Status SerializeClientId(Serialization::IFabricSerializableStream & stream, std::wstring const & clientId);
        Serialization::Status SerializeServiceLocation(Serialization::IFabricSerializableStream & stream, std::wstring const & location);
    }
}
