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
}
