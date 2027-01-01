// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Endpoint.h"
import opensf.win32.errors;
#include <cstring>
#include <stddef.h>
#if defined(PLATFORM_UNIX)
import opensf.win32.records;
#endif
#include "Common/AssertWF.h"
#include "Common/ErrorCode.h"
#include "Common/ErrorCodeValue.h"
#include "Common/Socket.h"
#include "Common/Throw.h"

import std;
import opensf.asio;
import opensf.os.error;
import opensf.common.formatting;

namespace Common 
{

    // SF compares and formats the IP independently of the IPv6 scope ID.
    static asio::ip::address IpAddress(Endpoint const & ep)
    {
        if (ep.IsIPv4())
        {
            return asio::ip::address_v4(ntohl(ep.as_sockaddr_in()->sin_addr.s_addr));
        }

        Invariant(ep.IsIPv6());
        return asio::ip::address_v6(std::bit_cast<asio::ip::address_v6::bytes_type>(ep.as_sockaddr_in6()->sin6_addr));
    }

    // 
    // Returns a 32 bit mask to be used with adresses in network byte order
    //
    std::int32_t CreateMask(int bitsToSet)
    {
        auto const mask = bitsToSet == 0 ? 0u : UINT32_MAX << (32 - bitsToSet);
        return static_cast<std::int32_t>(htonl(mask));
    }

    std::size_t EndpointHash::operator()(Endpoint const & endpoint) const
    {
        auto sockAddrStorage = endpoint.as_sockaddr_storage();
        if (sockAddrStorage->ss_family == AF_INET)
        {
            auto const * v4 = endpoint.as_sockaddr_in();
            return std::hash<std::uint32_t>{}(v4->sin_addr.s_addr) ^
                std::hash<std::uint32_t>{}(v4->sin_port);
        }

        if (sockAddrStorage->ss_family == AF_INET6)
        {
            auto const * v6 = endpoint.as_sockaddr_in6();
            auto const words = std::bit_cast<std::array<std::uint64_t, 2>>(v6->sin6_addr);
            return std::hash<std::uint32_t>{}(v6->sin6_port) ^
                std::hash<std::uint64_t>{}(words[0]) ^
                std::hash<std::uint64_t>{}(words[1]);
        }

        using Words = std::array<std::uint64_t, sizeof(sockaddr_storage) / sizeof(std::uint64_t)>;
        std::size_t result = 0;
        for (auto word : std::bit_cast<Words>(*sockAddrStorage))
        {
            result ^= std::hash<std::uint64_t>{}(word);
        }

        return result;
    }

    ErrorCode Endpoint::TryParse(std::wstring const & str, Endpoint & ep)
    {
        ep.address = {};

        auto invalidAddress = []
        {
            opensf::os::set_last_error(opensf::win32::SocketInvalidArgument);
            return ErrorCode::FromWin32Error(opensf::win32::SocketInvalidArgument);
        };

        // Asio's native parsers also accept zone IDs or ports on some platforms.
        if (str.empty() || str.size() >= INET6_ADDRSTRLEN ||
            str.find_first_not_of(L"0123456789abcdefABCDEF:.") != std::wstring::npos)
        {
            return invalidAddress();
        }

        std::string const text(str.begin(), str.end());
        std::error_code error;
        auto const ip = asio::ip::make_address(text, error);
        if (error || (ip.is_v4() && ip.to_string() != text)) return invalidAddress();

        asio::ip::tcp::endpoint const endpoint(ip, 0);
        std::memcpy(&ep.address, endpoint.data(), endpoint.size());
        return ErrorCodeValue::Success;
    }


    //////////////////////////////////////////////////////////////////////
    //
    // Endpoint
    //
    //////////////////////////////////////////////////////////////////////
    Endpoint::Endpoint (
        std::wstring const & str,
        int             port
        )
    {
        if ( !TryParse(str, *this).IsSuccess() )
        {
            auto error = opensf::os::last_error_code();
            THROW(error, "failed to parse string as ip address");
        }

        //
        // Set the port
        //
        argument_in_range(port, 0, 0xFFFF);
        Port = static_cast<std::uint16_t>(port);
    }

