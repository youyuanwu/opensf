// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.servicemodel.naming;
 
using namespace Naming;
using namespace Common;
using namespace Reliability;
using namespace ServiceModel;

ResolvedServicePartitionWrapper::ResolvedServicePartitionWrapper(
    std::wstring &&serviceName,
    ServicePartitionInformation &&partitionInfo,
    std::vector<ServiceEndpointInformationWrapper> &&endpoints,
    std::wstring &&version)
    : serviceName_(std::move(serviceName))
    , partitionInfo_(std::move(partitionInfo))
    , endpoints_(std::move(endpoints))
    , version_(std::move(version))
{
}

ResolvedServicePartitionWrapper const& ResolvedServicePartitionWrapper::operator = (ResolvedServicePartitionWrapper &&other)
{
    if (this != &other)
    {
        serviceName_ = std::move(other.serviceName_);
        partitionInfo_ = std::move(other.partitionInfo_);
        version_ = std::move(other.version_);
        endpoints_ = std::move(other.endpoints_);
    }

    return *this;
}
