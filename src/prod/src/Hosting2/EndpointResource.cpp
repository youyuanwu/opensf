// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/ErrorCode.h"
#include "Common/FabricSerialization.h"
#include "Common/TextWriter.h"
#include "ServiceModel/GrantAccessType.h"
#include "Hosting2/HostingPointers.h"
#include "Hosting2/SecurityPrincipalInformation.h"
#include "ServiceModel/ManifestTypes.h"
#include "Hosting2/EnvironmentResource.h"
#include "Hosting2/EndpointResource.h"

import std;
import opensf.common.formatting;

using namespace std;
using namespace Common;
using namespace Hosting2;
using namespace ServiceModel;

EndpointResource::EndpointResource(
    EndpointDescription const & endpointDescription,
    EndpointBindingPolicyDescription const & endpointBindingPolicy) 
    : endpointDescription_(endpointDescription),
    endpointBindingPolicy_(endpointBindingPolicy)
{
}

EndpointResource::~EndpointResource()
{
}

void EndpointResource::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("Endpoint { ");
    w.Write("Description = {0}, ", this->endpointDescription_);
    w.Write("EndpointBindingPolicy = {0}", this->endpointBindingPolicy_);
    w.Write("AccessEntries = ");
    for(auto it = AccessEntries.cbegin(); it != AccessEntries.cend(); ++it)
    {
        w.Write("[{0}:{1}],", it->PrincipalInfo->Name, it->AccessType);
    }
    w.Write("}");
}