    Endpoint::Endpoint(AddressInfo const & addrInfo)
    {
        ASSERT_IFNOT(
            addrInfo.ai_addrlen <= sizeof(address),
            "addrInfo.ai_addrlen <= sizeof(address)");
        memcpy(&address, addrInfo.ai_addr, addrInfo.ai_addrlen);

        ASSERT_IFNOT(
            get_AddressFamily() == AddressFamily::InterNetwork || get_AddressFamily() == AddressFamily::InterNetworkV6,
            "Invalid address family");
    }

    Endpoint::Endpoint ( ::sockaddr const & addr )
    {
        //
        // It is acceptable for sockaddr to be completely 0
        //
        ASSERT_IFNOT(
            addr.sa_family == AF_INET || addr.sa_family == AF_INET6 || addr.sa_family == 0,
            "Invalid address family");

        if (addr.sa_family != AF_UNSPEC)
        {
            memcpy(&address, &addr, addr.sa_family == AF_INET ? sizeof(sockaddr_in) : sizeof(sockaddr_in6));
        }
    }

    Endpoint::Endpoint ( ::SOCKET_ADDRESS const & addr ) 
    {
        ASSERT_IFNOT(
            addr.lpSockaddr->sa_family == AF_INET || addr.lpSockaddr->sa_family == AF_INET6,
            "Invalid address family");

#pragma prefast(suppress: 24002, "IPv4 and IPv6 code paths provided")
        std::size_t size = ( addr.lpSockaddr->sa_family == AF_INET ) ? sizeof( sockaddr_in ) : sizeof( sockaddr_in6 );
        ASSERT_IFNOT(addr.iSockaddrLength >= static_cast<int>(size), "Truncated socket address");
        memcpy(&address, addr.lpSockaddr, size);
    }

    Endpoint::Endpoint ( std::int32_t networkByteOrderAddress )
    {
        address.ss_family = AF_INET;
        as_sockaddr_in()->sin_addr.s_addr = static_cast<std::uint32_t>(networkByteOrderAddress);
    }

    Endpoint::Endpoint(Socket const & socket)
    {
        socklen_t size = static_cast<socklen_t>(sizeof(address));
        CHK_WSA(::getsockname(socket.GetHandle(), as_sockaddr(), &size));
    }

    ErrorCode Endpoint::GetSockName(Socket const & socket, Endpoint & localEndpoint)
    {
        socklen_t size = static_cast<socklen_t>(sizeof(localEndpoint.address));
        if (::getsockname(socket.GetHandle(), localEndpoint.as_sockaddr(), &size) != 0)
        {
            return ErrorCode::FromWin32Error();
        }

        return ErrorCode();
    }

    bool Endpoint::IsLoopback() const
    {
        return IpAddress(*this).is_loopback();
    }

    bool Endpoint::Is6to4() const
    {
        if (!IsIPv6()) return false;
        auto const & bytes = as_sockaddr_in6()->sin6_addr.s6_addr;
        return bytes[0] == 0x20 && bytes[1] == 0x02;
    }

    bool Endpoint::IsISATAP() const
    {
        if (!IsIPv6()) return false;
        auto const & bytes = as_sockaddr_in6()->sin6_addr.s6_addr;
        return (bytes[8] == 0 || bytes[8] == 2) && bytes[9] == 0 && bytes[10] == 0x5e && bytes[11] == 0xfe;
    }

    Endpoint::ScopeLevel Endpoint::IpScopeLevel() const
    {
        if (IsLoopback()) return ScopeLevel::Interface;
        if (IsLinkLocal()) return ScopeLevel::Link;
        if (IsSiteLocal()) return ScopeLevel::Site;
        return ScopeLevel::Global;
    }

    void Endpoint::GetIpString(wchar_t * ipString, socklen_t size) const
    {
        auto const text = IpAddress(*this).to_string();
        Invariant(std::cmp_greater(size, text.size()));
        *std::copy(text.begin(), text.end(), ipString) = L'\0';
    }

    void Endpoint::GetIpString(std::wstring & ipString) const
    {
        auto const text = IpAddress(*this).to_string();
        ipString.assign(text.begin(), text.end());
    }

