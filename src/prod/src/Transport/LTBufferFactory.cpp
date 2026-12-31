// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
#include "Transport/BufferTypes.h"
#include "Transport/LTFrameHeader.h"
#include "Transport/LTMessageHeader.h"
#include "Transport/LTReceiveBuffer.h"
#include "Transport/LTSendBuffer.h"
#include "Transport/LTBufferFactory.h"

import std;

using namespace Transport;
using namespace Common;

LTBufferFactory::~LTBufferFactory()
{
}

std::unique_ptr<SendBuffer> LTBufferFactory::CreateSendBuffer(TcpConnection* connection)
{
    return std::make_unique<LTSendBuffer>(connection);
}

std::unique_ptr<ReceiveBuffer> LTBufferFactory::CreateReceiveBuffer(TcpConnection* connection)
{
    return std::make_unique<LTReceiveBuffer>(connection);
}
