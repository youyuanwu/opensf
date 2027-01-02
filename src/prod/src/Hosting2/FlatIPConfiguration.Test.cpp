// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentImports.h"
#include <cstdint>
#include "Hosting2/FlatIPConfiguration.h"
#include "Common/XmlException.h"

import std;
import boost.ut;
import opensf.hosting.addresses;
import opensf.hosting.nat;
import opensf.json;

using boost::ut::expect;
using boost::ut::fatal;

using namespace Common;
using namespace Hosting2;

class FlatIPConfigurationTest
{
protected:
    FlatIPConfigurationTest() { expect(Setup()) << fatal; }
    bool Setup();
    ~FlatIPConfigurationTest() { expect(Cleanup()) << fatal; }
    bool Cleanup();
};

namespace FlatIPConfigurationTestSuite
{
struct Cases : FlatIPConfigurationTest
{
    void InitialLoadTest();
    void DuplicateIPAddressTest();
    void DuplicateSubnetTest();
    void InputToleranceTest();
    void NatNetworkJson();
    void NetworkAddressRoundTrip();
    void CIDRParseTest();
};

void Cases::InitialLoadTest()
{
    static const std::wstring testData =
        L"<Interfaces><Interface MacAddress=\"000D3A73F074\" IsPrimary=\"true\">"
            L"<IPSubnet Prefix=\"10.0.0.0 / 24\">"
                L"<IPAddress Address=\"10.0.0.4\" IsPrimary=\"true\"/>"
                L"<IPAddress Address=\"10.0.0.5\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.6\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.7\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.8\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.9\" IsPrimary=\"false\"/>"
            L"</IPSubnet>"
        L"</Interface></Interfaces>";

    FlatIPConfiguration config(testData);

    expect(config.Interfaces.size() == 1) << fatal;

    auto itf = config.Interfaces.front();
    expect(itf->MacAddress == 0x000D3A73F074ULL) << fatal;
    expect(itf->Primary) << fatal;
    expect(itf->Subnets.size() == 1) << fatal;

    auto subnet = itf->Subnets.front();
    expect(IPHelper::Format(subnet->Primary) == L"10.0.0.4") << fatal;
    expect(IPHelper::Format(subnet->GatewayIp) == L"10.0.0.1") << fatal;
    expect(subnet->Mask == 0xffffff00) << fatal;
    expect(subnet->SecondaryAddresses.size() == 5) << fatal;
}

void Cases::DuplicateIPAddressTest()
{
    static const std::wstring testData =
        L"<Interfaces><Interface MacAddress=\"000D3A73F074\" IsPrimary=\"true\">"
            L"<IPSubnet Prefix=\"10.0.0.0 / 24\">"
                L"<IPAddress Address=\"10.0.0.4\" IsPrimary=\"true\"/>"
                L"<IPAddress Address=\"10.0.0.5\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.6\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.7\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.8\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.6\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.9\" IsPrimary=\"false\"/>"
            L"</IPSubnet>"
        L"</Interface></Interfaces>";

    static const std::wstring testData2 =
        L"<Interfaces><Interface MacAddress=\"000D3A73F074\" IsPrimary=\"true\">"
            L"<IPSubnet Prefix=\"10.0.0.0 / 24\">"
                L"<IPAddress Address=\"10.0.0.4\" IsPrimary=\"true\"/>"
                L"<IPAddress Address=\"10.0.0.5\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.6\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.4\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.7\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.8\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.9\" IsPrimary=\"false\"/>"
            L"</IPSubnet>"
        L"</Interface></Interfaces>";

    static const std::wstring testData3 =
        L"<Interfaces><Interface MacAddress=\"000D3A73F074\" IsPrimary=\"true\">"
            L"<IPSubnet Prefix=\"10.0.0.0 / 24\">"
                L"<IPAddress Address=\"10.0.0.4\" IsPrimary=\"true\"/>"
                L"<IPAddress Address=\"10.0.0.5\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.6\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.7\" IsPrimary=\"true\"/>"
                L"<IPAddress Address=\"10.0.0.8\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.9\" IsPrimary=\"false\"/>"
            L"</IPSubnet>"
        L"</Interface></Interfaces>";

    expect(boost::ut::throws<XmlException>([&] { FlatIPConfiguration config(testData); }));
    expect(boost::ut::throws<XmlException>([&] { FlatIPConfiguration config(testData2); }));
    expect(boost::ut::throws<XmlException>([&] { FlatIPConfiguration config(testData3); }));
}

void Cases::DuplicateSubnetTest()
{
    static const std::wstring testData =
        L"<Interfaces><Interface MacAddress=\"000D3A73F074\" IsPrimary=\"true\">"
            L"<IPSubnet Prefix=\"10.0.0.0 / 24\">"
                L"<IPAddress Address=\"10.0.0.4\" IsPrimary=\"true\"/>"
                L"<IPAddress Address=\"10.0.0.5\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.6\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.7\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.8\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.9\" IsPrimary=\"false\"/>"
            L"</IPSubnet>,"
            L"<IPSubnet Prefix=\"10.0.0.0 / 8\">"
                L"<IPAddress Address=\"10.0.0.10\" IsPrimary=\"true\"/>"
            L"</IPSubnet>"
        L"</Interface></Interfaces>";

    expect(boost::ut::throws<XmlException>([&] { FlatIPConfiguration config(testData); }));
}

void Cases::InputToleranceTest()
{
    static const std::wstring testData =
        L"<Interfaces><Interface MacAddress=\"000D3A73F074\" IsPrimary=\"true\" SomeOtherAttribute=\"SomeValue\">"
            L"<IPSubnet Prefix=\"10.0.0.0 / 24\" SomeOtherAttribute=\"SomeValue\">"
                L"<IPAddress Address=\"10.0.0.4\" IsPrimary=\"true\" SomeOtherAttribute=\"SomeValue\"/>"
                L"<IPAddress Address=\"10.0.0.5\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.6\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.7\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.8\" IsPrimary=\"false\"/>"
                L"<IPAddress Address=\"10.0.0.9\" IsPrimary=\"false\"><SomeInternalTag /></IPAddress>"
            L"</IPSubnet>"
            L"<SomeOtherTag> </SomeOtherTag>"
        L"</Interface></Interfaces>";

    FlatIPConfiguration config(testData);

    expect(config.Interfaces.size() == 1) << fatal;

    auto itf = config.Interfaces.front();
    expect(itf->MacAddress == 0x000D3A73F074ULL) << fatal;
    expect(itf->Primary) << fatal;
    expect(itf->Subnets.size() == 1) << fatal;

    auto subnet = itf->Subnets.front();
    expect(IPHelper::Format(subnet->Primary) == L"10.0.0.4") << fatal;
    expect(IPHelper::Format(subnet->GatewayIp) == L"10.0.0.1") << fatal;
    expect(subnet->Mask == 0xffffff00) << fatal;
    expect(subnet->SecondaryAddresses.size() == 5) << fatal;
}

void Cases::NatNetworkJson()
{
    NetworkConfig network{L"test", L"nat", true, NetworkIPAM{{NetworkIPAMConfig{L"10.0.0.0/24", L"10.0.0.1"}}}};
    auto json = opensf::json::write_legacy_utf16(network);
    expect(json.has_value()) << fatal;
    expect(*json == LR"({"Name":"test","Driver":"nat","CheckDuplicate":true,"Ipam":{"Config":[{"Subnet":"10.0.0.0\/24","Gateway":"10.0.0.1"}]}})") << fatal;

    NetworkConfig partial{};
    expect(opensf::json::write_legacy_utf16(partial) == LR"({"CheckDuplicate":false,"Ipam":{}})");
    partial.Ipam.Config.push_back({L"10.0.0.0/24", L""});
    expect(opensf::json::write_legacy_utf16(partial) ==
        LR"({"CheckDuplicate":false,"Ipam":{"Config":[{"Subnet":"10.0.0.0\/24"}]}})");
}

void Cases::NetworkAddressRoundTrip()
{
    unsigned int ip = 0;
    expect(IPHelper::TryParse(L"192.168.1.255", ip)) << fatal;
    expect(ip == 0xc0a801ffu);
    expect(IPHelper::Format(ip) == L"192.168.1.255") << fatal;
    expect(!IPHelper::TryParse(L"192.168.1.256", ip));

    std::uint64_t mac = 0;
    expect(MACHelper::TryParse(L"FE-01-00-03-04-05", mac)) << fatal;
    expect(mac == 0xfe0100030405ULL);
    std::uint64_t parsed = 0;
    expect(MACHelper::TryParse(MACHelper::Format(mac), parsed)) << fatal;
    expect(parsed == mac);
    expect(!MACHelper::TryParse(L"FF-01-00-03-04-100", parsed));
}

void Cases::CIDRParseTest()
{
    unsigned int baseIp;
    int maskNum;

    expect(IPHelper::TryParseCIDR(L"10.0.0.0/24", baseIp, maskNum)) << fatal;
    expect(24 == maskNum) << fatal;
    expect(L"10.0.0.0" == IPHelper::Format(baseIp)) << fatal;
    expect(L"10.0.0.0 / 24" == IPHelper::FormatCIDR(baseIp, maskNum)) << fatal;

    expect(IPHelper::TryParseCIDR(L"10.0.0.0 /24", baseIp, maskNum)) << fatal;
    expect(24 == maskNum) << fatal;
    expect(L"10.0.0.0" == IPHelper::Format(baseIp)) << fatal;
    expect(L"10.0.0.0 / 24" == IPHelper::FormatCIDR(baseIp, maskNum)) << fatal;

    expect(IPHelper::TryParseCIDR(L"10.0.0.0/ 24", baseIp, maskNum)) << fatal;
    expect(24 == maskNum) << fatal;
    expect(L"10.0.0.0" == IPHelper::Format(baseIp)) << fatal;
    expect(L"10.0.0.0 / 24" == IPHelper::FormatCIDR(baseIp, maskNum)) << fatal;

    expect(IPHelper::TryParseCIDR(L"10.0.0.0 / 24", baseIp, maskNum)) << fatal;
    expect(24 == maskNum) << fatal;
    expect(L"10.0.0.0" == IPHelper::Format(baseIp)) << fatal;
    expect(L"10.0.0.0 / 24" == IPHelper::FormatCIDR(baseIp, maskNum)) << fatal;

    expect(IPHelper::TryParseCIDR(L"2.3.4.5 / 24", baseIp, maskNum)) << fatal;
    expect(24 == maskNum) << fatal;
    expect(L"2.3.4.5" == IPHelper::Format(baseIp)) << fatal;
    expect(L"2.3.4.5 / 24" == IPHelper::FormatCIDR(baseIp, maskNum)) << fatal;
}

static const boost::ut::suite<"FlatIPConfigurationTestSuite"> tests = []
{
    using boost::ut::operator""_test;
    "FlatIPConfigurationTestSuite/InitialLoadTest"_test = [] { Cases().InitialLoadTest(); };
    "FlatIPConfigurationTestSuite/DuplicateIPAddressTest"_test = [] { Cases().DuplicateIPAddressTest(); };
    "FlatIPConfigurationTestSuite/DuplicateSubnetTest"_test = [] { Cases().DuplicateSubnetTest(); };
    "FlatIPConfigurationTestSuite/InputToleranceTest"_test = [] { Cases().InputToleranceTest(); };
    "FlatIPConfigurationTestSuite/NatNetworkJson"_test = [] { Cases().NatNetworkJson(); };
    "FlatIPConfigurationTestSuite/NetworkAddressRoundTrip"_test = [] { Cases().NetworkAddressRoundTrip(); };
    "FlatIPConfigurationTestSuite/CIDRParseTest"_test = [] { Cases().CIDRParseTest(); };
};
}

bool FlatIPConfigurationTest::Setup()
{
    return true;
}

bool FlatIPConfigurationTest::Cleanup()
{
    return true;
}
