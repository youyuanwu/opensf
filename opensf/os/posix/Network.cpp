module;

#include <asio/io_context.hpp>
#include <asio/ip/tcp.hpp>
#include <ifaddrs.h>
#include <netdb.h>
#include <netinet/in.h>
#include <resolv.h>

module opensf.os.network;
import std;
import opensf.os.error;
import opensf.os.system;

#include "../Network.h"

namespace opensf::os
{
    namespace
    {
        class resolver_category final : public std::error_category
        {
            char const * name() const noexcept override { return "getaddrinfo"; }
            std::string message(int code) const override { return ::gai_strerror(code); }
        };

        std::error_code resolver_error(int status)
        {
            static resolver_category const category;
            return {status, category};
        }

        using interface_list = std::unique_ptr<ifaddrs, decltype(&::freeifaddrs)>;

        std::expected<interface_list, std::error_code> read_interfaces()
        {
            ifaddrs * first = nullptr;
            if (::getifaddrs(&first) != 0) return std::unexpected(errno_code());
            return interface_list(first, &::freeifaddrs);
        }
    }

    std::expected<std::vector<ip_address>, std::error_code> resolve_tcp_addresses(std::string_view host, ip_family family)
    {
        std::string local;
        if (host.empty())
        {
            auto name = hostname();
            if (!name) return std::unexpected(name.error());
            local = std::move(*name);
            host = local;
        }
        auto addresses = detail::resolve_tcp(host, family);
        if (addresses) return addresses;

        // Asio's netdb numbers overlap errno. Keep SF's resolver errors distinct.
        auto ec = addresses.error();
        if (ec == asio::error::host_not_found)
        {
#ifdef EAI_ADDRFAMILY
            // Asio collapses a numeric address of the wrong family into host_not_found.
            std::error_code parse_error;
            auto ip = asio::ip::make_address(host, parse_error);
            if (!parse_error && ((family == ip_family::ipv4 && ip.is_v6()) ||
                                 (family == ip_family::ipv6 && ip.is_v4())))
                return std::unexpected(resolver_error(EAI_ADDRFAMILY));
#endif
            return std::unexpected(resolver_error(EAI_NONAME));
        }
        if (ec == asio::error::host_not_found_try_again) return std::unexpected(resolver_error(EAI_AGAIN));
        if (ec == asio::error::no_recovery) return std::unexpected(resolver_error(EAI_FAIL));
        return std::unexpected(native_error_code(ec.value()));
    }

    std::expected<std::string, std::error_code> canonical_hostname()
    {
        auto host = hostname();
        if (!host) return std::unexpected(host.error());
        // Asio substitutes the original host when the resolver omits ai_canonname.
        addrinfo hints{};
        hints.ai_flags = AI_CANONNAME;
        addrinfo * first = nullptr;
        int status = ::getaddrinfo(host->c_str(), nullptr, &hints, &first);
        if (status == EAI_SYSTEM) return std::unexpected(errno_code());
        if (status) return std::unexpected(resolver_error(status));
        std::unique_ptr<addrinfo, decltype(&::freeaddrinfo)> addresses(first, &::freeaddrinfo);
        for (auto entry = first; entry; entry = entry->ai_next)
            if (entry->ai_canonname) return std::string(entry->ai_canonname);
        return std::string{};
    }

    std::expected<std::vector<ip_address>, std::error_code> local_addresses(ip_family family)
    {
        auto interfaces = read_interfaces();
        if (!interfaces) return std::unexpected(interfaces.error());
        std::vector<ip_address> result;
        auto filter = detail::native_family(family);
        for (auto entry = interfaces->get(); entry; entry = entry->ifa_next)
            detail::append_address(result, entry->ifa_addr, filter);
        return result;
    }

    std::expected<adapter_prefixes, std::error_code> ipv4_addresses_by_adapter(bool)
    {
        auto interfaces = read_interfaces();
        if (!interfaces) return std::unexpected(interfaces.error());
        adapter_prefixes result;
        for (auto entry = interfaces->get(); entry; entry = entry->ifa_next)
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
