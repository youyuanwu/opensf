#include "Transport/ComponentImports.h"
#include "Transport/SecurityContextDeclarations.h"
#include "Transport/TransportSecurity.h"
#include "Transport/TcpTransportTypes.h"
#include "Transport/IConnection.h"
#include "Transport/ClientAuthHeader.h"

import std;
import ssc.tls;
import opensf.common.certificates;
import opensf.common.strings;
import opensf.common.tracing;
import opensf.transport.authorization;
import opensf.transport.credentials;
import opensf.transport.tls;
import opensf.win32.errors;

using namespace Common;
using namespace Transport;

namespace
{
    namespace auth = opensf::transport::authorization;
    namespace creds = opensf::transport::credentials;
    namespace tls = opensf::transport::tls;
    StringLiteral const TraceType("SecurityContextSsc");

    DateTime ToDateTime(std::chrono::sys_seconds instant)
    {
        return DateTime::FromUnixTime(instant.time_since_epoch().count(), 0);
    }

    ErrorCode SscError(ssc::error const & error)
    {
        return ErrorCode(ErrorCodeValue::OperationFailed, wformatString("SSC {0}: {1} (native {2})",
            std::string(error.operation), error.code.message(), error.native_code));
    }

    ssc::result<bool> MatchPeerKey(ssc::x509::certificate const & local, ssc::x509::certificate const & remote)
    {
        if (!SecurityConfig::GetConfig().ImplicitPeerTrustEnabled) return false;
        return auth::match_peer_key_value(local, remote);
    }

    using IssuerStores = std::map<std::string, std::set<std::string>>;

    struct PeerPolicy
    {
        auth::certificate_policy admission;
        IssuerStores stores;
    };

    ssc::result<PeerPolicy> MakePolicy(SecuritySettings const & settings)
    {
        std::vector<auth::thumbprint_pin> pins;
        for (auto const & pin : settings.RemoteCertThumbprints().Value())
            pins.push_back({{pin.Hash(), pin.Hash() + pin.HashSizeInBytes()}, pin.CertChainShouldBeVerified()});

        std::vector<auth::name_rule> names;
        auto const & remote = settings.RemoteX509Names();
        auto const & configured = settings.RemoteCertIssuers();
        IssuerStores stores;
        for (auto it = configured.CBegin(); it != configured.CEnd(); ++it)
        {
            auto subject = it->first;
            StringUtility::TrimWhitespaces(subject);
            if (remote.IsEmpty() || it->second.empty() || (!it->first.empty() && subject.empty()) ||
                subject.contains(L'=') || subject.contains(L'\0'))
                return std::unexpected(ssc::error{ssc::errc::invalid_argument, "expected issuer CN and store"});
            for (auto directory : it->second)
            {
                StringUtility::TrimWhitespaces(directory);
                if (!directory.starts_with(L'/') || directory.contains(L'\0'))
                    return std::unexpected(ssc::error{ssc::errc::invalid_argument, "expected absolute issuer directory"});
                stores[StringUtility::Utf16ToUtf8(directory)].insert(StringUtility::Utf16ToUtf8(subject));
            }
        }
        for (auto it = remote.CBegin(); it != remote.CEnd(); ++it)
        {
            auto const & [name, issuers] = *it;
            auth::name_rule rule{StringUtility::Utf16ToUtf8(name), {}};
            // FromConfiguration populates legacy keys. Resolve them again from the configured stores with SSC.
            auto thumbprints = issuers.ToStrings();
            if (stores.empty() ? thumbprints.size() != issuers.Size() : !thumbprints.empty())
                return std::unexpected(ssc::error{ssc::errc::invalid_argument, "unsupported issuer identity"});
            for (auto const & text : thumbprints)
            {
                Thumbprint pin;
                if (!pin.Initialize(text).IsSuccess())
                    return std::unexpected(ssc::error{ssc::errc::invalid_argument, "invalid issuer thumbprint"});
                rule.issuer_thumbprints.emplace_back(pin.Hash(), pin.Hash() + pin.HashSizeInBytes());
            }
            names.push_back(std::move(rule));
        }
        auto admission = auth::certificate_policy::create(std::move(pins), std::move(names),
            settings.IsRemotePeer() ? MatchPeerKey : nullptr);
        if (!admission) return std::unexpected(admission.error());
        return PeerPolicy{std::move(*admission), std::move(stores)};
    }

