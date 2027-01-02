// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Transport/BufferTypes.h"
#include "Transport/TcpFrameHeader.h"
#include "Transport/TcpReceiveBuffer.h"
#include "Transport/TcpSendBuffer.h"
#include "Transport/TcpBufferFactory.h"
#include "Transport/LTBufferFactory.h"

import std;

using namespace Transport;
using namespace Common;

bool IBufferFactory::SupportsSscFraming(bool peerMode) const
{
    return typeid(*this) == typeid(TcpBufferFactory) || (peerMode && typeid(*this) == typeid(LTBufferFactory));
}

std::unique_ptr<SendBuffer> TcpBufferFactory::CreateSendBuffer(TcpConnection* connection)
{
    return std::make_unique<TcpSendBuffer>(connection);
}

std::unique_ptr<ReceiveBuffer> TcpBufferFactory::CreateReceiveBuffer(TcpConnection* connection)
{
    return std::make_unique<TcpReceiveBuffer>(connection);
}
