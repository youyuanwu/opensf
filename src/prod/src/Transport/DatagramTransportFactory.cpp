// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Atomics.h"
#include "Common/ComponentRoot.h"
#include "Common/FabricComponent.h"
#include "Common/RootedObject.h"
#include "Common/Socket.h"
#include "Common/Timer.h"
#include "Common/Utility.h"
#include "Transport/DatagramTypes.h"
#include "Transport/TransportConfig.h"
#include "Transport/IBufferFactory.h"
#include "Transport/TcpBufferFactory.h"
#include "Transport/IListenSocket.h"
#include "Transport/TcpTransportUtility.h"
#include "Transport/TcpDatagramTransport.h"
#include "Transport/UnreliableTransport.h"

import std;
import opensf.common.strings;
import opensf.transport.memory;

using namespace Transport;
using namespace Common;
using namespace std;

IDatagramTransportSPtr DatagramTransportFactory::CreateTcp(
    wstring const & address,
    wstring const & id,
    wstring const & owner)
{
    if (TransportConfig::GetConfig().InMemoryTransportEnabled)
    {
        return CreateMem(address, id);
    }

    return TcpDatagramTransport::Create(address, id, owner);
}

IDatagramTransportSPtr DatagramTransportFactory::CreateTcpClient(wstring const & id, wstring const & owner)
{
    if (TransportConfig::GetConfig().InMemoryTransportEnabled)
    {
        return CreateMem(L"", id);
    }

    return TcpDatagramTransport::CreateClient(id, owner);
}

IDatagramTransportSPtr DatagramTransportFactory::CreateMem(wstring const & name, wstring const & id)
{
    wstring address;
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
    return make_shared<UnreliableTransport>(root, innerTransport);
}
