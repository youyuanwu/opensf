module;

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <asio/ip/address_v4.hpp>
#include "Utf.h"

module opensf.os.network;
import std;
import opensf.os.error;
import opensf.os.socket;

#include "../Network.h"

namespace opensf::os
{
    namespace
    {
        using address_list = std::unique_ptr<ADDRINFOW, decltype(&::FreeAddrInfoW)>;

        std::expected<address_list, std::error_code> lookup(std::string_view host, ADDRINFOW const & hints)
        {
            if (auto ec = socket_handle::startup()) return std::unexpected(ec);
            auto name = windows::wide(host);
            if (!name) return std::unexpected(name.error());
            ADDRINFOW * first = nullptr;
            int status = ::GetAddrInfoW(name->c_str(), nullptr, &hints, &first);
            if (status) return std::unexpected(native_error_code(status));
            return address_list(first, &::FreeAddrInfoW);
        }

        template<class T>
        std::expected<std::vector<std::byte>, std::error_code> query_buffer(auto query)
        {
            ULONG size = 0;
            auto status = query(nullptr, &size);
            std::vector<std::byte> buffer;
            if (status == ERROR_BUFFER_OVERFLOW)
            {
                buffer.resize(size);
                status = query(reinterpret_cast<T *>(buffer.data()), &size);
            }
            if (status != ERROR_SUCCESS) { return std::unexpected(native_error_code(status)); }
            return buffer;
        }

        template<class Result>
        std::expected<Result, std::error_code> read_adapters(ULONG flags, bool friendly_names, auto read)
        {
            auto buffer = query_buffer<IP_ADAPTER_ADDRESSES>([flags](IP_ADAPTER_ADDRESSES * data, ULONG * size) {
                return ::GetAdaptersAddresses(AF_INET, flags | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST,
                    nullptr, data, size);
            });
            if (!buffer) { return std::unexpected(buffer.error()); }

            Result result;
            for (auto adapter = reinterpret_cast<IP_ADAPTER_ADDRESSES *>(buffer->data()); adapter; adapter = adapter->Next)
            {
                typename Result::mapped_type addresses;
                read(*adapter, addresses);
                if (addresses.empty()) { continue; }
                if (friendly_names)
                {
                    auto name = windows::utf8(adapter->FriendlyName);
                    if (!name) { return std::unexpected(name.error()); }
                    result.emplace(std::move(*name), std::move(addresses));
                }
                else
                {
                    result.emplace(adapter->AdapterName, std::move(addresses));
                }
            }
            return result;
        }

        void read_addresses(auto entry, std::vector<std::string> & addresses)
        {
            for (; entry; entry = entry->Next)
            {
                auto address = entry->Address.lpSockaddr;
                if (!address || address->sa_family != AF_INET) { continue; }
                auto ipv4 = reinterpret_cast<sockaddr_in const *>(address);
                addresses.push_back(asio::ip::address_v4(ntohl(ipv4->sin_addr.s_addr)).to_string());
            }
        }
    }

    bool detail::needs_native_lookup(std::string_view host)
    {
        // Asio uses narrow getaddrinfo and interprets "" as loopback, not the local computer.
        return host.empty() || std::ranges::any_of(host, [](unsigned char c) { return c >= 128; });
    }

    std::error_code detail::lookup_error(std::error_code ec, std::string_view, ip_family)
    {
        return native_error_code(ec.value());
    }

    tcp_addresses resolve_tcp_addresses(std::string_view host, ip_family family)
    {
        if (!detail::needs_native_lookup(host)) return detail::resolve_tcp(host, family);
        ADDRINFOW hints{};
        hints.ai_family = detail::native_family(family);
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_protocol = IPPROTO_TCP;
        auto addresses = lookup(host, hints);
        if (!addresses) return std::unexpected(addresses.error());
        std::vector<ip_address> result;
        for (auto entry = addresses->get(); entry; entry = entry->ai_next)
            detail::append_address(result, entry->ai_addr, hints.ai_family);
        return result;
    }

    std::expected<std::string, std::error_code> canonical_hostname()
    {
        ADDRINFOW hints{};
        hints.ai_flags = AI_CANONNAME;
        auto addresses = lookup({}, hints);
        if (!addresses) return std::unexpected(addresses.error());
        for (auto entry = addresses->get(); entry; entry = entry->ai_next)
            if (entry->ai_canonname) return windows::utf8(entry->ai_canonname);
        return std::string{};
    }

    std::expected<std::vector<ip_address>, std::error_code> local_addresses(ip_family family)
    {
        auto filter = static_cast<ADDRESS_FAMILY>(detail::native_family(family));
        MIB_UNICASTIPADDRESS_TABLE * table = nullptr;
        auto status = ::GetUnicastIpAddressTable(filter, &table);
        if (status != NO_ERROR) return std::unexpected(native_error_code(status));
        std::unique_ptr<MIB_UNICASTIPADDRESS_TABLE, decltype(&::FreeMibTable)> owner(table, &::FreeMibTable);
        std::vector<ip_address> result;
        result.reserve(table->NumEntries);
        for (ULONG i = 0; i < table->NumEntries; ++i)
            detail::append_address(result, reinterpret_cast<sockaddr const *>(&table->Table[i].Address), filter);
        return result;
    }

    std::expected<adapter_prefixes, std::error_code> ipv4_addresses_by_adapter(bool friendly_names)
    {
        return read_adapters<adapter_prefixes>(GAA_FLAG_SKIP_DNS_SERVER, friendly_names,
            [](auto const & adapter, auto & addresses) {
                for (auto entry = adapter.FirstUnicastAddress; entry; entry = entry->Next)
                {
                    auto address = entry->Address.lpSockaddr;
                    if (!address || address->sa_family != AF_INET) { continue; }
                    auto ipv4 = reinterpret_cast<sockaddr_in const *>(address);
                    addresses.push_back({ipv4->sin_addr.s_addr, entry->OnLinkPrefixLength});
                }
            });
    }

    std::expected<std::vector<std::string>, std::error_code> ipv4_dns_servers()
    {
        auto buffer = query_buffer<FIXED_INFO>(::GetNetworkParams);
        if (!buffer) { return std::unexpected(buffer.error()); }
        std::vector<std::string> result;
        auto info = reinterpret_cast<FIXED_INFO *>(buffer->data());
        for (auto server = &info->DnsServerList; server; server = server->Next)
        {
            if (server->IpAddress.String[0]) { result.emplace_back(server->IpAddress.String); }
        }
        return result;
    }

    std::expected<adapter_addresses, std::error_code> ipv4_dns_servers_by_adapter()
    {
        return read_adapters<adapter_addresses>(GAA_FLAG_SKIP_UNICAST, false,
            [](auto const & adapter, auto & addresses) { read_addresses(adapter.FirstDnsServerAddress, addresses); });
    }

    std::expected<adapter_addresses, std::error_code> ipv4_gateways_by_adapter()
    {
        return read_adapters<adapter_addresses>(GAA_FLAG_INCLUDE_GATEWAYS, false,
            [](auto const & adapter, auto & addresses) { read_addresses(adapter.FirstGatewayAddress, addresses); });
    }
}
