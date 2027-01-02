// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Naming
{
    class ResolvedServicePartitionWrapper
        : public Common::IFabricJsonSerializable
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

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(ServiceModel::Constants::Name, serviceName_);
            fields.Field(ServiceModel::Constants::PartitionInformation, partitionInfo_);
            fields.Field(ServiceModel::Constants::Endpoints, endpoints_);
            fields.Field(ServiceModel::Constants::Version, version_);
        }

    private:
        std::wstring serviceName_;
        ServiceModel::ServicePartitionInformation partitionInfo_;
        std::vector<ServiceEndpointInformationWrapper> endpoints_;
        std::wstring version_;
    };
}
