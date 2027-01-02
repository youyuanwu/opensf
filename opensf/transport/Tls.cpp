module opensf.transport.tls;
import :records;
import std;
import ssc.tls;
import opensf.transport.binding;
import opensf.transport.credentials;

namespace opensf::transport::tls
{
    struct session::state
    {
        std::shared_ptr<credentials::credential const> retained;
        engine native;
        phase status = phase::handshaking;
        std::optional<ssc::tls::peer_validation_result> peer;
        ssc::bytes input;
        ssc::bytes output;
        std::size_t offset = 0;

        std::unexpected<ssc::error> fail(ssc::error error)
        {
            status = phase::failed;
            return std::unexpected(error);
        }

        ssc::result<void> negotiate()
        {
            auto finished = native.handshake(input, output, peer);
            if (!finished) return fail(finished.error());
            if (!*finished) return {};
            auto decision = native.context.verify_remote_certificate();
            if (!decision) return fail(decision.error());
            peer = std::move(*decision);
            if (!peer->accepted) return fail({ssc::errc::provider_failure, "TLS peer rejected"});
            status = phase::open;
            return {};
        }
    };

    session::session(std::unique_ptr<state> value) : state_(std::move(value)) {}
    session::session(session &&) noexcept = default;
    session & session::operator=(session &&) noexcept = default;
    session::~session() = default;

    ssc::result<session> session::create(credentials::rotation const & source, options policy)
    {
        auto client = std::holds_alternative<ssc::tls::ssl_client_authentication_options>(policy);
        return create(source, client ? ssc::tls::role::client : ssc::tls::role::server,
            [&](auto const &) { return std::move(policy); });
    }

    ssc::result<session> session::create(credentials::rotation const & source, ssc::tls::role usage,
        std::function<options(ssc::x509::certificate const &)> const & make_options)
    {
        if (!make_options) return std::unexpected(ssc::error{ssc::errc::invalid_argument, "TLS options factory"});
        auto retained = source.current(usage);
        if (!retained) return std::unexpected(retained.error());
        // One lookup binds the peer policy and the native session to the same credential across refresh.
        auto policy = make_options((*retained)->identity);
        bool client = usage == ssc::tls::role::client;
        if (client != std::holds_alternative<ssc::tls::ssl_client_authentication_options>(policy))
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "TLS options role mismatch"});
        auto const & binding = credentials::binding_access::get(*(*retained)->prepared);
        auto context = std::visit([&](auto & value) { return binding.begin_verification(std::move(value)); }, policy);
        if (!context) return std::unexpected(context.error());
        auto value = std::make_unique<state>(std::move(*retained), engine{std::move(*context)});
        if (auto ready = value->native.initialize(); !ready) return std::unexpected(ready.error());
        if (client)
        {
            auto started = value->negotiate();
            if (!started) return std::unexpected(started.error());
        }
        return session(std::move(value));
    }

    phase session::status() const noexcept { return state_ ? state_->status : phase::failed; }

    std::optional<std::chrono::sys_seconds> session::local_expiration() const noexcept
    {
        if (!state_) return std::nullopt;
        return state_->retained->expires;
    }

    ssc::tls::peer_validation_result const * session::peer() const & noexcept
    {
        return state_ && state_->peer ? &*state_->peer : nullptr;
    }

    ssc::byte_view session::pending_output() const & noexcept
    {
        return state_ ? ssc::byte_view(state_->output).subspan(state_->offset) : ssc::byte_view{};
    }

    ssc::result<void> session::consume_output(std::size_t count)
    {
        if (!state_ || count > pending_output().size())
            return std::unexpected(ssc::error{ssc::errc::invalid_argument, "TLS output count"});
        state_->offset += count;
        if (state_->offset == state_->output.size())
        {
            state_->output.clear();
            state_->offset = 0;
        }
        return {};
    }

    ssc::result<received> session::receive(ssc::byte_view encrypted)
    {
        if (status() == phase::closed || status() == phase::failed)
            return std::unexpected(ssc::error{ssc::errc::invalid_state, "TLS receive"});
        received result;
        if (!pending_output().empty() || encrypted.empty()) return result;
        auto & s = *state_;
        // Feed one bounded TLS record. The caller retains any following records.
        auto append_to = [&](std::size_t size)
        {
            auto chunk = encrypted.first(std::min(encrypted.size(), size - s.input.size()));
            s.input.insert(s.input.end(), chunk.begin(), chunk.end());
            result.consumed += chunk.size();
            encrypted = encrypted.subspan(chunk.size());
        };
        constexpr std::size_t header = 5;
        if (s.input.size() < header) append_to(header);
        if (s.input.size() < header) return result;
        auto length = std::to_integer<std::size_t>(s.input[3]) * 256 + std::to_integer<std::size_t>(s.input[4]);
        if (length > 16384 + 2048) return s.fail({ssc::errc::limit_exceeded, "TLS record length"});
        append_to(header + length);
        if (s.input.size() < header + length) return result;

        if (s.status == phase::handshaking)
        {
            auto step = s.negotiate();
            if (!step) return std::unexpected(step.error());
        }
        else
        {
            auto closed = s.native.decrypt(s.input, result.plaintext, s.output);
            if (!closed) return s.fail(closed.error());
            if (*closed)
            {
                if (s.status == phase::open)
                {
                    auto reply = s.native.shutdown(s.output);
                    if (!reply) return s.fail(reply.error());
                }
                s.status = phase::closed;
            }
        }
        s.input.clear();
        return result;
    }

    ssc::result<std::size_t> session::send(ssc::byte_view plaintext)
    {
        if (status() != phase::open)
            return std::unexpected(ssc::error{ssc::errc::invalid_state, "TLS send"});
        if (!pending_output().empty() || plaintext.empty()) return 0;
        auto written = state_->native.encrypt(plaintext.first(std::min<std::size_t>(plaintext.size(), 16384)), state_->output);
        if (!written) return state_->fail(written.error());
        return written;
    }

    ssc::result<void> session::shutdown()
    {
        if (status() != phase::open || !pending_output().empty())
            return std::unexpected(ssc::error{ssc::errc::invalid_state, "TLS shutdown"});
        auto closed = state_->native.shutdown(state_->output);
        if (!closed) return state_->fail(closed.error());
        state_->status = phase::closing;
        return {};
    }
}