    class SecurityContextSsc final : public SecurityContext
    {
    public:
        SecurityContextSsc(IConnectionSPtr const & connection, TransportSecuritySPtr const & security,
            std::wstring const & address, ListenInstance const & instance, creds::rotation const & source,
            std::shared_ptr<auth::certificate_policy const> policy, std::atomic_uint64_t & accepted)
            : SecurityContext(connection, security, address, instance), source_(source), policy_(std::move(policy)), accepted_(accepted)
        {
        }

        ErrorCode EncryptFrame(ByteBuffer2 const & plaintext, ByteBuffer2 & encrypted) override
        {
            auto wire = adapter_->encrypt_frame({plaintext.data(), plaintext.size()});
            if (!wire) return SscError(wire.error());
            ByteBuffer2 buffer(wire->size());
            std::ranges::copy(*wire, buffer.data());
            encrypted = std::move(buffer);
            return ErrorCodeValue::Success;
        }

        SecurityStatus DecodeMessage(bique<std::byte> & input, bique<std::byte> & plaintext) override
        {
            auto cursor = input.begin();
            auto end = input.end();
            while (cursor != end)
            {
                auto size = std::min<std::size_t>(cursor.fragment_size(), end - cursor);
                auto step = adapter_->decrypt({&*cursor, size});
                if (!step) return Fail(step.error());
                plaintext.append(step->plaintext.begin(), step->plaintext.size());
                cursor += step->consumed;
                if (step->control_pending)
                {
                    input.truncate_before(cursor);
                    return SEC_I_CONTINUE_NEEDED;
                }
            }
            input.truncate_before(end);
            return SEC_E_OK;
        }

        ErrorCode TakeTlsControl(bool shutdown, std::vector<std::byte> & output) override
        {
            auto wire = shutdown ? adapter_->shutdown() : adapter_->take_control();
            if (!wire) return SscError(wire.error());
            output = std::move(*wire);
            return ErrorCodeValue::Success;
        }

        SecurityStatus AuthorizeRemoteEnd() override
        {
            auto peer = adapter_->peer();
            if (!peer || !peer->accepted || !peer->certificate ||
                peer->stages.callback != ssc::tls::validation_stage_status::passed)
                return Common::HResultValues::OperationFailed;
            ++accepted_;
            WriteInfo(TraceType, id_, "SSC mutual TLS accepted, inbound={0}", inbound_);
            return SEC_E_OK;
        }

        SecurityStatus DecodeMessage(MessageUPtr &) override { return Common::HResultValues::OperationFailed; }
        SecurityStatus ProcessClaimsMessage(MessageUPtr &) override { return SEC_E_OK; }
        void CompleteClaimsRetrieval(ErrorCode const &, std::wstring const &) override { Assert::CodingError("SSC claims"); }
        void CompleteClientAuth(ErrorCode const &, SecuritySettings::RoleClaims const &, TimeSpan) override
        {
            Assert::CodingError("SSC claims");
        }
        bool AccessCheck(AccessControl::FabricAcl const &, std::uint32_t) const override { return false; }

    private:
        SecurityStatus Fail(ssc::error const & error)
        {
            auto failure = SscError(error);
            WriteWarning(TraceType, id_, "{0}: {1}", failure, failure.Message);
            return Common::HResultValues::OperationFailed;
        }

        void OnInitialize() override
        {
            std::wstring host;
            if (!inbound_)
            {
                Endpoint endpoint;
                std::uint16_t port;
                if (TcpTransportUtility::TryParseEndpointString(targetName_, endpoint).IsSuccess())
                    host = endpoint.GetIpString();
                else if (!TcpTransportUtility::TryParseHostNameAddress(targetName_, host, port))
                {
                    WriteError(TraceType, id_, "Invalid SSC target address: {0}", targetName_);
                    return;
                }
            }
            auto usage = inbound_ ? ssc::tls::role::server : ssc::tls::role::client;
            auto session = tls::session::create(source_, usage, [&](auto const & local) -> tls::options
            {
                if (inbound_) return policy_->server_options(local);
                return policy_->client_options(StringUtility::Utf16ToUtf8(host), local);
            });
            if (!session)
            {
                Fail(session.error());
                return;
            }
            contextExpiration_ = ToDateTime(session->local_expiration().value());
            adapter_.emplace(std::move(*session));
        }

