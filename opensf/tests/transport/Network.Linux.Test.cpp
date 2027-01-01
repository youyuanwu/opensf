#include <netdb.h>
#include "Transport/ComponentImports.h"

import std;
import boost.ut;
import opensf.transport.endpoints;

extern "C" int __real_getaddrinfo(char const *, char const *, addrinfo const *, addrinfo **);
extern "C" void __real_freeaddrinfo(addrinfo *);

static thread_local addrinfo * answers;

extern "C" int __wrap_getaddrinfo(char const * host, char const * service, addrinfo const * hints, addrinfo ** result)
{
    if (!answers || !host || std::string_view(host) != "ordered.test")
        return __real_getaddrinfo(host, service, hints, result);
    *result = answers;
    return 0;
}

extern "C" void __wrap_freeaddrinfo(addrinfo * result)
{
    if (result != answers) __real_freeaddrinfo(result);
}

static const boost::ut::suite<"TcpResolution"> tests = []
{
    using namespace boost::ut;
    using namespace Transport;

    "TcpResolution/PreservesWrongFamilyError"_test = []
    {
        std::vector<Common::Endpoint> resolved{Common::Endpoint(L"127.0.0.1")};
        auto error = TcpTransportUtility::ResolveToAddresses(L"::1", ResolveOptions::IPv4, resolved);
        expect(error.IsWin32Error(static_cast<std::uint32_t>(EAI_ADDRFAMILY)));
        expect(resolved.empty());
    };

    "TcpResolution/KeepFirstScopeAndResolverOrder"_test = []
    {
        Common::Endpoint source[]{Common::Endpoint(L"fe80::1"), Common::Endpoint(L"192.0.2.17"),
            Common::Endpoint(L"fe80::1"), Common::Endpoint(L"::1")};
        source[0].ScopeId = 7;
        source[2].ScopeId = 9;
        addrinfo entries[std::size(source)]{};
        for (std::size_t i = 0; i < std::size(source); ++i)
        {
            entries[i].ai_family = source[i].AddressFamily;
            entries[i].ai_addr = source[i].as_sockaddr();
            entries[i].ai_addrlen = source[i].AddressLength;
            if (i) entries[i - 1].ai_next = &entries[i];
        }

        std::vector<Common::Endpoint> resolved;
        answers = entries;
        auto reset = Common::OnScopeExit([] { answers = nullptr; });
        auto error = TcpTransportUtility::TryResolveHostNameAddress(L"ordered.test:4321", ResolveOptions::Unspecified, resolved);
        expect(error.IsSuccess() && resolved.size() == 3u) << fatal;
        expect(resolved[0].EqualAddress(source[0]) && resolved[0].ScopeId == 7u);
        expect(resolved[1].EqualAddress(source[1]) && resolved[2].EqualAddress(source[3]));
        for (auto const & endpoint : resolved) expect(endpoint.Port == 4321);
    };
};
