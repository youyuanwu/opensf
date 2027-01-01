module;

#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <asio/ip/address_v4.hpp>
#include "Utf.h"

module opensf.os.network;
import std;
import opensf.os.error;

namespace opensf::os
{
    namespace
    {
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
