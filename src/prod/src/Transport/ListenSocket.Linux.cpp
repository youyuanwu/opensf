// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cerrno>
#include "Transport/ComponentImports.h"
#include "Transport/EventTypes.h"
#include "Transport/TransportConfig.h"

import std;
import opensf.asio;
import opensf.common.tracing;
import opensf.transport.endpoints;

using namespace Transport;
using namespace Common;
using asio::ip::tcp;

static const StringLiteral TraceType("ListenSocket");

namespace
{
    struct AcceptService
    {
        asio::io_context context;
        decltype(asio::make_work_guard(context)) work = asio::make_work_guard(context);
        std::thread worker{[this] { context.run(); }};
    };
}

struct ListenSocket::AcceptState
{
    explicit AcceptState(asio::io_context & context) : acceptor(context) {}

    tcp::acceptor acceptor;
    tcp::endpoint remote;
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

    error = listenSocket_.SetSocketOption(SOL_SOCKET, SO_REUSEADDR, 1);
    if (!error.IsSuccess())
    {
         WriteError(
            TraceType, traceId_,
            "failed to enable SO_REUSEADDR: {0}", 
            error);
    }
 
    error = Bind();
    if (!error.IsSuccess())
    {
        if (error.IsErrno(EADDRINUSE))
        {
            WriteWarning(
                    TraceType, traceId_,
                    "failed to bind on {0}, already in use by {1}",
                    listenEndpoint_.ToString(),
                    TestPortHelper::GetTcpPortOwnerInfo(listenEndpoint_.get_Port()));

            error = ErrorCodeValue::AddressAlreadyInUse;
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

    static auto service = make_global<AcceptService>();
    accept_ = std::make_shared<AcceptState>(service->context);
    std::error_code ec;
    accept_->acceptor.assign(listenEndpoint_.IsIPv6() ? tcp::v6() : tcp::v4(), listenSocket_.GetHandle(), ec);
    if (ec) { return ErrorCode::FromErrno(ec.value()); }
    listenSocket_.DetachHandle();
    return ErrorCode::Success();
}

ErrorCode ListenSocket::OnClose()
{
    if (!listenSocket_.closed()) { return listenSocket_.Close(SocketShutdown::None); }
    if (!accept_) { return ErrorCode::Success(); }

    // Drain a running callback, including when Stop is called by the callback itself.
    std::lock_guard guard(accept_->dispatch);
    std::error_code ec;
    accept_->acceptor.close(ec);
    return ErrorCode::FromErrno(ec.value());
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
    accept_->acceptor.async_accept(accept_->remote,
        [this, weak = weak_from_this(), state = accept_](std::error_code ec, tcp::socket peer)
        {
            auto self = weak.lock();
            if (!self) { return; }
            std::lock_guard guard(state->dispatch);
            // A successful accept can already be queued when close cancels the listener.
            if (!state->acceptor.is_open()) { return; }

            if (!ec) { peer.non_blocking(true, ec); }
            if (!ec)
            {
                auto handle = peer.release(ec);
                if (!ec)
                {
                    acceptedSocket_.swap(Socket(handle));
                    acceptedRemoteEndpoint_ = Endpoint(*state->remote.data());
                }
            }
            acceptCompleteCallback_(*this, ErrorCode::FromErrno(ec.value()));
        });
    return ErrorCode::Success();
}
