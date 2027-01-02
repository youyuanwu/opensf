module opensf.transport.tls;
import std;
import ssc.tls;

namespace opensf::transport::tls
{
    frame_adapter::frame_adapter(session connection) : connection_(std::move(connection)) {}

    std::unexpected<ssc::error> frame_adapter::fail(ssc::error error)
    {
        failed_ = true;
        return std::unexpected(error);
    }

    ssc::result<void> frame_adapter::drain(ssc::bytes & output)
    {
        auto pending = connection_.pending_output();
        if (pending.empty()) return {};
        output.insert(output.end(), pending.begin(), pending.end());
        auto consumed = connection_.consume_output(pending.size());
        if (!consumed) return fail(consumed.error());
        return {};
    }

    ssc::result<negotiation> frame_adapter::negotiate(ssc::byte_view token)
    {
        std::lock_guard lock(mutex_);
        if (failed_ || connection_.status() != phase::handshaking)
            return std::unexpected(ssc::error{ssc::errc::invalid_state, "TLS negotiation"});

        negotiation result;
        if (!connection_.pending_output().empty())
        {
            if (!token.empty()) return fail({ssc::errc::invalid_state, "unsent TLS client token"});
            if (auto sent = drain(result.token); !sent) return std::unexpected(sent.error());
        }
        while (!token.empty())
        {
            // A Fabric negotiation message may contain multiple records, but never application data.
            if (connection_.status() != phase::handshaking)
                return fail({ssc::errc::invalid_argument, "trailing TLS negotiation bytes"});
            auto step = connection_.receive(token);
            if (!step) return fail(step.error());
            if (!step->consumed) return fail({ssc::errc::invalid_state, "TLS negotiation stalled"});
            token = token.subspan(step->consumed);
            if (auto sent = drain(result.token); !sent) return std::unexpected(sent.error());
        }
        result.complete = connection_.status() == phase::open;
        return result;
    }

    ssc::result<ssc::bytes> frame_adapter::encrypt_frame(ssc::byte_view plaintext)
    {
        std::lock_guard lock(mutex_);
        if (failed_ || connection_.status() != phase::open)
            return std::unexpected(ssc::error{ssc::errc::invalid_state, "TLS frame encryption"});
        if (plaintext.empty()) return std::unexpected(ssc::error{ssc::errc::invalid_argument, "empty TLS frame"});

        ssc::bytes output;
        if (auto sent = drain(output); !sent) return std::unexpected(sent.error());
        while (!plaintext.empty())
        {
            auto written = connection_.send(plaintext);
            if (!written) return fail(written.error());
            if (!*written || connection_.pending_output().empty())
                return fail({ssc::errc::invalid_state, "TLS frame encryption stalled"});
            plaintext = plaintext.subspan(*written);
            if (auto sent = drain(output); !sent) return std::unexpected(sent.error());
        }
        return output;
    }

    ssc::result<decoded> frame_adapter::decrypt(ssc::byte_view input)
    {
        std::lock_guard lock(mutex_);
        auto status = connection_.status();
        if (failed_ || (status != phase::open && status != phase::closing))
            return std::unexpected(ssc::error{ssc::errc::invalid_state, "TLS frame decryption"});

        decoded result;
        while (!input.empty() && connection_.pending_output().empty())
        {
            auto step = connection_.receive(input);
            if (!step) return fail(step.error());
            if (!step->consumed) return fail({ssc::errc::invalid_state, "TLS frame decryption stalled"});
            input = input.subspan(step->consumed);
            result.consumed += step->consumed;
            result.plaintext.insert(result.plaintext.end(), step->plaintext.begin(), step->plaintext.end());
            if (connection_.status() == phase::closed)
            {
                if (!input.empty()) return fail({ssc::errc::invalid_argument, "bytes after TLS shutdown"});
                result.closed = true;
                break;
            }
        }
        // Leave replies on the session until the send side can preserve wire order.
        result.control_pending = !connection_.pending_output().empty();
        return result;
    }

    ssc::result<ssc::bytes> frame_adapter::take_control()
    {
        std::lock_guard lock(mutex_);
        if (failed_ || connection_.status() == phase::handshaking || connection_.status() == phase::failed)
            return std::unexpected(ssc::error{ssc::errc::invalid_state, "TLS control output"});
        ssc::bytes output;
        if (auto sent = drain(output); !sent) return std::unexpected(sent.error());
        return output;
    }

    ssc::result<ssc::bytes> frame_adapter::shutdown()
    {
        std::lock_guard lock(mutex_);
        auto status = connection_.status();
        if (failed_ || status == phase::handshaking || status == phase::failed)
            return std::unexpected(ssc::error{ssc::errc::invalid_state, "TLS frame shutdown"});
        ssc::bytes output;
        if (auto sent = drain(output); !sent) return std::unexpected(sent.error());
        // The peer may already have initiated shutdown while the send queue was draining.
        if (status != phase::open) return output;
        if (auto closed = connection_.shutdown(); !closed) return fail(closed.error());
        if (auto sent = drain(output); !sent) return std::unexpected(sent.error());
        return output;
    }

    std::optional<ssc::tls::peer_validation_result> frame_adapter::peer() const
    {
        std::lock_guard lock(mutex_);
        if (auto decision = connection_.peer()) return *decision;
        return std::nullopt;
    }
}
