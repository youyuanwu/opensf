// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsNetworkTypes.h"
#include "UdpListener.h"
#include "UdpReadOp.h"
#include "UdpWriteOp.h"

import std;

using namespace DNS;

/*static*/
void UdpListener::Create(
    __out UdpListener::SPtr& spServer,
    __in KAllocator& allocator,
    __in const IDnsTracer::SPtr& spTracer,
    __in const INetIoManager::SPtr& spManager,
    asio::io_context& context,
    __in bool fEnableSocketAddressReuse
)
{
    spServer = _new(TAG, allocator) UdpListener(spTracer, spManager, context, fEnableSocketAddressReuse);
    KInvariant(spServer != nullptr);
}

UdpListener::UdpListener(
    __in const IDnsTracer::SPtr& spTracer,
    __in const INetIoManager::SPtr& spManager,
    asio::io_context& context,
    __in bool fEnableSocketAddressReuse
) : _spManager(spManager),
    _spTracer(spTracer),
    _port(0),
    _socket(context),
    _ioRegistrationContext(0),
    _fEnableSocketAddressReuse(fEnableSocketAddressReuse)
{
}

UdpListener::~UdpListener()
{
    Tracer().Trace(DnsTraceLevel_Noise, "Destructing DNS UdpListener.");
}


//***************************************
// BEGIN KAsyncContext region
//***************************************

void UdpListener::OnStart()
{
}

void UdpListener::OnCancel()
{
    Tracer().Trace(DnsTraceLevel_Info, "DNS UdpListener OnCancel called.");

#if defined(PLATFORM_UNIX)
    _spManager->UnregisterSocket(_socket.native_handle());
#else
    Cleanup();
#endif

    Complete(STATUS_CANCELLED);
}

void UdpListener::OnCompleted()
{
    Tracer().Trace(DnsTraceLevel_Info, "DNS UdpListener OnCompleted called.");

#if !defined(PLATFORM_UNIX)
    if (_ioRegistrationContext != 0)
    {
        GetThisAllocator().GetKtlSystem().DefaultThreadPool().UnregisterIoCompletionCallback(_ioRegistrationContext);
        _ioRegistrationContext = 0;
    }
#else
    // Children borrow the descriptor until their completions have drained.
    Cleanup();
#endif

    _closeCallback(STATUS_SUCCESS);
}

//***************************************
// END KAsyncContext region
//***************************************

bool UdpListener::StartListener(
    __in_opt KAsyncContextBase* const parent,
    __inout USHORT& port,
    __in UdpListenerCallback completionCallback
)
{
    _closeCallback = completionCallback;

    Reuse();

    using asio::ip::udp;
    udp::socket socket(_socket.get_executor());
    std::error_code error;
    socket.open(udp::v4(), error);
    if (!error && _fEnableSocketAddressReuse)
    {
        socket.set_option(udp::socket::reuse_address(true), error);
    }
#if defined(PLATFORM_UNIX)
    if (!error) { socket.non_blocking(true, error); }
#endif
    if (!error) { socket.bind(udp::endpoint(udp::v4(), port), error); }
    udp::endpoint local;
    if (!error) { local = socket.local_endpoint(error); }
    if (error)
    {
        Tracer().Trace(DnsTraceLevel_Warning, "DNS UdpListener, failed to open listener, error {0}", error.value());
        return false;
    }

#if defined(PLATFORM_UNIX)
    if (!_spManager->RegisterSocket(socket.native_handle())) { return false; }
#else
    // Overlap
    GetThisAllocator().GetKtlSystem().DefaultThreadPool().RegisterIoCompletionCallback(
        HANDLE(socket.native_handle()),
        UdpListener::Raw_IOCP_Completion,
        nullptr,
        &_ioRegistrationContext
    );
#endif

    port = local.port();
    _port = port;
    _socket = std::move(socket);
    Start(parent, nullptr);

    Tracer().Trace(DnsTraceLevel_Noise, "DNS UdpListener StartListener");

    return true;
}

bool UdpListener::CloseAsync()
{
    Tracer().Trace(DnsTraceLevel_Noise, "DNS UdpListener CloseAsync");

    if (Status() == STATUS_PENDING)
    {
        Cancel();
        return true;
    }

    return false;
}

void UdpListener::ReadAsync(
    __out KBuffer& buffer,
    __out ISocketAddress& addressFrom,
    __in UdpReadOpCompletedCallback readCompletionCallback,
    __in ULONG timeoutInMs
)
{
    UdpReadOp::SPtr spReadOp;
    UdpReadOp::Create(/*out*/spReadOp, GetThisAllocator(), _socket.native_handle(), *_spManager);
    spReadOp->StartRead(this/*parent*/, buffer, addressFrom, readCompletionCallback, timeoutInMs);
}

void UdpListener::WriteAsync(
    __in KBuffer& buffer,
    __in ULONG numberOfBytesToWrite,
    __in ISocketAddress& addressTo,
    __in UdpWriteOpCompletedCallback writeCompletionCallback
)
{
    UdpWriteOp::SPtr spWriteOp;
    UdpWriteOp::Create(/*out*/spWriteOp, GetThisAllocator(), _socket.native_handle(), *_spManager);

    spWriteOp->StartWrite(this/*parent*/, buffer, numberOfBytesToWrite, addressTo, writeCompletionCallback);
}

void UdpListener::Cleanup()
{
    std::error_code error;
    _socket.close(error);
    if (error)
    {
        Tracer().Trace(DnsTraceLevel_Noise, "UdpListener failed to close the socket cleanly, error {0}", error.value());
    }
}

/*static*/
void UdpListener::Raw_IOCP_Completion(
    __in_opt void* pContext,
    __inout OVERLAPPED* pOverlapped,
    __in ULONG status,
    __in ULONG bytesTransferred
)
{
    UNREFERENCED_PARAMETER(pContext);

    UDP_OVERLAPPED* pUdpOverlapped = static_cast<UDP_OVERLAPPED*>(pOverlapped);
    pUdpOverlapped->_pOverlapOp->IOCP_Completion(status, bytesTransferred);
}