    std::wstring Endpoint::GetIpString() const
    {
        std::wstring ipString;
        GetIpString(ipString);
        return ipString;
    }

    std::wstring Endpoint::GetIpString2() const
    {
        if (IsIPv4())
        {
            return GetIpString();
        }

        Invariant(IsIPv6());
        return wformatString("[{0}]", GetIpString());
    }

    std::wstring Endpoint::ToString() const
    {
        std::wstring buffer;
        this->ToString(buffer);
        return buffer;
    }

    void Endpoint::ToString(std::wstring& result) const
    {
        result = wformatString("{0}:{1}", GetIpString2(), Port);
    }

    std::wstring Endpoint::AsSmbServerName() const
    {
        return wformatString("\\\\{0}", GetIpString2());
    }

    // Note: Code in clussvc that compares endpoints relies on the current EqualAddress
    // implementation where the scope id is ignored. Remote IPv6 link local addresses in clussvc
    // have their scope ids stripped off before they are passed to netft, however, it is still
    // expected they will pass the EqualAddress check when compared to the original value.
    bool Endpoint::EqualAddress ( Endpoint const & rhs ) const
    {
        if ( address.ss_family != rhs.address.ss_family ) 
        {
            return false;
        }

        if ( address.ss_family == AF_INET ) 
        {
            return 0 == ::memcmp( 
                &reinterpret_cast<const struct ::sockaddr_in*>(&address)->sin_addr,
                &reinterpret_cast<const struct ::sockaddr_in*>(&rhs.address)->sin_addr,
                sizeof(in_addr));
        }
        else if ( address.ss_family == AF_INET6 )
        {
            return 0 == ::memcmp(&as_sockaddr_in6()->sin6_addr, &rhs.as_sockaddr_in6()->sin6_addr, sizeof(in6_addr));
        }
        else
        {
            // unknown address family
            return 0 == ::memcmp( &address,
                &rhs.address,
                sizeof( address ) );
        }
    }

    //
    // This is a seperate implementation because it is much more efficient
    // to directly compare the addresses rather than prefixes
    //
    bool Endpoint::EqualPrefix ( Endpoint const & rhs, int prefixLength ) const
    {

        if ( address.ss_family != rhs.address.ss_family ) 
        {
            return false;
        }

        if ( address.ss_family == AF_INET ) 
        {

            argument_in_range( prefixLength, 0, 32 );
            
            //
            // IPv4 is easy to compare because the mask is a 32 bit int
            //
            std::uint32_t const mask = CreateMask(prefixLength);
            return (mask & as_sockaddr_in()->sin_addr.s_addr) ==
                (mask & rhs.as_sockaddr_in()->sin_addr.s_addr);

        }
        else
        {

            argument_in_range( prefixLength, 0, 128 );

            //
            // for IPv6 we compare the bytes with a full prefix first
            //
            int comparableBytes = prefixLength / 8;
            if ( ::memcmp ( & as_sockaddr_in6()->sin6_addr,
                & rhs.as_sockaddr_in6()->sin6_addr,
                comparableBytes ) != 0 ) 
            {
                    return false;
            }

            //
            // if prefixLength is a multiple of 8 we're done
            //
            if ( prefixLength % 8 == 0 )
                return true;
            
            //
            // Next compare the last byte with the half prefix
            //
            auto const mask = static_cast<std::uint8_t>(0xffu << (8 - prefixLength % 8));
            auto const & lhsSin6Addr = as_sockaddr_in6()->sin6_addr.s6_addr;
            auto const & rhsSin6Addr = rhs.as_sockaddr_in6()->sin6_addr.s6_addr;

            //
            // Try not to cause a buffer overflow
            //
            ASSERT_IFNOT(comparableBytes != 16, "comparableBytes != 16");

            return ( ( mask & lhsSin6Addr[comparableBytes] ) ==
                ( mask & rhsSin6Addr[comparableBytes] ) );
        }
    }

