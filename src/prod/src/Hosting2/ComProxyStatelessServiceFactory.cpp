// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"
#include "Common/Guid.h"
#include "Common/Win32Types.h"

import std;
import opensf.common.error;
import opensf.fabrictypes;
import opensf.hosting.com;

using namespace std;
using namespace Common;
using namespace Hosting2;

ErrorCode ComProxyStatelessServiceFactory::CreateInstance(
    wstring const & serviceType, 
    wstring const & serviceName, 
    vector<std::uint8_t> const & initializationData,
    Guid const & partitionId,
    const FABRIC_INSTANCE_ID instanceId, 
    /* [out] */ ComPointer<IFabricStatelessServiceInstance> & service)
{
    ComPointer<IFabricStatelessServiceInstance> comService;

    auto hr = factory_->CreateInstance(
        serviceType.c_str(),
        serviceName.c_str(),
        static_cast<Win32ULong>(initializationData.size()),
        initializationData.data(),
        partitionId.AsGUID(),
        instanceId,
        comService.InitializationAddress());

    if (hr >= 0)
    {
        ASSERT_IFNOT(comService, "Instance create returned a null service.");

        service = comService;
    }
        
    return ErrorCode::FromHResult(hr, true);
}
