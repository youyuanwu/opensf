// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Naming
{
    class StartNodeRequestMessageBody : public ServiceModel::ClientServerMessageBody
    {
    public:
        StartNodeRequestMessageBody();

        StartNodeRequestMessageBody(
            std::wstring && nodeName,
            std::uint64_t instanceId,
            std::wstring && ipAddressOrFQDN,
            std::uint32_t clusterConnectionPort);

        StartNodeRequestMessageBody(
            std::wstring const & nodeName,
            std::uint64_t instanceId,
            std::wstring const & ipAddressOrFQDN,
            std::uint32_t clusterConnectionPort);

        StartNodeRequestMessageBody(StartNodeRequestMessageBody && other);

        StartNodeRequestMessageBody & operator=(StartNodeRequestMessageBody && other);

        __declspec(property(get=get_NodeName)) std::wstring const & NodeName;
        std::wstring const & get_NodeName() const { return nodeName_; }

        __declspec(property(get=get_InstanceId)) std::uint64_t  InstanceId;
        std::uint64_t const get_InstanceId() const { return instanceId_; }

        __declspec(property(get=get_IpAddressOrFQDN)) std::wstring const & IpAddressOrFQDN;
        std::wstring const & get_IpAddressOrFQDN() const { return ipAddressOrFQDN_; }

        __declspec(property(get=get_ClusterConnectionPort)) std::uint32_t const & ClusterConnectionPort;
        std::uint32_t const & get_ClusterConnectionPort() const { return clusterConnectionPort_; }

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
        {
           w.Write("Node = {0}:{1} IpAddressOrFQDN = {2} ClusterConnectionPort = {3}", nodeName_, instanceId_, ipAddressOrFQDN_, clusterConnectionPort_);
        }

        FABRIC_FIELDS_04(nodeName_, instanceId_, ipAddressOrFQDN_, clusterConnectionPort_);

    private:
        std::wstring nodeName_;
        std::uint64_t instanceId_;
        std::wstring ipAddressOrFQDN_;
        std::uint32_t clusterConnectionPort_;
    };
}

