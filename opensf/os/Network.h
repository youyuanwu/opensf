#pragma once

namespace opensf::os::detail
{
    inline int native_family(ip_family family)
    {
        switch (family)
        {
        case ip_family::ipv4: return AF_INET;
        case ip_family::ipv6: return AF_INET6;
        default: return AF_UNSPEC;
        }
    }

    inline void append_address(std::vector<ip_address> & result, sockaddr const * address, int family)
    {
        if (!address || (family != AF_UNSPEC && family != address->sa_family)) return;
        if (address->sa_family == AF_INET)
        {
            auto const & source = *reinterpret_cast<sockaddr_in const *>(address);
            auto & entry = result.emplace_back(ip_family::ipv4);
            std::memcpy(entry.bytes.data(), &source.sin_addr, sizeof(source.sin_addr));
        }
        else if (address->sa_family == AF_INET6)
        {
            auto const & source = *reinterpret_cast<sockaddr_in6 const *>(address);
            auto & entry = result.emplace_back(ip_family::ipv6);
            std::memcpy(entry.bytes.data(), &source.sin6_addr, sizeof(source.sin6_addr));
            entry.scope_id = source.sin6_scope_id;
        }
    }

    inline std::expected<std::vector<ip_address>, std::error_code> resolve_tcp(std::string_view host, ip_family family)
    {
        using asio::ip::tcp;
        asio::io_context context;
        tcp::resolver resolver(context);
        std::error_code ec;
        auto addresses = family == ip_family::any
            ? resolver.resolve(host, "", ec)
            : resolver.resolve(family == ip_family::ipv4 ? tcp::v4() : tcp::v6(), host, "", ec);
        if (ec) return std::unexpected(ec);

        std::vector<ip_address> result;
        result.reserve(addresses.size());
        for (auto const & entry : addresses)
            append_address(result, entry.endpoint().data(), native_family(family));
        return result;
    }
}
