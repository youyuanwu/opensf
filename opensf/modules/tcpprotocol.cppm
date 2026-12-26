// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <string>
#include <ntdef.h>
#include "Transport/TransportFwd.h"

namespace Common { class ErrorCode; }
namespace Serialization { __interface IFabricSerializableStream; }
namespace Transport { class MessageHeaders; }

export module opensf.communication.tcp.protocol;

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
        NTSTATUS AddError(Transport::MessageHeaders & headers, int value);
        bool TryReadError(Transport::MessageHeaders & headers, Common::ErrorCode & error);
        NTSTATUS AddAsyncOperation(Transport::MessageHeaders & headers, bool isAsync);
        bool IsAsyncOperation(Transport::MessageHeaders & headers);
        NTSTATUS AddClientId(Transport::MessageHeaders & headers, std::wstring const & clientId);
        bool TryReadClientId(Transport::MessageHeaders & headers, std::wstring & clientId);
        NTSTATUS AddServiceLocation(Transport::MessageHeaders & headers, std::wstring const & location);
        bool TryReadServiceLocation(Transport::MessageHeaders & headers, std::wstring & location);
        NTSTATUS SerializeClientId(Serialization::IFabricSerializableStream & stream, std::wstring const & clientId);
        NTSTATUS SerializeServiceLocation(Serialization::IFabricSerializableStream & stream, std::wstring const & location);
    }
}
