module;

#include <asio/ip/address_v4.hpp>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <resolv.h>

module opensf.os.network;
import std;
import opensf.os.error;

namespace opensf::os
{
    std::expected<adapter_prefixes, std::error_code> ipv4_addresses_by_adapter(bool)
    {
        ifaddrs * first = nullptr;
        if (::getifaddrs(&first) != 0) { return std::unexpected(errno_code()); }
        std::unique_ptr<ifaddrs, decltype(&::freeifaddrs)> interfaces(first, &::freeifaddrs);
        adapter_prefixes result;
        for (auto entry = first; entry; entry = entry->ifa_next)
        {
            if (!entry->ifa_addr || entry->ifa_addr->sa_family != AF_INET || !entry->ifa_netmask) { continue; }
            auto address = reinterpret_cast<sockaddr_in const *>(entry->ifa_addr);
            auto mask = reinterpret_cast<sockaddr_in const *>(entry->ifa_netmask);
            result[entry->ifa_name].push_back({address->sin_addr.s_addr,
                static_cast<std::uint32_t>(std::popcount(mask->sin_addr.s_addr))});
        }
        return result;
    }

    std::expected<std::vector<std::string>, std::error_code> ipv4_dns_servers()
    {
        struct __res_state state{};
        if (::res_ninit(&state) != 0) { return std::unexpected(errno_code()); }
        std::unique_ptr<struct __res_state, decltype(&::res_nclose)> resolver(&state, &::res_nclose);
        std::vector<std::string> result;
        for (int i = 0; i < state.nscount; ++i)
        {
            auto const & server = state.nsaddr_list[i];
            if (server.sin_family == AF_INET)
                result.push_back(asio::ip::address_v4(ntohl(server.sin_addr.s_addr)).to_string());
        }
        return result;
    }

    std::expected<adapter_addresses, std::error_code> ipv4_dns_servers_by_adapter()
    {
        // The resolver reports a process-wide list, not adapter associations.
        return adapter_addresses{};
    }

    std::expected<adapter_addresses, std::error_code> ipv4_gateways_by_adapter()
    {
        return std::unexpected(std::make_error_code(std::errc::operation_not_supported));
    }
}
