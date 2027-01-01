// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

// This header file contains all shared, unique, weak pointer types well-known in transport
// as well as forward declarations of corresponding types

namespace Transport
{
    class Demuxer;
    typedef std::unique_ptr<Demuxer> DemuxerUPtr;

    class ReceiverContext;
    typedef std::unique_ptr<ReceiverContext> ReceiverContextUPtr;

    class Message;
    typedef std::unique_ptr<Message> MessageUPtr;

    class IDatagramTransport;
    typedef std::shared_ptr<IDatagramTransport> IDatagramTransportSPtr;

    class TcpDatagramTransport;
    typedef std::shared_ptr<TcpDatagramTransport> TcpDatagramTransportSPtr;
    typedef std::weak_ptr<TcpDatagramTransport> TcpDatagramTransportWPtr;

    class TcpSendTarget;
    typedef std::shared_ptr<TcpSendTarget> TcpSendTargetSPtr;
    typedef std::weak_ptr<TcpSendTarget> TcpSendTargetWPtr;

    class TcpConnection;
    typedef std::shared_ptr<TcpConnection> TcpConnectionSPtr;
    typedef std::weak_ptr<TcpConnection> TcpConnectionWPtr;

    class SecurityCredentials;
    typedef std::shared_ptr<SecurityCredentials> SecurityCredentialsSPtr;

    struct IConnection;
    typedef std::shared_ptr<IConnection> IConnectionSPtr;
    typedef std::weak_ptr<IConnection> IConnectionWPtr;
    class TcpConnection;
    typedef std::shared_ptr<TcpConnection> TcpConnectionSPtr;

    class RequestAsyncOperation;
    typedef std::shared_ptr<RequestAsyncOperation> RequestAsyncOperationSPtr;

    struct NamedAddress;

    class SecuritySettings;
    class SecurityContext;
    typedef std::shared_ptr<SecurityContext> SecurityContextSPtr;
    class SecurityContextSsl;
    class SecurityContextWin;

    class TransportSecurity;
    typedef std::shared_ptr<TransportSecurity> TransportSecuritySPtr;

    class PerfCounters;
    typedef std::shared_ptr<PerfCounters> PerfCountersSPtr;

    class Throttle;
    class AcceptThrottle;
    class IBufferFactory;

#ifdef PLATFORM_UNIX
    // SSPI uses two 32-bit fields followed by a native pointer, even on x64.
    typedef struct _SecBuffer
    {
        std::uint32_t cbBuffer;
        std::uint32_t BufferType;
        void * pvBuffer;
    } SecBuffer, *PSecBuffer;

    typedef struct _SecBufferDesc
    {
        std::uint32_t ulVersion;
        std::uint32_t cBuffers;
        PSecBuffer pBuffers;
    } SecBufferDesc, *PSecBufferDesc;

    static_assert(offsetof(SecBuffer, pvBuffer) == 8 && sizeof(SecBuffer) == 8 + sizeof(void *));
    static_assert(offsetof(SecBufferDesc, pBuffers) == 8 && sizeof(SecBufferDesc) == 8 + sizeof(void *));
#endif
}
