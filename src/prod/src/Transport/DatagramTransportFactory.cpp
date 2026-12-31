// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Transport/TcpTransportTypes.h"
#include "Transport/UnreliableTransport.h"

import std;
import opensf.common.strings;
import opensf.transport.memory;

using namespace Transport;
using namespace Common;

IDatagramTransportSPtr DatagramTransportFactory::CreateTcp(
    std::wstring const & address,
    std::wstring const & id,
    std::wstring const & owner)
{
    if (TransportConfig::GetConfig().InMemoryTransportEnabled)
    {
        return CreateMem(address, id);
    }

    return TcpDatagramTransport::Create(address, id, owner);
}

IDatagramTransportSPtr DatagramTransportFactory::CreateTcpClient(std::wstring const & id, std::wstring const & owner)
{
    if (TransportConfig::GetConfig().InMemoryTransportEnabled)
    {
        return CreateMem(L"", id);
    }

    return TcpDatagramTransport::CreateClient(id, owner);
}

IDatagramTransportSPtr DatagramTransportFactory::CreateMem(std::wstring const & name, std::wstring const & id)
{
    std::wstring address;
    if (StringUtility::StartsWith(name, L"localhost"))
    {
        address = L"127.0.0.1" + name.substr(9);
    }
    else
    {
        address = name;
    }

    return CreateMemoryTransport(address, id.empty() ? address : id);
}

IDatagramTransportSPtr DatagramTransportFactory::CreateUnreliable(
    ComponentRoot const & root,
    IDatagramTransportSPtr const & innerTransport)
{
    return std::make_shared<UnreliableTransport>(root, innerTransport);
}
