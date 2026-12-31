// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "ServiceModel/ServicePackageIdentifier.h"
#include "ServicePackage.h"

import std;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

GlobalWString const ServicePackage::FormatHeader = make_global<std::wstring>(L"Service package");

ServicePackage::ServicePackage(ServicePackageDescription && description)
    :description_(std::move(description))
{
}

ServicePackage::ServicePackage(ServicePackage && other)
    : description_(std::move(other.description_)),
    services_(std::move(other.services_))
{
}

bool Reliability::LoadBalancingComponent::ServicePackage::UpdateDescription(ServicePackageDescription && description)
{
    if (description_ != description)
    {
        description_ = std::move(description);
        return true;
    }

    return false;
}


