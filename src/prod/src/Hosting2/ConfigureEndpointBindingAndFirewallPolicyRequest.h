// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/Win32Types.h"

namespace Hosting2
{
    class ConfigureEndpointBindingAndFirewallPolicyRequest : public Serialization::FabricSerializable
    {
    public:
        ConfigureEndpointBindingAndFirewallPolicyRequest();
        ConfigureEndpointBindingAndFirewallPolicyRequest(
            std::wstring const & nodeId,
            std::wstring const & servicePackageId,
            std::vector<EndpointCertificateBinding> const & endpointCertBindings,
            bool cleanup,
            bool cleanupFirewallPolicy,
            std::vector<Common::Win32Long> const & firewallPorts,
            std::uint64_t nodeInstanceId);

        __declspec(property(get = get_NodeId)) std::wstring const & NodeId;
        std::wstring const & get_NodeId() const { return nodeId_; }

        __declspec(property(get = get_ServicePackageId)) std::wstring const & ServicePackageId;
        std::wstring const & get_ServicePackageId() const { return servicePackageId_; }

        __declspec(property(get=get_EndpointCertificateBindings)) std::vector<EndpointCertificateBinding> const & EndpointCertificateBindings;
        std::vector<EndpointCertificateBinding> const & get_EndpointCertificateBindings() const { return endpointCertBindings_; }

        __declspec(property(get = get_Cleanup)) bool Cleanup;
        bool get_Cleanup() const { return cleanup_; }

        __declspec(property(get = get_CleanupFirewallPolicy)) bool CleanupFirewallPolicy;
        bool get_CleanupFirewallPolicy() const { return cleanupFirewallPolicy_; }

        __declspec(property(get = get_FirewallPorts)) std::vector<Common::Win32Long> FirewallPorts;
        std::vector<Common::Win32Long> get_FirewallPorts() const { return firewallPorts_; }

        __declspec(property(get = get_NodeInstanceId)) std::uint64_t NodeInstanceId;
        std::uint64_t get_NodeInstanceId() const { return nodeInstanceId_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_07(nodeId_, servicePackageId_, endpointCertBindings_, cleanup_, cleanupFirewallPolicy_, firewallPorts_, nodeInstanceId_);

    private:
        std::wstring nodeId_;
        std::wstring servicePackageId_;
        std::vector<EndpointCertificateBinding> endpointCertBindings_;
        bool cleanup_;
        bool cleanupFirewallPolicy_;
        std::vector<Common::Win32Long> firewallPorts_;
        std::uint64_t nodeInstanceId_;
    };
}