    bool Endpoint::operator < (Endpoint const &rhs) const
    {
        if (address.ss_family < rhs.address.ss_family) 
        {
            return true;
        }
        else if (rhs.address.ss_family < address.ss_family)
        {
            return false;
        }
        else
        {
            if (address.ss_family == AF_INET) 
            {
                return 
                    0 < ::memcmp(
                            &reinterpret_cast<const struct ::sockaddr_in*>(&address)->sin_addr,
                            &reinterpret_cast<const struct ::sockaddr_in*>(&rhs.address)->sin_addr,
                            sizeof(in_addr));
            }
            else
            {
                return 0 < ::memcmp(&as_sockaddr_in6()->sin6_addr, &rhs.as_sockaddr_in6()->sin6_addr, sizeof(in6_addr));
            }
        }
    }

    bool Endpoint::LessPrefix ( Endpoint const & rhs, int const prefixLength ) const
    {
        if ( address.ss_family != rhs.address.ss_family ) 
            return false;

        if ( address.ss_family == AF_INET ) 
        {
            argument_in_range( prefixLength, 0, 32 );

            std::uint32_t const mask = CreateMask(prefixLength);
            return (mask & as_sockaddr_in()->sin_addr.s_addr) <
                (mask & rhs.as_sockaddr_in()->sin_addr.s_addr);

        }
        else
        {
            ASSERT_IFNOT(address.ss_family == AF_INET6, "address.ss_family == AF_INET6");
            argument_in_range( prefixLength, 0, 128 );

            //
            // Compare full bytes first
            //
            int comparableBytes = prefixLength / 8;
            int memcmpResult = ::memcmp ( & as_sockaddr_in6()->sin6_addr,
                & rhs.as_sockaddr_in6()->sin6_addr,
                comparableBytes );
            if ( memcmpResult != 0 ) 
            {
                return memcmpResult < 0;
            }

            //
            // if prefixLength is a multiple of 8 we're done
            // The prefixes so far are exaclty the same and so the
            // less fails
            //
            if ( prefixLength % 8 == 0 )
                return false;

            //
            // Next compare the last byte with the half prefix
            //
            auto const mask = static_cast<std::uint8_t>(0xffu << (8 - prefixLength % 8));
            auto const & lhsSin6Addr = as_sockaddr_in6()->sin6_addr.s6_addr;
            auto const & rhsSin6Addr = rhs.as_sockaddr_in6()->sin6_addr.s6_addr;

            //
            // Try not to cause a buffer overflow
            //
            ASSERT_IFNOT(comparableBytes != 16, "comparableBytes != 16");

            return ( ( mask & lhsSin6Addr[comparableBytes] ) <
                ( mask & rhsSin6Addr[comparableBytes] ) );
        }
    }

    void Endpoint::WriteTo ( TextWriter & w, FormatOptions const &) const
    {
        w << ToString();
    }

#if 0
    void SerializerTrait<Endpoint>::ReadFrom(SerializeReader & r, Endpoint & value, std::wstring const & name)
    {
        std::wstring temp;
        r.Read(temp, name);
        std::wstring address, port;

        Split(temp, ' ', address, port);
        value = Endpoint(address, Int32_Parse(port));
    }

    void SerializerTrait<Endpoint>::WriteTo(SerializeWriter & w, Endpoint const & value, std::wstring const & name)
    {
        std::wstring temp;
        value.ToString(temp);
        temp.push_back(' ');
        temp.append( Int32_ToString(value.Port) );
        w.Write(temp, name);
    }
#endif
    //////////////////////////////////////////////////////////////////////
    //
    // Common address definitions
    //
    //////////////////////////////////////////////////////////////////////
    namespace detail 
    {
#pragma prefast(suppress: 24002, "IPv4 and IPv6 code paths provided")
        sockaddr_in const _any_in = { AF_INET,
                                      0,
                                      {},
                                      { 0 } };
        sockaddr const * any_in = reinterpret_cast<sockaddr const *>( &_any_in );

        sockaddr_in6 const _any_in6 = { AF_INET6,
                                        0,
                                        0,
                                        in6addr_any,
                                        0 };
        sockaddr const * any_in6 = reinterpret_cast<sockaddr const *>( &_any_in6 );

    }

    const Endpoint IPv4AnyAddress = Endpoint( * detail::any_in );

    const Endpoint IPv6AnyAddress = Endpoint( * detail::any_in6 );
    
};
