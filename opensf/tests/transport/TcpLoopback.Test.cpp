#include "Transport/ComponentImports.h"
#include "Transport/Message.h"
#include "Transport/TcpTransportTypes.h"
#include "Transport/TransportSecurity.h"
#include "../common/CertificateFixture.h"

import std;
import boost.ut;
import opensf.common.strings;
import opensf.servicemodel.deployment;

namespace
{
    using namespace boost::ut;
    using namespace Transport;
    using Common::StringUtility;

    struct identities
    {
        opensf::tests::test_store store;
        ssc::provider_context provider = ssc::provider_context::create().value();

        identities()
        {
            std::filesystem::permissions(store.directory, std::filesystem::perms::owner_all);
        }

        std::wstring add(char const * path)
        {
            using namespace ssc::crypto;
            auto key = private_key::generate_ec(provider, ec_curve::nist_p256, key_export_policy::exportable).value();
            auto cert = opensf::tests::issue_identity(key, 2040);
            opensf::tests::write_key(store.directory / path, key, cert.export_pem().value());
            return StringUtility::Utf8ToUtf16(to_hex(cert.legacy_sha1_thumbprint().value()));
        }

        SecuritySettings settings(std::wstring const & local, std::wstring const & remote) const
        {
            SecuritySettings result;
            auto error = SecuritySettings::FromConfiguration(L"X509", StringUtility::Utf8ToUtf16(store.directory.native()),
                L"LocalMachine", L"FindByThumbprint", local, L"", L"EncryptAndSign", remote, {}, {},
                L"", L"", L"", L"", result);
            expect(error.IsSuccess()) << fatal;
            return result;
        }
    };

    enum class rejection { none, wrong_server_pin, wrong_client_pin, untrusted };

    void round_trip(TcpDatagramTransportSPtr const & server, TcpDatagramTransportSPtr const & client,
        std::wstring payload, rejection reject = rejection::none)
    {
        auto received = std::make_shared<std::promise<MessageUPtr>>();
        auto result = received->get_future();
        auto dispatched = std::make_shared<std::atomic_bool>(false);
        server->SetMessageHandler([weak = TcpDatagramTransportWPtr(server), received, dispatched](
            MessageUPtr & request, ISendTarget::SPtr const & sender)
        {
            *dispatched = true;
            auto transport = weak.lock();
            ServiceModel::ApplicationIdentifier body;
            if (!transport || request->Action != L"Echo" || !request->GetBody(body))
            {
                received->set_exception(std::make_exception_ptr(std::runtime_error("Cannot decode TCP request")));
                return;
            }
            auto reply = std::make_unique<Message>(body);
            reply->Headers.Add(ActionHeader(L"EchoReply"));
            reply->Headers.Add(RelatesToHeader(request->MessageId));
            if (!transport->SendOneWay(sender, std::move(reply)).IsSuccess()) received->set_value(nullptr);
        });
        client->SetMessageHandler([received](MessageUPtr & reply, ISendTarget::SPtr const &)
        {
            received->set_value(std::move(reply));
        });
        auto fault = std::make_shared<Common::AutoResetEvent>(false);
        client->SetConnectionFaultHandler([fault](ISendTarget const &, Common::ErrorCode error)
        {
            if (!error.IsSuccess()) fault->Set();
        });
        expect(server->Start().IsSuccess()) << fatal;
        auto stopServer = Common::OnScopeExit([&] { server->Stop(Common::TimeSpan::FromSeconds(2)); });
        expect(client->Start().IsSuccess()) << fatal;
        auto stopClient = Common::OnScopeExit([&] { client->Stop(Common::TimeSpan::FromSeconds(2)); });
        auto target = client->ResolveTarget(server->ListenAddress());
        expect(target != nullptr) << fatal;
        ServiceModel::ApplicationIdentifier const expected(payload, 42);
        auto request = std::make_unique<Message>(expected);
        MessageId const id;
        request->Headers.Add(ActionHeader(L"Echo"));
        request->Headers.Add(MessageIdHeader(id));
        expect(client->SendOneWay(target, std::move(request)).IsSuccess()) << fatal;
        if (reject != rejection::none)
        {
            expect(fault->WaitOne(Common::TimeSpan::FromSeconds(10))) << fatal;
            expect(!dispatched->load());
            auto denied = reject == rejection::wrong_client_pin ? server : client;
            expect(denied->Security()->SscHandshakeCount() == 0u);
            return;
        }
        expect(result.wait_for(std::chrono::seconds(10)) == std::future_status::ready) << fatal;
        auto reply = result.get();
        expect(reply != nullptr) << "Cannot send TCP reply" << fatal;
        expect(reply->Action == L"EchoReply") << fatal;
        expect(reply->RelatesTo == id) << fatal;
        ServiceModel::ApplicationIdentifier actual;
        expect(reply->GetBody(actual)) << fatal;
        expect(actual == expected) << fatal;
    }

