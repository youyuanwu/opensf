// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceGroup.Public.h"
#include "ServiceGroup.Runtime.h"
#include "ServiceGroup.InternalPublic.h"

import std;

using namespace ServiceGroup;

HRESULT CreateServiceGroupFactoryBuilder(/* [in] */ IFabricCodePackageActivationContext * activationContext, /* [out] */ IFabricServiceGroupFactoryBuilder ** builder)
{
    if (NULL == builder)
    {
        return E_POINTER;
    }

    CServiceGroupFactoryBuilder* factoryBuilder = new (std::nothrow) CServiceGroupFactoryBuilder(activationContext);
    if (NULL == factoryBuilder)
    {
        return E_OUTOFMEMORY;
    }

    *builder = factoryBuilder;
    return S_OK;
}

