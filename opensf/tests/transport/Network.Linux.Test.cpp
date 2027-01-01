#include <netdb.h>
#include "Transport/ComponentImports.h"
#include "Transport/ConnectionTypes.h"
#include "Transport/TcpTransportTypes.h"
#include "Transport/TcpSendTarget.h"
#include "Transport/TestCommon.h"

import std;
import boost.ut;
import opensf.transport.endpoints;

extern "C" int __real_getaddrinfo(char const *, char const *, addrinfo const *, addrinfo **);
extern "C" void __real_freeaddrinfo(addrinfo *);

static thread_local addrinfo * answers;
static std::promise<void> lookupStarted;
static std::promise<void> resumeLookup;

extern "C" int __wrap_getaddrinfo(char const * host, char const * service, addrinfo const * hints, addrinfo ** result)
{
    if (host && std::string_view(host) == "blocked.test")
    {
        lookupStarted.set_value();
        resumeLookup.get_future().wait_for(std::chrono::seconds(10));
        return __real_getaddrinfo("127.0.0.1", service, hints, result);
    }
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
    using namespace std::chrono_literals;

    "TcpResolution/AbortDoesNotWaitForNativeLookup"_test = []
    {
        auto client = TcpDatagramTransport::CreateClient();
        client->SetConnectionOpenTimeout(Common::TimeSpan::Zero);
        expect(client->Start().IsSuccess()) << fatal;
        auto stop = Common::OnScopeExit([&] { client->Stop(); });
        auto resume = Common::OnScopeExit([] { resumeLookup.set_value(); });
        auto target = client->ResolveTarget(L"blocked.test:4321");
        expect(target != nullptr) << fatal;
        auto canceled = std::make_shared<std::promise<bool>>();
        auto result = canceled->get_future();
        auto message = std::make_unique<Message>();
        message->Headers.Add(ActionHeader(L"PendingLookup"));
        message->SetSendStatusCallback([canceled](Common::ErrorCode const & error, MessageUPtr &&)
        {
            canceled->set_value(error.IsError(Common::ErrorCodeValue::OperationCanceled));
        });
        expect(client->SendOneWay(target, std::move(message)).IsSuccess()) << fatal;
        expect(lookupStarted.get_future().wait_for(3s) == std::future_status::ready) << fatal;

        auto & tcpTarget = static_cast<TcpSendTarget &>(*target);
        auto connection = static_cast<TcpConnection const *>(tcpTarget.Test_ActiveConnection())->weak_from_this();
        tcpTarget.Abort();
        expect(result.wait_for(3s) == std::future_status::ready) << fatal;
        expect(result.get());
        expect(TTestUtil::WaitUntil([&] { return connection.expired(); }, Common::TimeSpan::FromSeconds(2)));

        // The native lookup is still blocked. Another connection must be able to resolve.
        auto resolved = std::make_shared<std::promise<bool>>();
        auto ready = resolved->get_future();
        auto error = TcpTransportUtility::AsyncResolveHostNameAddress(L"localhost:1234", ResolveOptions::IPv4,
            [resolved](Common::ErrorCode status, std::vector<Common::Endpoint> addresses)
            {
                resolved->set_value(status.IsSuccess() && !addresses.empty() &&
                    addresses.front().IsIPv4() && addresses.front().Port == 1234);
            }, {});
        expect(error.IsSuccess()) << fatal;
        expect(ready.wait_for(2s) == std::future_status::ready) << fatal;
        expect(ready.get());
    };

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
