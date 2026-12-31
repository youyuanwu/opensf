// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/Win32Types.h"

namespace Hosting2
{
    class FirewallSecurityProvider : 
        public Common::RootedObject,
        public Common::FabricComponent,
        private Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        DENY_COPY(FirewallSecurityProvider)

    public:
        FirewallSecurityProvider(
            Common::ComponentRoot const & root);
        virtual ~FirewallSecurityProvider();

        Common::ErrorCode ConfigurePortFirewallPolicy(
            std::wstring const & policyName,
            std::vector<Common::Win32Long> ports,
            std::uint64_t nodeInstanceId);

        Common::ErrorCode RemoveFirewallRule(
            std::wstring const & policyName,
            std::vector<Common::Win32Long> const& ports,
            std::uint64_t nodeInstanceId);

#if !defined(PLATFORM_UNIX)
        static ErrorCode FirewallSecurityProvider::AddLocalNatFirewallRule(
            wstring const & localAddress,
            wstring const & remoteAddress);

        static ErrorCode FirewallSecurityProvider::RemoveLocalNatFirewallRule();
#endif // !defined(PLATFORM_UNIX)

    protected:
        virtual Common::ErrorCode OnOpen();
        virtual Common::ErrorCode OnClose();
        virtual void OnAbort();

    private:
#if defined(PLATFORM_UNIX)
        HRESULT AddRule(
            std::wstring const & ruleName,
            std::wstring const & ruleDescription,
            std::int32_t currentProfileBitMask,
            std::int32_t protocol,
            std::int32_t port,
            bool outgoing);

        Common::ErrorCode CleanupRulesForAllProfiles(std::wstring const & policyName, std::vector<Common::Win32Long> const& ports, std::uint64_t nodeInstanceId);
#else
        HRESULT AddRule(
            Microsoft::WRL::ComPtr<INetFwRules> rules,
            std::wstring const & ruleName,
            std::wstring const & ruleDescription,
            std::int32_t currentProfileBitMask,
            std::int32_t protocol,
            std::int32_t port,
            bool outgoing);

        Common::ErrorCode CleanupRulesForAllProfiles(std::wstring const & policyName, Microsoft::WRL::ComPtr<INetFwRules> rules, vector<Common::Win32Long> const& ports, std::uint64_t nodeInstanceId);
#endif

        static std::wstring GetFirewallRuleName(
            std::wstring const & policyName,
            bool outgoing,
            std::int32_t profileType,
            std::int32_t protocol,
            std::int32_t port,
            std::uint64_t nodeInstanceId);

        Common::ErrorCode ConfigurePortFirewallPolicyInternal(
            std::wstring const & policyName,
            std::vector<Common::Win32Long> ports,
            std::uint64_t nodeInstanceId,
            bool isComInitialized);

        Common::ErrorCode RemoveFirewallRuleInternal(
            std::wstring const & policyName,
            std::vector<Common::Win32Long> const& ports,
            std::uint64_t nodeInstanceId,
            bool isComInitialized);

#if !defined(PLATFORM_UNIX)
        static HRESULT FirewallSecurityProvider::AddRuleWithLocalAddress(
            Microsoft::WRL::ComPtr<INetFwRules> pFwRules,
            wstring const & policyName,
            wstring const & ruleDescription,
            wstring const & localAddress,
            wstring const & remoteAddress,
            bool outgoing);
#endif // !defined(PLATFORM_UNIX)

    private:
        std::vector<Common::Win32Long> allprotocols_;
        std::vector<Common::Win32Long> profilesEnabled_;

    };
}
