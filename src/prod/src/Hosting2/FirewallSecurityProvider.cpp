// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentImports.h"
#if defined(PLATFORM_UNIX)
#include <netinet/in.h>
#include <unistd.h>
#else
#include <icftypes.h>
using namespace Microsoft::WRL;
#endif
#include "Hosting2/FirewallSecurityProvider.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Hosting2;

StringLiteral const TraceFirewallSecurityProvider("FirewallSecurityProvider");

const std::wstring LocalNatPolicyName = L"Local_Nat_As_Open";
const std::wstring LocalNatPolicyDescription = L"Dev scenario rule for NAT network for emulating Open Network.";

#if defined(PLATFORM_UNIX)
// Preserve the profile bits used in existing firewall rule names.
constexpr std::int32_t DomainProfile = 1;
constexpr std::int32_t PrivateProfile = 2;
constexpr std::int32_t PublicProfile = 4;
constexpr std::int32_t TcpProtocol = IPPROTO_TCP;
constexpr std::int32_t UdpProtocol = IPPROTO_UDP;
const int IPTABLES_LINE_SIZE = 2048;
static Common::RwLock IptablesOpLock;

static void IptablesOutputSplit(const std::string &str, char delimiter, std::vector<std::string> &tokens)
{
    std::stringstream ss;
    ss.str(str);
    std::string token;
    while (getline(ss, token, delimiter))
    {
        tokens.push_back(token);
    }
}

