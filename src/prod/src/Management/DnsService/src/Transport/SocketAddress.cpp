// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsNetworkTypes.h"
#include "SocketAddress.h"

import std;

using namespace DNS;

void DNS::CreateSocketAddress(
    ISocketAddress::SPtr& spAddress,
    KAllocator& allocator
)
{
    SocketAddress::SPtr sp;
    SocketAddress::Create(/*out*/sp, allocator);

    spAddress = sp.RawPtr();
}

void DNS::CreateSocketAddress(
    ISocketAddress::SPtr& spAddress,
    KAllocator& allocator,
    ULONG address,
    USHORT port
)
{
    SocketAddress::SPtr sp;
    SocketAddress::Create(/*out*/sp, allocator);

    sp->Set(address, port);

    spAddress = sp.RawPtr();
}

/*static*/
void SocketAddress::Create(
    SocketAddress::SPtr& spAddress,
    KAllocator& allocator
)
{
    spAddress = _new(TAG, allocator) SocketAddress();
    KInvariant(spAddress != nullptr);
}

SocketAddress::SocketAddress() : _size(static_cast<socklen_t>(_address.capacity()))
{
}

SocketAddress::~SocketAddress()
{
}

void SocketAddress::Set(
    ULONG address,
    USHORT port
)
{
    // The existing DNS interface supplies both fields in network byte order.
    _address = asio::ip::udp::endpoint(asio::ip::address_v4(ntohl(address)), ntohs(port));
    _size = static_cast<socklen_t>(_address.size());
}