    void secure_round_trip(bool sscClient, bool sscServer, rejection reject = rejection::none)
    {
        identities certs;
        auto listener = certs.add("listener.pem");
        auto caller = certs.add("caller.pem");
        auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
        auto client = TcpDatagramTransport::CreateClient();
        auto configure = [](auto const & transport, SecuritySettings const & settings, bool useSsc)
        {
            auto error = useSsc ? transport->SetSscSecurity(settings) : transport->SetSecurity(settings);
            expect(error.IsSuccess()) << fatal;
            expect(transport->Security()->UsesSscTls() == useSsc);
        };
        auto serverPin = reject == rejection::wrong_server_pin ? caller : listener;
        if (reject == rejection::untrusted) serverPin += L"?true";
        configure(server, certs.settings(listener, reject == rejection::wrong_client_pin ? listener : caller), sscServer);
        configure(client, certs.settings(caller, serverPin), sscClient);
        round_trip(server, client, std::wstring(33000, L'x'), reject);
        if (reject == rejection::none)
        {
            expect(client->Security()->SscHandshakeCount() == (sscClient ? 1u : 0u));
            expect(server->Security()->SscHandshakeCount() == (sscServer ? 1u : 0u));
        }
    }
}

int main()
{
    using namespace boost::ut;
    using namespace Transport;

    "LegacyTlsRoundTrip"_test = [] { secure_round_trip(false, false); };
    "SscClientRoundTrip"_test = [] { secure_round_trip(true, false); };
    "SscServerRoundTrip"_test = [] { secure_round_trip(false, true); };
    "SscMutualRoundTrip"_test = [] { secure_round_trip(true, true); };
    "SscRejectsWrongServerPin"_test = [] { secure_round_trip(true, true, rejection::wrong_server_pin); };
    "SscRejectsWrongClientPin"_test = [] { secure_round_trip(true, true, rejection::wrong_client_pin); };
    "SscRequiresTrustedChainWhenRequested"_test = [] { secure_round_trip(true, true, rejection::untrusted); };

    "SscRejectsUnsupportedPolicyAndRetainsCredentialsOnFailedRefresh"_test = []
    {
        identities certs;
        auto listener = certs.add("listener.pem");
        auto caller = certs.add("caller.pem");
        auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
        auto client = TcpDatagramTransport::CreateClient();
        auto unsupported = certs.settings(listener, caller);
        unsupported.SetX509CertChainFlagCallback([] { return 0x40000000u; });
        expect(!server->SetSscSecurity(unsupported).IsSuccess());
        expect(!server->SetSscSecurity(certs.settings(listener, L"")).IsSuccess());
        expect(server->SetSscSecurity(certs.settings(listener, caller)).IsSuccess()) << fatal;
        expect(client->SetSscSecurity(certs.settings(caller, listener)).IsSuccess()) << fatal;
        certs.store.write("malformed.pem", "not a certificate");
        expect(!server->SetSscSecurity(certs.settings(listener, caller)).IsSuccess());
        server->Security()->RefreshX509CredentialsIfNeeded();
        round_trip(server, client, L"Retained");
        expect(server->Security()->SscHandshakeCount() == 1u);
    };

    "TcpEndpointPorts"_test = []
    {
        Common::Endpoint endpoint;
        expect(TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:0", endpoint).IsSuccess()) << fatal;
        expect(eq(endpoint.Port, 0)) << fatal;
        expect(TcpTransportUtility::TryParseEndpointString(L"127.0.0.1:65535/replica", endpoint).IsSuccess()) << fatal;
        expect(eq(endpoint.Port, 65535)) << fatal;
        expect(!TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:65536")) << fatal;
        expect(!TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:-1")) << fatal;
        expect(!TcpTransportUtility::IsValidEndpointString(L"127.0.0.1:")) << fatal;
    };

    "TcpLoopbackRoundTrip"_test = []
    {
        round_trip(TcpDatagramTransport::Create(L"127.0.0.1:0"),
            TcpDatagramTransport::CreateClient(), L"Loopback\U0001F30D");
    };
}