        SecurityStatus OnNegotiateSecurityContext(MessageUPtr const & input, PSecBufferDesc buffers,
            MessageUPtr & output) override
        {
            ClientAuthHeader claims;
            if (!adapter_ || !FramingProtectionEnabled() || transportSecurity_->Settings().X509CertChainFlags() ||
                (inbound_ && input && input->Headers.TryReadFirst(claims)))
            {
                WriteWarning(TraceType, id_, "SSC negotiation requires an initialized mutual TLS context and supported policy");
                return Common::HResultValues::OperationFailed;
            }

            ByteBuffer token;
            auto status = GetMergedMessageBody(input, token);
            if (FAILED(status)) return status;
            auto step = adapter_->negotiate(token);
            if (!step)
            {
                auto peer = adapter_->peer();
                if (peer && !peer->accepted)
                {
                    WriteWarning(TraceType, id_, "SSC rejected peer certificate, policy errors={0}",
                        std::to_underlying(peer->errors));
                    return SEC_E_CERT_UNKNOWN;
                }
                return Fail(step.error());
            }
            if (!std::in_range<std::uint32_t>(step->token.size()))
                return opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow);
            negotiationState_ = step->complete ? SEC_E_OK : SEC_I_CONTINUE_NEEDED;
            if (!step->token.empty())
            {
                auto data = std::make_unique_for_overwrite<std::byte[]>(step->token.size());
                std::ranges::copy(step->token, data.get());
                buffers->pBuffers[0].cbBuffer = static_cast<std::uint32_t>(step->token.size());
                buffers->pBuffers[0].pvBuffer = data.release();
                output = CreateSecurityNegoMessage(buffers);
            }
            return negotiationState_;
        }

        SecurityStatus OnNegotiationSucceeded(SecPkgContext_NegotiationInfo const &) override { return SEC_E_OK; }

        creds::rotation const & source_;
        std::shared_ptr<auth::certificate_policy const> policy_;
        std::atomic_uint64_t & accepted_;
        std::optional<tls::frame_adapter> adapter_;
    };

    class SscProvider final : public TlsProvider
    {
    public:
        SscProvider(ssc::provider_context provider, bool clientOnly, creds::settings config, PeerPolicy policy)
            : provider_(provider), source_(provider, clientOnly ? creds::required_roles::client : creds::required_roles::both),
              config_(std::move(config)), stores_(std::move(policy.stores)),
              policy_(std::make_shared<auth::certificate_policy const>(std::move(policy.admission)))
        {
        }

        ErrorCode Refresh(bool & changed) override
        {
            auto result = source_.refresh(config_);
            if (!result) return SscError(result.error());
            // Client and server may fall back independently. Report the first expiry.
            auto const & client = result->active->client.usable.front();
            auto const & servers = result->active->server.usable;
            auto const & local = !servers.empty() && servers.front().expires < client.expires
                ? servers.front() : client;
            expiration = ToDateTime(local.expires);
            thumbprint = StringUtility::Utf8ToUtf16(ssc::crypto::to_hex(local.thumbprint));
            changed = result->identities_changed;
            return ErrorCodeValue::Success;
        }

        ErrorCode RefreshIssuers() override
        {
            if (stores_.empty()) return ErrorCodeValue::Success;
            auth::issuer_keys keys;
            opensf::common::certificates::store_options options;
            options.certificate_extension = config_.store.certificate_extension;
            for (auto const & [directory, subjects] : stores_)
            {
                options.x509_folder = directory;
                auto certificates = opensf::common::certificates::discover_store(provider_, "My", options);
                if (!certificates) return SscError(certificates.error());
                if (subjects.contains(""))
                {
                    auto added = keys.add(*certificates);
                    if (!added) return SscError(added.error());
                    continue;
                }
                for (auto const & subject : subjects)
                {
                    auto matches = certificates->find(ssc::x509::by_common_name{subject});
                    if (!matches) return SscError(matches.error());
                    auto added = keys.add(*matches);
                    if (!added) return SscError(added.error());
                }
            }

            auto next = std::make_shared<auth::certificate_policy>(*Policy());
            next->restrict_issuers(std::move(keys));
            std::lock_guard lock(policyLock_);
            policy_ = std::move(next);
            return ErrorCodeValue::Success;
        }

        SecurityContextSPtr CreateContext(IConnectionSPtr const & connection, TransportSecuritySPtr const & security,
            std::wstring const & address, ListenInstance const & instance) override
        {
            return std::make_shared<SecurityContextSsc>(connection, security, address, instance, source_, Policy(), accepted);
        }

    private:
        std::shared_ptr<auth::certificate_policy const> Policy()
        {
            std::lock_guard lock(policyLock_);
            return policy_;
        }

        ssc::provider_context provider_;
        creds::rotation source_;
        creds::settings config_;
        IssuerStores stores_;
        std::mutex policyLock_;
        std::shared_ptr<auth::certificate_policy const> policy_;
    };
}

