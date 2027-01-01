#include <ifaddrs.h>
#include <netinet/in.h>
#include "Common/ErrorCodeValue.h"
#include "Common/IpUtility.h"

import std;
import boost.ut;
import opensf.os.network;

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

    "IpUtilityLinux/LocalAddressesKeepScopedInterfacesWithoutNetmasks"_test = []
    {
        sockaddr_in6 address{};
        address.sin6_family = AF_INET6;
        address.sin6_addr.s6_addr[0] = 0xfe;
        address.sin6_addr.s6_addr[1] = 0x80;
        address.sin6_addr.s6_addr[15] = 1;
        address.sin6_scope_id = 42;
        ifaddrs entries[2]{};
        entries[0].ifa_next = &entries[1];
        entries[1].ifa_addr = reinterpret_cast<sockaddr *>(&address);
        interfaces = entries;
        auto all = opensf::os::local_addresses();
        auto v4 = opensf::os::local_addresses(opensf::os::ip_family::ipv4);
        interfaces = nullptr;
        expect(all && all->size() == 1u) << fatal;
        auto const & ip = all->front();
        expect(ip.family == opensf::os::ip_family::ipv6 && ip.scope_id == 42u);
        expect(ip.bytes.front() == 0xfe && ip.bytes.back() == 1);
        expect(v4 && v4->empty());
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
