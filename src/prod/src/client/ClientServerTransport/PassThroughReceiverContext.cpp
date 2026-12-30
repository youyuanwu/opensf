// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
#include "ClientTransportDeclarations.h"

import std;
import opensf.common.tracing;

namespace Client
{
    using namespace Transport;

    void PassThroughReceiverContext::Reply(MessageUPtr& reply, TransportPriority::Enum) const
    {
        transport_.FinishNotification(internalContext_, reply);
    }
}
