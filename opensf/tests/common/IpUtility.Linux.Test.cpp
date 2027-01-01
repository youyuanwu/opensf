#include <ifaddrs.h>
#include <netinet/in.h>
#include "Common/ErrorCodeValue.h"
#include "Common/IpUtility.h"

import std;
import boost.ut;

extern "C" int __real_getifaddrs(ifaddrs **);
extern "C" void __real_freeifaddrs(ifaddrs *);

static thread_local ifaddrs * interfaces;

extern "C" int __wrap_getifaddrs(ifaddrs ** result)
{
    if (!interfaces) { return __real_getifaddrs(result); }
    *result = interfaces;
    return 0;
}

extern "C" void __wrap_freeifaddrs(ifaddrs * result)
{
    if (result != interfaces) { __real_freeifaddrs(result); }
}

static const boost::ut::suite<"IpUtilityLinux"> tests = []
{
    using namespace boost::ut;

    "IpUtilityLinux/GatewaysRemainUnsupported"_test = []
    {
        std::map<std::wstring, std::vector<std::wstring>> gateways;
        expect(Common::IpUtility::GetGatewaysPerAdapter(gateways).IsError(Common::ErrorCodeValue::NotImplemented));
        expect(gateways.empty());
    };

    "IpUtilityLinux/MultipleAddressesOnOneAdapter"_test = []
    {
        char name[] = "test0";
        sockaddr_in addresses[2]{}, masks[2]{};
        ifaddrs entries[2]{};
        entries[0].ifa_next = &entries[1];
        for (int i = 0; i < 2; ++i)
        {
            addresses[i].sin_family = masks[i].sin_family = AF_INET;
            addresses[i].sin_addr.s_addr = htonl(i ? 0xc0000201 : 0x0a010203);
            masks[i].sin_addr.s_addr = htonl(i ? 0xffffff00 : 0xffff0000);
            entries[i].ifa_name = name;
            entries[i].ifa_addr = reinterpret_cast<sockaddr *>(&addresses[i]);
            entries[i].ifa_netmask = reinterpret_cast<sockaddr *>(&masks[i]);
        }

        std::map<std::wstring, std::vector<Common::IPPrefix>> adapters;
        interfaces = entries;
        auto error = Common::IpUtility::GetIpAddressesPerAdapter(adapters);
        interfaces = nullptr;
        expect(error.IsSuccess() && adapters.size() == 1u) << fatal;
        auto const & prefixes = adapters.at(L"test0");
        expect(prefixes.size() == 2u) << fatal;
        expect(prefixes[0].GetAddress() == Common::Endpoint(L"10.1.2.3") && prefixes[0].GetPrefixLength() == 16u);
        expect(prefixes[1].GetAddress() == Common::Endpoint(L"192.0.2.1") && prefixes[1].GetPrefixLength() == 24u);
    };
};
