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

    ssc::result<auth::certificate_policy> MakePolicy(SecuritySettings const & settings)
    {
        std::vector<auth::thumbprint_pin> pins;
        for (auto const & pin : settings.RemoteCertThumbprints().Value())
            pins.push_back({{pin.Hash(), pin.Hash() + pin.HashSizeInBytes()}, pin.CertChainShouldBeVerified()});

        std::vector<auth::name_rule> names;
        auto const & remote = settings.RemoteX509Names();
        for (auto it = remote.CBegin(); it != remote.CEnd(); ++it)
        {
            auto const & [name, issuers] = *it;
            auth::name_rule rule{StringUtility::Utf16ToUtf8(name), {}};
            // ToStrings omits public keys. Never convert a restricted set into an unrestricted name.
            auto thumbprints = issuers.ToStrings();
            if (thumbprints.size() != issuers.Size())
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
        return auth::certificate_policy::create(std::move(pins), std::move(names));
    }

    class SecurityContextSsc final : public SecurityContext
    {
    public:
        SecurityContextSsc(IConnectionSPtr const & connection, TransportSecuritySPtr const & security,
            std::wstring const & address, ListenInstance const & instance, creds::rotation const & source,
            auth::certificate_policy const & policy, std::atomic_uint64_t & accepted)
            : SecurityContext(connection, security, address, instance), source_(source), policy_(policy), accepted_(accepted)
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
            tls::options options;
            if (inbound_)
            {
                options = policy_.server_options();
            }
            else
            {
                Endpoint endpoint;
                std::wstring host;
                std::uint16_t port;
                if (TcpTransportUtility::TryParseEndpointString(targetName_, endpoint).IsSuccess())
                    host = endpoint.GetIpString();
                else if (!TcpTransportUtility::TryParseHostNameAddress(targetName_, host, port))
                {
                    WriteError(TraceType, id_, "Invalid SSC target address: {0}", targetName_);
                    return;
                }
                options = policy_.client_options(StringUtility::Utf16ToUtf8(host));
            }
            auto session = tls::session::create(source_, std::move(options));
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
        auth::certificate_policy const & policy_;
        std::atomic_uint64_t & accepted_;
        std::optional<tls::frame_adapter> adapter_;
    };

    class SscProvider final : public TlsProvider
    {
    public:
        SscProvider(ssc::provider_context provider, bool clientOnly, creds::settings config,
            auth::certificate_policy policy)
            : source_(provider, clientOnly ? creds::required_roles::client : creds::required_roles::both),
              config_(std::move(config)), policy_(std::move(policy))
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

        SecurityContextSPtr CreateContext(IConnectionSPtr const & connection, TransportSecuritySPtr const & security,
            std::wstring const & address, ListenInstance const & instance) override
        {
            return std::make_shared<SecurityContextSsc>(connection, security, address, instance, source_, policy_, accepted);
        }

    private:
        creds::rotation source_;
        creds::settings config_;
        auth::certificate_policy policy_;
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
        !settings.IsRemotePeer() && !settings.IsClientRoleInEffect() && !settings.ClaimBasedClientAuthEnabled() &&
        settings.AdminClientCertThumbprints().Value().empty() && settings.AdminClientX509Names().IsEmpty() &&
        settings.RemoteCertIssuers().IsEmpty() && !settings.X509CertChainFlags() &&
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

    auto provider = ssc::provider_context::create(ssc::provider::openssl);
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
    return ApplySecurity(settings, std::move(security));
}
