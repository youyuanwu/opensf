// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class ResolvedServicePartitionWrapper
    {
        DENY_COPY(ResolvedServicePartitionWrapper)

    public:
        ResolvedServicePartitionWrapper() {}

        ResolvedServicePartitionWrapper(
            std::wstring &&serviceName_,
            ServiceModel::ServicePartitionInformation &&partitionInfo,
            std::vector<ServiceEndpointInformationWrapper> &&endpoints,
            std::wstring &&version);

        ResolvedServicePartitionWrapper const& operator = (ResolvedServicePartitionWrapper &&other);

        __declspec(property(get=get_Version)) std::wstring &Version;
        std::wstring & get_Version() { return version_; }

    private:
        std::wstring serviceName_;
        ServiceModel::ServicePartitionInformation partitionInfo_;
        std::vector<ServiceEndpointInformationWrapper> endpoints_;
        std::wstring version_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", &ResolvedServicePartitionWrapper::serviceName_,
            "PartitionInformation", &ResolvedServicePartitionWrapper::partitionInfo_,
            "Endpoints", &ResolvedServicePartitionWrapper::endpoints_,
            "Version", &ResolvedServicePartitionWrapper::version_};
    };
}