static bool SupportsSscSettings(SecuritySettings const & settings)
{
    auto const & find = settings.X509FindValue();
    if (!find || find->Type() != X509FindType::FindByThumbprint) return false;
    auto const & secondary = find->Secondary();
    if (secondary && (secondary->Type() != X509FindType::FindByThumbprint || secondary->Secondary())) return false;

    return settings.SecurityProvider() == SecurityProvider::Ssl &&
        settings.ProtectionLevel() == ProtectionLevel::EncryptAndSign && settings.FramingProtectionEnabled() &&
        !settings.IsClientRoleInEffect() && !settings.ClaimBasedClientAuthEnabled() &&
        settings.AdminClientCertThumbprints().Value().empty() && settings.AdminClientX509Names().IsEmpty() &&
        !settings.X509CertChainFlags() &&
        !settings.IsSelfGeneratedCert() && settings.X509StoreLocation() == X509StoreLocation::LocalMachine;
}

bool TransportSecurity::SupportsSscTls(SecuritySettings const & settings)
{
    return SupportsSscSettings(settings) && MakePolicy(settings).has_value();
}

ErrorCode TcpDatagramTransport::SetSscSecurity(SecuritySettings const & settings)
{
    auto const & factory = BufferFactory();
    if (typeid(factory) != typeid(TcpBufferFactory) || !SupportsSscSettings(settings))
    {
        WriteError(TraceType, traceId_, "Unsupported SSC settings: expected TCP mutual X.509 with frame encryption");
        return ErrorCodeValue::InvalidCredentials;
    }

    auto policy = MakePolicy(settings);
    if (!policy)
    {
        WriteError(TraceType, traceId_, "Invalid SSC peer policy: {0}", std::string(policy.error().operation));
        return ErrorCodeValue::InvalidCredentials;
    }

    auto provider = ssc::provider_context::create();
    if (!provider) return SscError(provider.error());
    auto query = [](X509FindValue const & value)
    {
        return creds::store_query{opensf::common::certificates::by_legacy_sha1_thumbprint{
            StringUtility::Utf16ToUtf8(value.PrimaryToString())}};
    };
    auto const & find = settings.X509FindValue();
    creds::settings config{query(*find)};
    if (find->Secondary())
    {
        config.secondary = query(*find->Secondary());
        config.use_secondary_if_newer = SecurityConfig::GetConfig().UseSecondaryIfNewer;
    }
    auto const & store = settings.X509StoreName();
    config.store.x509_folder = store.empty() || StringUtility::AreEqualCaseInsensitive(store, L"My")
        ? SecurityConfig::GetConfig().X509Folder : StringUtility::Utf16ToUtf8(store);
    config.store.certificate_extension = SecurityConfig::GetConfig().CertFileExtension;

    auto security = std::make_shared<TransportSecurity>(clientOnly_);
    security->tlsProvider_ = std::make_unique<SscProvider>(*provider, clientOnly_, std::move(config), std::move(*policy));
    auto error = security->tlsProvider_->RefreshIssuers();
    if (!error.IsSuccess()) return error;
    return ApplySecurity(settings, std::move(security));
}