static HRESULT AddIptablesEntryBase(const std::string &iptables, const std::string &name, int protocol, int port, bool outgoing)
{
    Common::AcquireWriteLock acquire(IptablesOpLock);
    int retryCnt = 20;
    HRESULT status = S_OK;
    do
    {
        std::string addcmd(" -I ");
        addcmd += (outgoing ? "OUTPUT 1 " : "INPUT 1 ");
        addcmd += (protocol == TcpProtocol ? "-p tcp " : "-p udp ");
        addcmd += "--dport " + std::to_string(port) + " ";
        addcmd += "-j ACCEPT ";
        addcmd += "-m comment --comment " + name + " ";
        status = system((iptables + addcmd).c_str());
        if (status)
        {
            retryCnt--;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    } while (status && (retryCnt > 0));
    return status;
}

static HRESULT AddIptablesEntry(const std::string &name, int protocol, int port, bool outgoing)
{
    return AddIptablesEntryBase("iptables", name, protocol, port, outgoing);
}

static HRESULT AddIp6tablesEntry(const std::string &name, int protocol, int port, bool outgoing)
{
    return AddIptablesEntryBase("ip6tables", name, protocol, port, outgoing);
}

static HRESULT RemoveIptablesEntryBase(const std::string &iptables, const std::string &name)
{
    Common::AcquireWriteLock acquire(IptablesOpLock);
    HRESULT hr = S_OK;
    bool found = false;
    bool retry = false;
    int retryCnt = 20;
    do
    {
        if (retry) std::this_thread::sleep_for(std::chrono::milliseconds(100));

        retry = found = false;
        std::string listcmd = iptables + (" -L --line-numbers ");
        FILE *pipe = popen(listcmd.c_str(), "r");
        if (!pipe)
        {
            retry = true;
            retryCnt--;
            hr = errno;
            continue;
        }
        std::vector<std::string> lines;
        char buf[IPTABLES_LINE_SIZE];
        while (fgets(buf, IPTABLES_LINE_SIZE, pipe))
        {
            lines.push_back(std::string(buf));
        }
        hr = pclose(pipe);
        if (hr)
        {
            retry = true;
            retryCnt--;
            continue;
        }

        std::string chainName;
        std::string chainTag("Chain");
        for(std::string line: lines)
        {
            std::vector<std::string> segments;
            IptablesOutputSplit(line, ' ', segments);
            if (!segments.size()) continue;
            if (segments[0].compare(chainTag) == 0)
            {
                chainName = segments[1];
                continue;
            }
            if (line.find(name) != std::string::npos)
            {
                found = true;
                std::string delcmd = iptables + (" -D ");
                delcmd += chainName + " " + segments[0];
                hr = system(delcmd.c_str());
                if (hr)
                {
                    retry = true;
                    retryCnt--;
                    continue;
                }
            }
            if (found) break;
        }
    } while ((found || retry) && (retryCnt > 0));
    return hr;
}

static HRESULT RemoveIptablesEntry(const std::string & name)
{
    return RemoveIptablesEntryBase("iptables", name);
}

HRESULT RemoveIp6tablesEntry(const std::string & name)
{
    return RemoveIptablesEntryBase("ip6tables", name);
}

#else
constexpr std::int32_t DomainProfile = NET_FW_PROFILE2_DOMAIN;
constexpr std::int32_t PrivateProfile = NET_FW_PROFILE2_PRIVATE;
constexpr std::int32_t PublicProfile = NET_FW_PROFILE2_PUBLIC;
constexpr std::int32_t TcpProtocol = NET_FW_IP_PROTOCOL_TCP;
constexpr std::int32_t UdpProtocol = NET_FW_IP_PROTOCOL_UDP;
#endif

FirewallSecurityProvider::FirewallSecurityProvider(
    ComponentRoot const & root)
    :
    profilesEnabled_(),
    RootedObject(root),
    FabricComponent()
{
#if defined(PLATFORM_UNIX)
    auto const & config = SecurityConfig::GetConfig();
    if (!config.DisableFirewallRuleForDomainProfile ||
        !config.DisableFirewallRuleForPublicProfile ||
        !config.DisableFirewallRuleForPrivateProfile)
    {
        profilesEnabled_.push_back(PublicProfile);
    }
#else
    if (!SecurityConfig::GetConfig().DisableFirewallRuleForDomainProfile)
    {
        profilesEnabled_.push_back(DomainProfile);
    }
    if (!SecurityConfig::GetConfig().DisableFirewallRuleForPublicProfile)
    {
        profilesEnabled_.push_back(PublicProfile);
    }
    if (!SecurityConfig::GetConfig().DisableFirewallRuleForPrivateProfile)
    {
        profilesEnabled_.push_back(PrivateProfile);
    }
#endif

    allprotocols_.push_back(TcpProtocol);
    allprotocols_.push_back(UdpProtocol);
}

FirewallSecurityProvider::~FirewallSecurityProvider()
{
}

ErrorCode FirewallSecurityProvider::OnOpen()
{
    WriteNoise(TraceFirewallSecurityProvider, Root.TraceId, "Opening FirewallSecurityProvider");
    return ErrorCode(ErrorCodeValue::Success);
}


ErrorCode FirewallSecurityProvider::OnClose()
{
    WriteNoise(TraceFirewallSecurityProvider, Root.TraceId, "Closing FirewallSecurityProvider");
    return ErrorCode(ErrorCodeValue::Success);
}

void FirewallSecurityProvider::OnAbort()
{
    WriteNoise(TraceFirewallSecurityProvider, Root.TraceId, "Aborting FirewallSecurityProvider.");
}

ErrorCode FirewallSecurityProvider::ConfigurePortFirewallPolicy(
    std::wstring const & policyName,
    std::vector<Common::Win32Long> ports,
    std::uint64_t nodeInstanceId)
{
#ifdef PLATFORM_UNIX
    return ConfigurePortFirewallPolicyInternal(policyName, ports, nodeInstanceId, true);
#else
    //Initalize COM before accessing Firewall api
    auto error = FirewallSecurityProviderHelper::InitializeCOM();
    if (!error.IsSuccess())
    {
        return error;
    }

    error = ConfigurePortFirewallPolicyInternal(policyName, ports, nodeInstanceId, true);

    FirewallSecurityProviderHelper::UninitializeCOM();

    return error;
#endif
}

//This method should perform synchronous operations and COM should be initialize before.
ErrorCode FirewallSecurityProvider::ConfigurePortFirewallPolicyInternal(
    std::wstring const & policyName,
    std::vector<Common::Win32Long> ports,
    std::uint64_t nodeInstanceId,
    bool isComInitialized)
{
    if (this->State.Value != FabricComponentState::Opened)
    {
        WriteInfo(
            TraceFirewallSecurityProvider,
            Root.TraceId,
            "FirewallSecurityProvider cannot open ports for policy '{0}' since provider is not open", policyName);

        return ErrorCode(ErrorCodeValue::OperationFailed);
    }

    HRESULT hr = S_OK;

#if defined(PLATFORM_UNIX)
    auto err = CleanupRulesForAllProfiles(policyName, ports, nodeInstanceId);
    if (!err.IsSuccess())
    {
        WriteInfo(
                TraceFirewallSecurityProvider,
                Root.TraceId,
                "Failed to remove firewall rule, error {0}, rulename", err, policyName);
    }

    std::wstring ruleDescription = wformatString("Rule for WindowsFabric service package {0}", policyName);
    for (auto const& profile : profilesEnabled_)
    {
        if (SUCCEEDED(hr))
        {
            for (auto const& port : ports)
            {
                for (auto const& protocol : allprotocols_)
                {
                    std::wstring firewallRuleName = FirewallSecurityProvider::GetFirewallRuleName(policyName, false, profile, protocol, port, nodeInstanceId);
                    WriteInfo(
                        TraceFirewallSecurityProvider,
                        Root.TraceId,
                        "Adding firewall rule for port: {0} RuleName: {1}", port, firewallRuleName);

                    hr = this->AddRule(firewallRuleName,
                        ruleDescription,
                        profile,
                        protocol,
                        port,
                        false);
                    if (SUCCEEDED(hr))
                    {
                        firewallRuleName = FirewallSecurityProvider::GetFirewallRuleName(policyName, true, profile, protocol, port, nodeInstanceId);

                        WriteInfo(
                            TraceFirewallSecurityProvider,
                            Root.TraceId,
                            "Adding firewall rule for port: {0} RuleName: {1}", port, firewallRuleName);

                        hr = this->AddRule(firewallRuleName,
                            ruleDescription,
                            profile,
                            protocol,
                            port,
                            true);
                    }
                    if (FAILED(hr))
                    {
                        WriteWarning(
                            TraceFirewallSecurityProvider,
                            Root.TraceId,
                            "Failed adding firewall rule for port: {0} RuleName: {1}", port, firewallRuleName);
                        break;
                    }
                    else
                    {
                        WriteInfo(
                            TraceFirewallSecurityProvider,
                            Root.TraceId,
                            "Added firewall rule for port: {0} RuleName: {1}", port, firewallRuleName);
                    }
                }
            }
        }
    }
    return ErrorCode::FromHResult(hr);
#else

    ASSERT_IF(!isComInitialized, "COM should be initialized");

    ComPtr<INetFwPolicy2> fwPolicy;
    ComPtr<INetFwRules> pFwRules;
    std::int32_t currentProfilesBitMask = 0;

    auto error = FirewallSecurityProviderHelper::GetRules(&fwPolicy, &pFwRules);
    if (!error.IsSuccess())
    {
        return error;
    }
    else
    {
        error = CleanupRulesForAllProfiles(policyName, pFwRules, ports, nodeInstanceId);
        if (!error.IsSuccess())
        {
            WriteInfo(
                TraceFirewallSecurityProvider,
                Root.TraceId,
                "Failed to remove firewall rule, error {0}, rulename", error, policyName);
        }
        // Retrieve Current Profiles bitmask
        hr = fwPolicy->get_CurrentProfileTypes(&currentProfilesBitMask);
        if (SUCCEEDED(hr))
        {
            std::wstring ruleDescription = wformatString("Rule for WindowsFabric service package {0}", policyName);
            bool currentUserProfileEnabled = false;
            for (auto const& profile : profilesEnabled_)
            {
                if (SUCCEEDED(hr))
                {
                    for (auto const& port : ports)
                    {
                        for (auto const& protocol : allprotocols_)
                        {
                            std::wstring firewallRuleName = FirewallSecurityProvider::GetFirewallRuleName(policyName, false, profile, protocol, port, nodeInstanceId);

                            WriteInfo(
                                TraceFirewallSecurityProvider,
                                Root.TraceId,
                                "Adding firewall rule {0} for port {1}", firewallRuleName, port);

                            hr = this->AddRule(
                                pFwRules,
                                firewallRuleName,
                                ruleDescription,
                                profile,
                                protocol,
                                port,
                                false);

                            if (SUCCEEDED(hr))
                            {
                                WriteInfo(
                                    TraceFirewallSecurityProvider,
                                    Root.TraceId,
                                    "Added firewall rule {0} port:{1}", firewallRuleName, port);

                                firewallRuleName = FirewallSecurityProvider::GetFirewallRuleName(policyName, true, profile, protocol, port, nodeInstanceId);

                                WriteInfo(
                                    TraceFirewallSecurityProvider,
                                    Root.TraceId,
                                    "Adding firewall rule {0} for port {1}", firewallRuleName, port);

                                hr = this->AddRule(
                                    pFwRules,
                                    firewallRuleName,
                                    ruleDescription,
                                    profile,
                                    protocol,
                                    port,
                                    true);
                            }
                            if (FAILED(hr))
                            {
                                WriteInfo(
                                    TraceFirewallSecurityProvider,
                                    Root.TraceId,
                                    "Failed adding firewall rule for port: {0} RuleName: {1}", port, firewallRuleName);

                                break;
                            }
                            else
                            {
                                WriteInfo(
                                    TraceFirewallSecurityProvider,
                                    Root.TraceId,
                                    "Added firewall rule {0} port:{1}", firewallRuleName, port);
                            }
                        }
                    }
                }

                if (profile & currentProfilesBitMask)
                {
                    currentUserProfileEnabled = true;
                }
            }
            if (!currentUserProfileEnabled)
            {
                WriteWarning(
                    TraceFirewallSecurityProvider,
                    Root.TraceId,
                    "Did not enable firewallpolicy for current profile {0}", currentProfilesBitMask);
            }
        }
        else
        {
            WriteWarning(
                TraceFirewallSecurityProvider,
                Root.TraceId,
                "Failed to get current profile types, hresult {0}", hr);
        }
    }

    return ErrorCode::FromHResult(hr);
#endif    
}

#if defined(PLATFORM_UNIX)
HRESULT FirewallSecurityProvider::AddRule(
    std::wstring const & policyName,
    std::wstring const & ruleDescription,
    std::int32_t currentProfilesBitMask,
    std::int32_t protocol,
    std::int32_t port,
    bool outgoing)
{
    std::string policyNameA = StringUtility::Utf16ToUtf8(policyName);
    HRESULT hr = AddIptablesEntry(policyNameA, protocol, port, outgoing);
    if (FAILED(hr))
    {
        WriteWarning(TraceFirewallSecurityProvider, Root.TraceId, "Failed to add firewall rule (ipv4), hresult {0}", hr);
    }
    else
    {
        hr = AddIp6tablesEntry(policyNameA, protocol, port, outgoing);
        if (FAILED(hr))
        {
            WriteWarning(TraceFirewallSecurityProvider, Root.TraceId, "Failed to add firewall rule (ipv6), hresult {0}", hr);
        }
    }
    return hr;
}
#else
HRESULT FirewallSecurityProvider::AddRule(
    ComPtr<INetFwRules> pFwRules,
    std::wstring const & policyName,
    std::wstring const & ruleDescription,
    std::int32_t currentProfilesBitMask,
    std::int32_t protocol,
    std::int32_t port,
    bool outgoing)
{
    HRESULT hr = S_OK;
    ComPtr<INetFwRule> pFwRule = nullptr;

    hr = CoCreateInstance(
        __uuidof(NetFwRule),
        NULL,
        CLSCTX_INPROC_SERVER,
        __uuidof(INetFwRule),
        (void**)&pFwRule);
    if (SUCCEEDED(hr))
    {

        // Populate the Firewall Rule object
        pFwRule->put_Name((BSTR)policyName.c_str());
        pFwRule->put_Description((BSTR)ruleDescription.c_str());
        pFwRule->put_ApplicationName(nullptr);
        pFwRule->put_Protocol(protocol);
        pFwRule->put_LocalPorts((BSTR)StringUtility::ToWString<unsigned int>(port).c_str());
        if (outgoing)
        {
            pFwRule->put_Direction(NET_FW_RULE_DIR_OUT);
        }
        else
        {
            pFwRule->put_Direction(NET_FW_RULE_DIR_IN);
        }
        pFwRule->put_Grouping((BSTR)FirewallSecurityProviderHelper::firewallGroup_.c_str());
        pFwRule->put_Profiles(currentProfilesBitMask);
        pFwRule->put_Action(NET_FW_ACTION_ALLOW);
        pFwRule->put_Enabled(VARIANT_TRUE);

        // Add the Firewall Rule
        hr = pFwRules->Add(pFwRule.Get());
        if (FAILED(hr))
        {
            WriteWarning(
                TraceFirewallSecurityProvider,
                Root.TraceId,
                "Failed to add firewall rule, hresult {0}", hr);
        }
    }
    else
    {
        WriteWarning(
            TraceFirewallSecurityProvider,
            Root.TraceId,
            "Failed to create firewall rule instance, hresult {0}", hr);
    }
    return hr;
}

ErrorCode FirewallSecurityProvider::AddLocalNatFirewallRule(
    std::wstring const & localAddress,
    std::wstring const & remoteAddress)
{
    if (!HostingConfig::GetConfig().LocalNatIpProviderEnabled)
    {
        WriteWarning(TraceFirewallSecurityProvider,
            "LocalNatIpProviderEnabled must be true to AddLocalNatFirewallRule.");
        return ErrorCodeValue::OperationFailed;
    }
    //Add firewall rule for container to host communication
    auto error = FirewallSecurityProviderHelper::InitializeCOM();
    if (error.IsSuccess())
    {
        Microsoft::WRL::ComPtr<INetFwPolicy2> fwPolicy;
        Microsoft::WRL::ComPtr<INetFwRules> pFwRules;
        error = FirewallSecurityProviderHelper::GetRules(&fwPolicy, &pFwRules);
        if (error.IsSuccess())
        {
            auto hr = FirewallSecurityProvider::AddRuleWithLocalAddress(
                                            pFwRules,
                                            LocalNatPolicyName,
                                            LocalNatPolicyDescription,
                                            localAddress,
                                            remoteAddress,
                                            false);
            return ErrorCode::FromHResult(hr);
        }

        FirewallSecurityProviderHelper::UninitializeCOM();
    }
    return error;
}

HRESULT FirewallSecurityProvider::AddRuleWithLocalAddress(
    ComPtr<INetFwRules> pFwRules,
    std::wstring const & policyName,
    std::wstring const & ruleDescription,
    std::wstring const & localAddress,
    std::wstring const & remoteAddress,
    bool outgoing)
{
    HRESULT hr = S_OK;
    ComPtr<INetFwRule> pFwRule = nullptr;

    hr = CoCreateInstance(
        __uuidof(NetFwRule),
        NULL,
        CLSCTX_INPROC_SERVER,
        __uuidof(INetFwRule),
        (void**)&pFwRule);
    if (SUCCEEDED(hr))
    {

        // Populate the Firewall Rule object
        pFwRule->put_Name((BSTR)policyName.c_str());
        pFwRule->put_Description((BSTR)ruleDescription.c_str());
        pFwRule->put_ApplicationName(nullptr);
        if (outgoing)
        {
            pFwRule->put_Direction(NET_FW_RULE_DIR_OUT);
        }
        else
        {
            pFwRule->put_Direction(NET_FW_RULE_DIR_IN);
        }
        pFwRule->put_Grouping((BSTR)FirewallSecurityProviderHelper::firewallGroup_.c_str());
        pFwRule->put_Action(NET_FW_ACTION_ALLOW);
        pFwRule->put_Enabled(VARIANT_TRUE);
        pFwRule->put_LocalAddresses((BSTR)localAddress.c_str());
        pFwRule->put_RemoteAddresses((BSTR)remoteAddress.c_str());


        // Add the Firewall Rule
        hr = pFwRules->Add(pFwRule.Get());
        if (FAILED(hr))
        {
            WriteWarning(
                TraceFirewallSecurityProvider,
                "Failed to add firewall rule, hresult {0}", hr);
        }
    }
    else
    {
        WriteWarning(
            TraceFirewallSecurityProvider,
            "Failed to create firewall rule instance, hresult {0}", hr);
    }
    return hr;
}

ErrorCode FirewallSecurityProvider::RemoveLocalNatFirewallRule()
{
    if (!HostingConfig::GetConfig().LocalNatIpProviderEnabled)
    {
        WriteWarning(TraceFirewallSecurityProvider,
            "LocalNatIpProviderEnabled must be true to RemoveLocalNatFirewallRule.");
        return ErrorCodeValue::OperationFailed;
    } 
    auto error = FirewallSecurityProviderHelper::InitializeCOM();
    if (error.IsSuccess())
    {
        Microsoft::WRL::ComPtr<INetFwPolicy2> fwPolicy;
        Microsoft::WRL::ComPtr<INetFwRules> pFwRules;
        error = FirewallSecurityProviderHelper::GetRules(&fwPolicy, &pFwRules);
        if (error.IsSuccess())
        {
            HRESULT hr = S_OK;

            WriteInfo(TraceFirewallSecurityProvider,
                "Removing rule {0}", LocalNatPolicyName);

            hr = pFwRules->Remove((BSTR)LocalNatPolicyName.c_str());
            return ErrorCode::FromHResult(hr);
        }
        FirewallSecurityProviderHelper::UninitializeCOM();
    }
    return error;
}
#endif // defined(PLATFORM_UNIX)

ErrorCode FirewallSecurityProvider::RemoveFirewallRule(
    std::wstring const & policyName,
    std::vector<Common::Win32Long> const& ports,
    std::uint64_t nodeInstanceId)
{
#ifdef PLATFORM_UNIX
    return RemoveFirewallRuleInternal(policyName, ports, nodeInstanceId, true);
#else
    //Initalize COM before accessing Firewall api
    auto error = FirewallSecurityProviderHelper::InitializeCOM();
    if (!error.IsSuccess())
    {
        return error;
    }

    error = RemoveFirewallRuleInternal(policyName, ports, nodeInstanceId, true);

    FirewallSecurityProviderHelper::UninitializeCOM();

    return error;
#endif
}

//This method should perform synchronous operations and COM should be initialize before.
ErrorCode FirewallSecurityProvider::RemoveFirewallRuleInternal(
    std::wstring const & policyName,
    std::vector<Common::Win32Long> const& ports,
    std::uint64_t nodeInstanceId,
    bool isComInitialized)
{
    if (this->State.Value != FabricComponentState::Opened)
    {
        WriteInfo(
            TraceFirewallSecurityProvider,
            Root.TraceId,
            "FirewallSecurityProvider cannot remove rule '{0}' since provider is not open", policyName);

        return ErrorCode(ErrorCodeValue::OperationFailed);
    }

#if defined(PLATFORM_UNIX)
    return CleanupRulesForAllProfiles(policyName, ports, nodeInstanceId);
#else

    ASSERT_IF(!isComInitialized, "COM should be initialized");

    ComPtr<INetFwPolicy2> fwPolicy;
    ComPtr<INetFwRules> pFwRules;

    auto error = FirewallSecurityProviderHelper::GetRules(&fwPolicy, &pFwRules);
    if (error.IsSuccess())
    {
        error = CleanupRulesForAllProfiles(policyName, pFwRules, ports, nodeInstanceId);
        WriteTrace(
            error.ToLogLevel(),
            TraceFirewallSecurityProvider,
            Root.TraceId,
            "Removing firewall rules for policy {0} returned error {1} nodeInstanceId {2}", policyName, error, nodeInstanceId);
    }

    return error;
#endif    
}

#if defined(PLATFORM_UNIX)
ErrorCode FirewallSecurityProvider::CleanupRulesForAllProfiles(std::wstring const & policyName, std::vector<Common::Win32Long> const& ports, std::uint64_t nodeInstanceId)
{
    HRESULT hr = S_OK;
    HRESULT last_hr = S_OK;
    for (auto const& profile : profilesEnabled_)
    {
        for (auto const& port : ports)
        {
            for (auto const& protocol : allprotocols_)
            {
                for (int dir = 0; dir <= 1; dir++)
                {
                    std::wstring firewallRuleName = FirewallSecurityProvider::GetFirewallRuleName(policyName, dir, profile, protocol, port, nodeInstanceId);

                    WriteInfo(TraceFirewallSecurityProvider, Root.TraceId,
                        "Removing rule {0}", firewallRuleName);

                    std::string policyNameA = StringUtility::Utf16ToUtf8(firewallRuleName);
                    hr = RemoveIptablesEntry(policyNameA);
                    if (FAILED(hr))
                    {
                        WriteWarning(TraceFirewallSecurityProvider, Root.TraceId,
                            "Failed to remove incoming firewall rule (ipv4), hresult {0} rule {1}", hr, policyName);
                        last_hr = hr;
                    }

                    hr = RemoveIp6tablesEntry(policyNameA);
                    if (FAILED(hr))
                    {
                        WriteWarning(TraceFirewallSecurityProvider, Root.TraceId,
                            "Failed to remove incoming firewall rule (ipv6), hresult {0} rule {1}", hr, policyName);
                        last_hr = hr;
                    }
                }
            }
        }
    }
    return ErrorCode::FromHResult(last_hr);
}
#else
ErrorCode FirewallSecurityProvider::CleanupRulesForAllProfiles(std::wstring const & policyName, ComPtr<INetFwRules> pFwRules, std::vector<Common::Win32Long> const& ports, std::uint64_t nodeInstanceId)
{
    HRESULT hr = S_OK;
    HRESULT last_hr = S_OK;
    for (auto const& profile : profilesEnabled_)
    {
        for (auto const& port : ports)
        {
            for (auto const& protocol : allprotocols_)
            {
                std::wstring firewallRuleName = FirewallSecurityProvider::GetFirewallRuleName(policyName, false, profile, protocol, port, nodeInstanceId);

                WriteInfo(TraceFirewallSecurityProvider, Root.TraceId,
                    "Removing rule {0}", firewallRuleName);

                hr = pFwRules->Remove((BSTR)firewallRuleName.c_str());
                if (FAILED(hr))
                {

                    WriteWarning(
                        TraceFirewallSecurityProvider,
                        Root.TraceId,
                        "Failed to remove incoming firewall rule , hresult {0} rule {1}", hr, firewallRuleName);
                    last_hr = hr;
                }

                firewallRuleName = FirewallSecurityProvider::GetFirewallRuleName(policyName, true, profile, protocol, port, nodeInstanceId);

                WriteInfo(TraceFirewallSecurityProvider, Root.TraceId,
                    "Removing rule {0}", firewallRuleName);

                hr = pFwRules->Remove((BSTR)firewallRuleName.c_str());
                if (FAILED(hr))
                {

                    WriteWarning(
                        TraceFirewallSecurityProvider,
                        Root.TraceId,
                        "Failed to remove outgoing firewall rule , hresult {0} rule {1}", hr, policyName);
                    last_hr = hr;
                }
            }
        }
    }
    return ErrorCode::FromHResult(last_hr);
}
#endif

std::wstring FirewallSecurityProvider::GetFirewallRuleName(
    std::wstring const & packageId,
    bool outgoing,
    std::int32_t profileType,
    std::int32_t protocol,
    std::int32_t port,
    std::uint64_t nodeInstanceId)
{
    std::wstring profileName = L"";

    if (profileType == PublicProfile)
    {
        profileName = L"Public";
    }
    else if (profileType == PrivateProfile)
    {
        profileName = L"Private";
    }
    else if (profileType == DomainProfile)
    {
        profileName = L"Domain";
    }
    if (protocol == TcpProtocol)
    {
        profileName = wformatString("{0}_TCP", profileName);
    }
    else if (protocol == UdpProtocol)
    {
        profileName = wformatString("{0}_UDP", profileName);
    }

    if (outgoing)
    {
        return wformatString("{0}_{1}_{2}_{3}_Out", nodeInstanceId, packageId, port, profileName);
    }
    else
    {
        return wformatString("{0}_{1}_{2}_{3}_IN", nodeInstanceId, packageId, port, profileName);
    }
}
