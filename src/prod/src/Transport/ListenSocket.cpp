// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Transport/EventTypes.h"
#include "Transport/TcpIoContext.h"
#include "Transport/TransportConfig.h"

import std;
import opensf.common.tracing;
import opensf.net.tcp;
import opensf.transport.endpoints;

using namespace Transport;
using namespace Common;
using asio::ip::tcp;

static const StringLiteral TraceType("ListenSocket");

struct ListenSocket::AcceptState
{
    opensf::net::tcp_listener acceptor{TcpIoContext()};
    std::recursive_mutex dispatch;
};

ListenSocket::ListenSocket(
    Endpoint const & endpoint,
    AcceptCompleteCallback && acceptCompleteCallback,
    std::wstring const & traceId)
    : IListenSocket(endpoint, std::move(acceptCompleteCallback), traceId)
{
}

ErrorCode ListenSocket::OnOpen()
{
    if (TransportConfig::GetConfig().TestOnlyValidateIPv6Usage && !listenEndpoint_.IsIPv6())
    {   
        // fail open if this test-only setting config is enabled and the endpoint is not IPv6
        return ErrorCodeValue::InvalidAddress;
    }

    ErrorCode error = listenSocket_.Open(SocketType::Tcp, listenEndpoint_.get_AddressFamily());
    if (!error.IsSuccess())
    {
        return error;
    }

    error = Bind();
    if (!error.IsSuccess())
    {
        if (error.IsError(ErrorCodeValue::AddressAlreadyInUse))
        {
            WriteWarning(
                    TraceType, traceId_,
                    "failed to bind on {0}, already in use by {1}",
                    listenEndpoint_.ToString(),
                    TestPortHelper::GetTcpPortOwnerInfo(listenEndpoint_.get_Port()));

            return error;
        }

        WriteWarning(
            TraceType, traceId_,
            "failed to bind on {0} with error: {1}",
            listenEndpoint_.ToString(),
            error);

        return error;
    }

    if (listenEndpoint_.get_Port() == 0)
    {
        error = AdjustSockName();
        if (!error.IsSuccess())
        {
            WriteError(
                TraceType, traceId_,
                "failed to get local name of listening socket: {0}",
                error);

            return error;
        }
    }

    auto listenBacklog = (TransportConfig::GetConfig().TcpListenBacklog > 0) ? TransportConfig::GetConfig().TcpListenBacklog : SOMAXCONN;
    error = listenSocket_.Listen(listenBacklog);
    WriteTrace(
        error.IsSuccess() ? LogLevel::Info : LogLevel::Error,
        TraceType, traceId_,
        "starts listening on {0} with backlog = 0x{1:x} : {2}",
        listenEndpoint_.ToString(),
        listenBacklog,
        error);

    if (!error.IsSuccess())
    {
        WriteError(TraceType, traceId_, "failed to listen: {0}", error);
        return error;
    }

    TcpTransportUtility::EnableTcpFastLoopbackIfNeeded(listenSocket_, traceId_);
    accept_ = std::make_shared<AcceptState>();
    auto ec = accept_->acceptor.assign(listenEndpoint_.IsIPv6() ? tcp::v6() : tcp::v4(),
        opensf::os::socket_handle(listenSocket_.DetachHandle()));
    return ErrorCode::FromWin32Error(ec.value());
}

ErrorCode ListenSocket::OnClose()
{
    if (!listenSocket_.closed()) { return listenSocket_.Close(SocketShutdown::None); }
    if (!accept_) { return ErrorCode::Success(); }

    // Drain a running callback, including when Stop is called by the callback itself.
    std::lock_guard guard(accept_->dispatch);
    return ErrorCode::FromWin32Error(accept_->acceptor.close().value());
}

void ListenSocket::OnAbort()
{
    OnClose();
}

ErrorCode ListenSocket::SubmitAccept()
{
    if (suspended_)
    {
        suspended_ = false;
        trace.AcceptResumed(traceId_, listenEndpoint_.ToString());
    }

    // Transport serializes submissions with Stop and rearms only after completion.
    accept_->acceptor.async_accept(
        [this, weak = weak_from_this(), state = accept_](std::error_code ec,
            opensf::os::socket_handle peer, tcp::endpoint const & remote)
        {
            auto self = weak.lock();
            if (!self) { return; }
            std::lock_guard guard(state->dispatch);
            // A successful accept can already be queued when close cancels the listener.
            if (!state->acceptor.is_open()) { return; }

            if (!ec)
            {
                acceptedSocket_.swap(Socket(peer.release()));
                acceptedRemoteEndpoint_ = Endpoint(*remote.data());
            }
            acceptCompleteCallback_(*this, ErrorCode::FromWin32Error(ec.value()));
        });
    return ErrorCode::Success();
}
