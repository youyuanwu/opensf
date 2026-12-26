// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <set>
#include "Common/GlobalFwd.h"
#include "Common/macro.h"
#include "ServiceModel/federation/NodeId.h"
#include "ServiceType.h"

import std;
import opensf.common.formatting;

using namespace std;
using namespace Common;
using namespace Reliability::LoadBalancingComponent;

ServiceType::ServiceType(ServiceTypeDescription && desc)
    : serviceTypeDesc_(move(desc))
{
}

ServiceType::ServiceType(ServiceType && other)
    : serviceTypeDesc_(move(other.serviceTypeDesc_))
{
}

bool ServiceType::UpdateDescription(ServiceTypeDescription && desc)
{
    if (serviceTypeDesc_ != desc)
    {
        serviceTypeDesc_ = move(desc);
        return true;
    }
    else
    {
        return false;
    }
}

void ServiceType::WriteTo(TextWriter& writer, FormatOptions const&) const
{
    writer.Write("{0}", serviceTypeDesc_);
}
