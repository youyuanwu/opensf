// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsNetworkTypes.h"
#include "UdpWriteOp.h"

import std;

using namespace DNS;

/*static*/
void UdpWriteOp::Create(
    /* [out] */ UdpWriteOp::SPtr& spWriteOp,
    /* [in] */ KAllocator& allocator,
    /* [in] */ UdpHandle socket,
    /* [in] */ INetIoManager& netIoManager
)
{
    spWriteOp = _new(TAG, allocator) UdpWriteOp(socket, netIoManager);
    KInvariant(spWriteOp != nullptr);
}

UdpWriteOp::UdpWriteOp(
    /* [in] */ UdpHandle socket,
    /* [in] */ INetIoManager& netIoManager
) : _socket(socket),
_netIoManager(netIoManager),
_numberOfBytesToWrite(0),
_bytesTransferred(0)
{
}

UdpWriteOp::~UdpWriteOp()
{
}

void UdpWriteOp::StartWrite(
    /* [in][optional] */ KAsyncContextBase* const parent,
    /* [in] */ KBuffer& buffer,
    /* [in] */ std::uint32_t numberOfBytesToWrite,
    /* [in] */ ISocketAddress& address,
    /* [in] */ UdpWriteOpCompletedCallback callback
)
{
    _bytesTransferred = 0;
    _callback = callback;
    _spBuffer = &buffer;
    _numberOfBytesToWrite = numberOfBytesToWrite;
    _spAddress = &address;

    Start(parent, nullptr/*callback*/);
}

void UdpWriteOp::OnStart()
{
    int res = 0;

#if !defined(PLATFORM_UNIX)
    _wsaBuf.len = min(_numberOfBytesToWrite, _spBuffer->QuerySize());
    _wsaBuf.buf = static_cast<PCHAR>(_spBuffer->GetBuffer());

    DWORD dwFlags = 0;
    res = WSASendTo(
        _socket,
        &_wsaBuf,
        1,
        &_bytesTransferred,
        dwFlags,
        reinterpret_cast<SOCKADDR*>(_spAddress->Address()),
        _spAddress->Size(),
        &_olap,
        NULL // Completion routine; not used for IOCP
    );

    if ((res == 0) || ((res = WSAGetLastError()) == WSA_IO_PENDING))
    {
        return;
    }
#else
    res = _netIoManager.WriteAsync(
        _socket,
        *_spBuffer,
        _numberOfBytesToWrite,
        *_spAddress,
        *this,
        /*out*/_bytesTransferred
    );

    if ((res == 0) || (res == WSA_IO_PENDING))
    {
        return;
    }
#endif

    Complete(res);
}

void UdpWriteOp::OnCompleted()
{
    _callback(Status(), _bytesTransferred);
}

void UdpWriteOp::IOCP_Completion(
    /* [in] */ std::uint32_t status,
    /* [in] */ std::uint32_t bytesTransferred
)
{
    _bytesTransferred = bytesTransferred;
    Complete(status);
}
