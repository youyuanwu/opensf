#include "Transport/ComponentImports.h"
#include "Transport/Message.h"
#include "Transport/ClientRoleHeader.h"
#include "Transport/TcpTransportTypes.h"
#include "Transport/TransportSecurity.h"
#include <openssl/x509.h>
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

        std::wstring add(char const * path, int expiryYear = 2040)
        {
            using namespace ssc::crypto;
            auto key = private_key::generate_ec(provider, ec_curve::nist_p256, key_export_policy::exportable).value();
            return add(path, key, expiryYear);
        }

        std::wstring add(char const * path, ssc::crypto::private_key const & key, int expiryYear)
        {
            auto cert = opensf::tests::issue_identity(key, expiryYear);
            opensf::tests::write_key(store.directory / path, key, cert.export_pem().value());
            return StringUtility::Utf8ToUtf16(ssc::crypto::to_hex(cert.legacy_sha1_thumbprint().value()));
        }

        SecuritySettings settings(std::wstring const & local, std::wstring const & remote,
            std::wstring const & secondary = {}, Common::SecurityConfig::X509NameMap const & names = {},
            Common::SecurityConfig::IssuerStoreKeyValueMap const & stores = {}) const
        {
            SecuritySettings result;
            auto error = SecuritySettings::FromConfiguration(L"X509", StringUtility::Utf8ToUtf16(store.directory.native()),
                L"LocalMachine", L"FindByThumbprint", local, secondary, L"EncryptAndSign", remote, names, stores,
                L"", L"", L"", L"", result);
            expect(error.IsSuccess()) << fatal;
            return result;
        }
    };

    enum class rejection { none, wrong_server_pin, wrong_client_pin, untrusted };

    RoleMask::Enum client_role(Message & message)
    {
        if (!message.SecurityContextPtr()) return RoleMask::None;
        bool admin = message.IsInRole(RoleMask::Admin);
        bool user = message.IsInRole(RoleMask::User);
        if (admin == user) return admin ? RoleMask::All : RoleMask::None;
        return admin ? RoleMask::Admin : RoleMask::User;
    }

    void round_trip(TcpDatagramTransportSPtr const & server, TcpDatagramTransportSPtr const & client,
        std::wstring payload, rejection reject = rejection::none, RoleMask::Enum expectedRole = RoleMask::None)
    {
        auto received = std::make_shared<std::promise<MessageUPtr>>();
        auto result = received->get_future();
        auto dispatched = std::make_shared<std::atomic_bool>(false);
        auto observed = std::make_shared<std::atomic<RoleMask::Enum>>(RoleMask::None);
        server->SetMessageHandler([weak = TcpDatagramTransportWPtr(server), received, dispatched, observed](
            MessageUPtr & request, ISendTarget::SPtr const & sender)
        {
            *dispatched = true;
            *observed = client_role(*request);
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
        if (expectedRole == RoleMask::User) request->Headers.Add(ClientRoleHeader(RoleMask::Admin));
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
        expect(observed->load() == expectedRole) << fatal;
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

    void pinned_client_roles(bool sscServer, bool sscClient)
    {
        identities certs;
        auto listener = certs.add("listener.pem");
        auto user = certs.add("user.pem");
        auto admin = certs.add("admin.pem");
        auto other = certs.add("other.pem");
        auto probe = [&](std::wstring const & caller, std::wstring const & adminPin, RoleMask::Enum role)
        {
            auto inbound = certs.settings(listener, user);
            expect(inbound.EnableAdminRole(adminPin, {}, L"").IsSuccess()) << fatal;
            auto outbound = certs.settings(caller, listener);
            auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
            auto client = TcpDatagramTransport::CreateClient();
            expect((sscServer ? server->SetSscSecurity(inbound) : server->SetSecurity(inbound)).IsSuccess()) << fatal;
            expect((sscClient ? client->SetSscSecurity(outbound) : client->SetSecurity(outbound)).IsSuccess()) << fatal;
            round_trip(server, client, L"Role", role == RoleMask::None ? rejection::wrong_client_pin : rejection::none, role);
            if (role != RoleMask::None)
                expect(server->Security()->SscHandshakeCount() == (sscServer ? 1u : 0u));
        };
        probe(user, admin, RoleMask::User);
        probe(admin, admin, RoleMask::Admin);
        if (sscServer && sscClient)
        {
            probe(user, L"", RoleMask::User);
            probe(user, user + L"?true", RoleMask::User);
            probe(other, admin, RoleMask::None);
        }
    }

    void peer_round_trip(bool useSsc, bool reuseKey, bool enabled, bool explicitPins)
    {
        using namespace ssc::crypto;
        auto & config = Common::SecurityConfig::GetConfig();
        auto saved = config.ImplicitPeerTrustEnabled;
        config.ImplicitPeerTrustEnabled = true;
        auto restore = Common::OnScopeExit([&] { config.ImplicitPeerTrustEnabled = saved; });

        identities certs;
        auto key = private_key::generate_ec(certs.provider, ec_curve::nist_p256, key_export_policy::exportable).value();
        auto listener = certs.add("listener.pem", key, 2040);
        auto caller = reuseKey ? certs.add("renewed.pem", key, 2050) : certs.add("rotated.pem", 2050);
        expect(!std::ranges::equal(listener, caller)) << fatal;
        auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
        auto client = TcpDatagramTransport::Create(L"127.0.0.1:0");
        auto configure = [&](auto const & transport, SecuritySettings settings)
        {
            settings.EnablePeerToPeerMode();
            auto error = useSsc ? transport->SetSscSecurity(settings) : transport->SetSecurity(settings);
            expect(error.IsSuccess()) << fatal;
        };
        configure(server, certs.settings(listener, explicitPins ? caller : L""));
        // The inactive secondary has the remote key and must never grant membership.
        configure(client, certs.settings(caller, explicitPins ? listener : L"", listener));
        config.ImplicitPeerTrustEnabled = enabled;
        bool admit = (reuseKey && enabled) || explicitPins;
        round_trip(server, client, L"Peer", admit ? rejection::none : rejection::wrong_server_pin);
        if (admit)
        {
            expect(server->Security()->SscHandshakeCount() == (useSsc ? 1u : 0u));
            expect(client->Security()->SscHandshakeCount() == (useSsc ? 1u : 0u));
        }
    }

    void with_named_peers(bool dualPurpose, auto test)
    {
        using namespace ssc::crypto;
        using namespace ssc::x509;
        using namespace std::chrono;
        identities certs;
        auto caKey = private_key::generate_ec(certs.provider, ec_curve::nist_p256, key_export_policy::exportable).value();
        auto caRequest = certificate_request::create("CN=Loopback CA", caKey, signature_scheme::ecdsa_p256_sha256).value();
        caRequest.add_extension(basic_constraints{true, 0}, true).value();
        caRequest.add_extension(key_usage{key_usage_flags::key_cert_sign}, true).value();
        auto ca = caRequest.create_self_signed(sys_days{2010y/January/1}, sys_days{2050y/January/1}).value();
        certs.store.write("trust.bundle", ca.export_pem().value());

        // SSC currently issues only self-signed certificates. Sign the test leaves with the disposable CA.
        auto decode = [](certificate const & cert)
        {
            auto cursor = reinterpret_cast<unsigned char const *>(cert.raw_data().data());
            std::unique_ptr<X509, decltype(&X509_free)> result(
                d2i_X509(nullptr, &cursor, cert.raw_data().size()), X509_free);
            expect(result != nullptr) << fatal;
            return result;
        };
        auto root = decode(ca);
        auto material = caKey.export_unencrypted_pkcs8().value();
        auto cursor = reinterpret_cast<unsigned char const *>(material.bytes().data());
        std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> signer(
            d2i_AutoPrivateKey(nullptr, &cursor, material.bytes().size()), EVP_PKEY_free);
        expect(signer != nullptr) << fatal;
        auto issue = [&](char const * path, char const * subject, char const * dns, bool dual)
        {
            auto key = private_key::generate_ec(certs.provider, ec_curve::nist_p256, key_export_policy::exportable).value();
            auto request = certificate_request::create(subject, key, signature_scheme::ecdsa_p256_sha256).value();
            subject_alternative_name san;
            san.dns_names.push_back(dns);
            request.add_extension(san, false).value();
            enhanced_key_usage usage{{enhanced_key_usage::client_auth}};
            if (dual) usage.purposes.emplace_back(enhanced_key_usage::server_auth);
            request.add_extension(usage, false).value();
            auto leaf = decode(request.create_self_signed(sys_days{2010y/January/1}, sys_days{2040y/January/1}).value());
            expect(X509_set_issuer_name(leaf.get(), X509_get_subject_name(root.get())) == 1) << fatal;
            expect(X509_sign(leaf.get(), signer.get(), EVP_sha256()) > 0) << fatal;
            auto size = i2d_X509(leaf.get(), nullptr);
            expect(size > 0) << fatal;
            ssc::bytes der(size);
            auto output = reinterpret_cast<unsigned char *>(der.data());
            expect(i2d_X509(leaf.get(), &output) == size) << fatal;
            auto cert = certificate_loader::load(certs.provider, der).value();
            opensf::tests::write_key(certs.store.directory / path, key, cert.export_pem().value());
            return StringUtility::Utf8ToUtf16(to_hex(cert.legacy_sha1_thumbprint().value()));
        };
        auto listener = issue("listener.pem", "CN=listener.test", "service.example.test", true);
        auto caller = issue("caller.pem", "CN=Fabric Client", "caller.example.test", dualPurpose);
        std::wstring previous;
        Common::Environment::GetEnvironmentVariable(L"SSL_CERT_FILE", previous, L"");
        expect(Common::Environment::SetEnvironmentVariable(L"SSL_CERT_FILE",
            StringUtility::Utf8ToUtf16((certs.store.directory / "trust.bundle").native()))) << fatal;
        auto restore = Common::OnScopeExit([&]
        {
            expect(Common::Environment::SetEnvironmentVariable(L"SSL_CERT_FILE", previous));
        });

        test(certs, listener, caller, ca, caRequest);
    }

    void named_round_trip(bool useSsc, bool dualPurpose, rejection reject = rejection::none)
    {
        with_named_peers(dualPurpose, [&](identities const & certs, auto const & listener, auto const & caller,
            auto const & ca, auto const &)
        {
            auto issuer = StringUtility::Utf8ToUtf16(ssc::crypto::to_hex(ca.legacy_sha1_thumbprint().value()));
            Common::SecurityConfig::X509NameMap clients, servers;
            auto matchDns = dualPurpose != (reject == rejection::wrong_client_pin);
            expect(clients.Add(matchDns ? L"caller.example.test" : L"FABRIC CLIENT", issuer).IsSuccess()) << fatal;
            expect(servers.Add(L"service.example.test",
                reject == rejection::wrong_server_pin ? caller : issuer).IsSuccess()) << fatal;
            expect(servers.Add(L"other.example.test", issuer).IsSuccess()) << fatal;
            auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
            auto client = TcpDatagramTransport::CreateClient();
            auto inbound = certs.settings(listener, L"", {}, clients);
            auto outbound = certs.settings(caller, L"", {}, servers);
            expect((useSsc ? server->SetSscSecurity(inbound) : server->SetSecurity(inbound)).IsSuccess()) << fatal;
            expect((useSsc ? client->SetSscSecurity(outbound) : client->SetSecurity(outbound)).IsSuccess()) << fatal;
            round_trip(server, client, L"Named peer", reject);
            if (reject == rejection::none)
            {
                expect(server->Security()->SscHandshakeCount() == (useSsc ? 1u : 0u));
                expect(client->Security()->SscHandshakeCount() == (useSsc ? 1u : 0u));
            }
        });
    }

    void named_client_roles(bool dualPurpose)
    {
        with_named_peers(dualPurpose, [&](identities const & certs, auto const & listener, auto const & caller,
            auto const & ca, auto const &)
        {
            auto issuer = StringUtility::Utf8ToUtf16(ssc::crypto::to_hex(ca.legacy_sha1_thumbprint().value()));
            for (bool match : {true, false})
            {
                Common::SecurityConfig::X509NameMap admins;
                expect(admins.Add(dualPurpose ? L"caller.example.test" : L"FABRIC CLIENT",
                    match ? issuer : listener).IsSuccess()) << fatal;
                auto inbound = certs.settings(listener, caller);
                expect(inbound.EnableAdminRole(L"", admins, L"").IsSuccess()) << fatal;
                auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
                auto client = TcpDatagramTransport::CreateClient();
                expect(server->SetSscSecurity(inbound).IsSuccess()) << fatal;
                expect(client->SetSscSecurity(certs.settings(caller, listener)).IsSuccess()) << fatal;
                round_trip(server, client, L"Named role", rejection::none, match ? RoleMask::Admin : RoleMask::User);
            }
        });
    }

    void refresh_issuers(bool checkRoles, identities const & certs, std::wstring const & listener,
        std::wstring const & caller, ssc::x509::certificate const & ca, ssc::x509::certificate_request const & caRequest)
    {
        using namespace std::chrono;
        opensf::tests::test_store issuers;
        issuers.write("issuer.pem", ca.export_pem().value());
        Common::SecurityConfig::IssuerStoreKeyValueMap stores;
        stores.Add(L"Loopback CA", StringUtility::Utf8ToUtf16(issuers.directory.native()));
        Common::SecurityConfig::X509NameMap names;
        names.Add(L"Fabric Client");
        auto inbound = certs.settings(listener, checkRoles ? caller : L"", {}, names, stores);
        if (checkRoles) expect(inbound.EnableAdminRole(L"", names, L"").IsSuccess()) << fatal;
        auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
        issuers.write("broken.pem", "invalid");
        expect(!server->SetSscSecurity(inbound).IsSuccess());
        expect(std::filesystem::remove(issuers.directory / "broken.pem")) << fatal;
        expect(server->SetSscSecurity(inbound).IsSuccess()) << fatal;
        auto security = server->Security();
        auto delivered = std::make_shared<Common::AutoResetEvent>(false);
        auto observed = std::make_shared<std::atomic<RoleMask::Enum>>(RoleMask::None);
        server->SetMessageHandler([delivered, observed](MessageUPtr & message, ISendTarget::SPtr const &)
        {
            *observed = client_role(*message);
            delivered->Set();
        });

        auto & config = Common::SecurityConfig::GetConfig();
        auto saved = config.CertificateMonitorInterval;
        config.CertificateMonitorInterval = Common::TimeSpan::FromMilliseconds(250);
        auto started = server->Start();
        config.CertificateMonitorInterval = saved;
        expect(started.IsSuccess()) << fatal;
        auto stop = Common::OnScopeExit([&] { server->Stop(Common::TimeSpan::FromSeconds(2)); });

        auto connect = [&]
        {
            auto client = TcpDatagramTransport::CreateClient();
            client->SetMessageHandler([](MessageUPtr &, ISendTarget::SPtr const &) {});
            expect(client->SetSscSecurity(certs.settings(caller, listener)).IsSuccess()) << fatal;
            expect(client->Start().IsSuccess()) << fatal;
            return client;
        };
        auto probe = [&](auto const & client, auto const & target)
        {
            auto message = std::make_unique<Message>();
            message->Headers.Add(ActionHeader(L"Probe"));
            expect(client->SendOneWay(target, std::move(message)).IsSuccess()) << fatal;
        };
        auto established = connect();
        auto stopEstablished = Common::OnScopeExit([&] { established->Stop(Common::TimeSpan::FromSeconds(2)); });
        auto target = established->ResolveTarget(server->ListenAddress());
        probe(established, target);
        expect(delivered->WaitOne(Common::TimeSpan::FromSeconds(5))) << fatal;
        if (checkRoles) expect(observed->load() == RoleMask::Admin);

        auto fresh = [&](bool issuerMatches)
        {
            auto client = connect();
            auto stopClient = Common::OnScopeExit([&] { client->Stop(Common::TimeSpan::FromSeconds(2)); });
            auto fault = std::make_shared<Common::AutoResetEvent>(false);
            client->SetConnectionFaultHandler([fault](ISendTarget const &, Common::ErrorCode error)
            {
                if (!error.IsSuccess()) fault->Set();
            });
            auto before = security->SscHandshakeCount();
            probe(client, client->ResolveTarget(server->ListenAddress()));
            bool admit = issuerMatches || checkRoles;
            if (admit)
            {
                expect(delivered->WaitOne(Common::TimeSpan::FromSeconds(5))) << fatal;
                if (checkRoles) expect(observed->load() == (issuerMatches ? RoleMask::Admin : RoleMask::User));
            }
            else
            {
                expect(fault->WaitOne(Common::TimeSpan::FromSeconds(5))) << fatal;
                expect(!delivered->WaitOne(Common::TimeSpan::Zero));
            }
            expect(server->Security() == security && security->UsesSscTls());
            expect(security->SscHandshakeCount() == before + (admit ? 1u : 0u));
        };
        auto waitForScan = [&]
        {
            // A scan already in progress may have read the old directory contents.
            auto required = security->SscIssuerScanCount() + 2;
            auto limit = steady_clock::now() + 5s;
            while (security->SscIssuerScanCount() < required && steady_clock::now() < limit)
                std::this_thread::sleep_for(20ms);
            expect(security->SscIssuerScanCount() >= required) << fatal;
        };
        issuers.write("broken.pem", "invalid");
        expect(std::filesystem::remove(issuers.directory / "issuer.pem")) << fatal;
        waitForScan();
        fresh(true);
        auto unrelated = ssc::x509::certificate_request::create("CN=Unrelated", ca.get_private_key().value(),
            ssc::crypto::signature_scheme::ecdsa_p256_sha256).value();
        auto other = unrelated.create_self_signed(sys_days{2010y/January/1}, sys_days{2050y/January/1}).value();
        issuers.write("other.pem", other.export_pem().value());
        expect(std::filesystem::remove(issuers.directory / "broken.pem")) << fatal;
        waitForScan();
        fresh(false);
        probe(established, target);
        expect(delivered->WaitOne(Common::TimeSpan::FromSeconds(5))) << fatal;
        if (checkRoles) expect(observed->load() == RoleMask::Admin);
        expect(established->Security()->SscHandshakeCount() == 1u);
        auto renewal = caRequest.create_self_signed(sys_days{2010y/January/1}, sys_days{2051y/January/1}).value();
        issuers.write("renewal.pem", renewal.export_pem().value());
        waitForScan();
        fresh(true);
    }

    void renew_listener(bool useSecondaryIfNewer)
    {
        auto & config = Common::SecurityConfig::GetConfig();
        auto saved = config.UseSecondaryIfNewer;
        config.UseSecondaryIfNewer = useSecondaryIfNewer;
        auto restore = Common::OnScopeExit([&] { config.UseSecondaryIfNewer = saved; });

        identities certs;
        auto primary = certs.add("primary.pem");
        auto secondary = certs.add(useSecondaryIfNewer ? "next.pending" : "next.pem", 2050);
        auto caller = certs.add("client.pem");
        auto server = TcpDatagramTransport::Create(L"127.0.0.1:0");
        auto received = std::make_shared<Common::AutoResetEvent>(false);
        server->SetMessageHandler([received](MessageUPtr & message, ISendTarget::SPtr const &)
        {
            if (message->Action == L"Probe") received->Set();
        });
        expect(server->SetSscSecurity(certs.settings(primary, caller, secondary)).IsSuccess()) << fatal;
        expect(server->Start().IsSuccess()) << fatal;
        auto stopServer = Common::OnScopeExit([&] { server->Stop(Common::TimeSpan::FromSeconds(2)); });
        auto connect = [&](std::wstring const & onlyPin)
        {
            auto client = TcpDatagramTransport::CreateClient();
            client->SetMessageHandler([](MessageUPtr &, ISendTarget::SPtr const &) {});
            expect(client->SetSscSecurity(certs.settings(caller, onlyPin)).IsSuccess()) << fatal;
            expect(client->Start().IsSuccess()) << fatal;
            return client;
        };
        auto probe = [&](auto const & client, auto const & target)
        {
            auto message = std::make_unique<Message>();
            message->Headers.Add(ActionHeader(L"Probe"));
            expect(client->SendOneWay(target, std::move(message)).IsSuccess()) << fatal;
            expect(received->WaitOne(Common::TimeSpan::FromSeconds(5))) << fatal;
            expect(client->Security()->SscHandshakeCount() == 1u);
        };

        auto established = connect(primary);
        auto stopEstablished = Common::OnScopeExit([&] { established->Stop(Common::TimeSpan::FromSeconds(2)); });
        auto target = established->ResolveTarget(server->ListenAddress());
        probe(established, target);

        auto const & directory = certs.store.directory;
        if (useSecondaryIfNewer)
            std::filesystem::rename(directory / "next.pending", directory / "next.pem");
        else
            expect(std::filesystem::remove(directory / "primary.pem")) << fatal;
        server->Security()->RefreshX509CredentialsIfNeeded();
        probe(established, target);
        expect(server->Security()->SscHandshakeCount() == 1u);

        auto fresh = connect(secondary);
        auto stopFresh = Common::OnScopeExit([&] { fresh->Stop(Common::TimeSpan::FromSeconds(2)); });
        probe(fresh, fresh->ResolveTarget(server->ListenAddress()));
        expect(server->Security()->SscHandshakeCount() == 2u);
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
    "LegacyAndSscAssignClientRolesFromPins"_test = []
    {
        for (bool server : {false, true})
            for (bool client : {false, true})
                pinned_client_roles(server, client);
    };
    "SscAdminNamesRequireThePairedIssuer"_test = []
    {
        named_client_roles(false);
        named_client_roles(true);
    };
    "LegacyAndSscImplicitPeersAcceptRenewalWithTheSameKey"_test = []
    {
        peer_round_trip(false, true, true, false);
        peer_round_trip(true, true, true, false);
    };
    "SscPeerRejectsRotatedKeyEvenIfSecondaryMatches"_test = [] { peer_round_trip(true, false, true, false); };
    "SscPeerHonorsDynamicDisableAndExplicitPins"_test = []
    {
        peer_round_trip(true, true, false, false);
        peer_round_trip(true, false, false, true);
    };
    "LegacyAndSscUseClientCnUnlessServerEkuIsPresent"_test = []
    {
        for (bool useSsc : {false, true})
        {
            named_round_trip(useSsc, false);
            named_round_trip(useSsc, true);
            named_round_trip(useSsc, false, rejection::wrong_client_pin);
            named_round_trip(useSsc, true, rejection::wrong_client_pin);
            named_round_trip(useSsc, true, rejection::wrong_server_pin);
        }
    };
    "SscMonitorRefreshesIssuerKeysForNewConnections"_test = []
    {
        with_named_peers(false, std::bind_front(refresh_issuers, false));
    };
    "SscMonitorRefreshesAdminIssuersForNewConnections"_test = []
    {
        with_named_peers(false, std::bind_front(refresh_issuers, true));
    };
    "SscRenewalFallsBackAfterPrimaryRemoval"_test = [] { renew_listener(false); };
    "SscRenewalPrefersNewerSecondaryDuringOverlap"_test = [] { renew_listener(true); };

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
        auto peer = certs.settings(listener, caller);
        peer.EnablePeerToPeerMode();
        expect(peer.EnableAdminRole(caller, {}, L"").IsSuccess()) << fatal;
        expect(!server->SetSscSecurity(peer).IsSuccess());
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
