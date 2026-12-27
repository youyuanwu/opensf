// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/PublicFabricTypes.h"
#include "Common/StopwatchTime.h"
#include "Common/Threadpool.h"
#include "Transport/ISendTarget.h"
#include "ServiceModel/transport/RoleMask.h"

import opensf.transport.headers;

#include "Transport/IConnection.h"

namespace Transport
{
    IConnection::~IConnection()
    {
    }
}
