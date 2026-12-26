// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/PublicFabricTypes.h"
#include <FabricRuntime.h>
#include "Common/ComPointer.h"
#include "Common/ErrorCode.h"
#include "Common/Guid.h"
#include "Hosting2/ComProxyStatelessServiceFactory.h"

import std;

using namespace std;
using namespace Common;
using namespace Hosting2;

ErrorCode ComProxyStatelessServiceFactory::CreateInstance(
    wstring const & serviceType, 
    wstring const & serviceName, 
    vector<::byte> const & initializationData,
    Guid const & partitionId,
    const FABRIC_INSTANCE_ID instanceId, 
    __out ComPointer<IFabricStatelessServiceInstance> & service)
{
    HRESULT hr;
    ComPointer<IFabricStatelessServiceInstance> comService;

    hr = factory_->CreateInstance(
        serviceType.c_str(),
        serviceName.c_str(),
        (ULONG)initializationData.size(),
        initializationData.data(),
        partitionId.AsGUID(),
        instanceId,
        comService.InitializationAddress());

    if(SUCCEEDED(hr))
    {
        ASSERT_IFNOT(comService, "Instance create returned a null service.");

        service = comService;
    }
        
    return ErrorCode::FromHResult(hr, true);
}
