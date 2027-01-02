import std;
import boost.ut;
import opensf.tests.certificates;
import ssc.tls;
import opensf.transport.authorization;
import opensf.transport.credentials;
import opensf.transport.tls;

namespace creds = opensf::transport::credentials;
namespace tls = opensf::transport::tls;
using namespace boost::ut;

namespace
{
    using client_options = ssc::tls::ssl_client_authentication_options;
    using server_options = ssc::tls::ssl_server_authentication_options;

    template<class T>
    T checked(ssc::result<T> result)
    {
        if (!result)
        {
            auto const & error = result.error();
            throw std::runtime_error(std::format("{}: {} ({:#x})", error.operation,
                error.code.message(), error.native_code));
        }
        return std::move(result).value();
    }

    ssc::bytes drain(tls::session & sender)
    {
        auto view = sender.pending_output();
        ssc::bytes bytes(view.begin(), view.end());
        if (!bytes.empty())
        {
            checked(sender.consume_output(1));
            expect(std::ranges::equal(sender.pending_output(), ssc::byte_view(bytes).subspan(1)));
            checked(sender.consume_output(bytes.size() - 1));
        }
        return bytes;
    }

    bool handshake(tls::session & client, tls::session & server)
    {
        ssc::bytes to_server, to_client;
        auto transfer = [](tls::session & sender, tls::session & receiver, ssc::bytes & wire)
        {
            auto next = drain(sender);
            wire.insert(wire.end(), next.begin(), next.end());
            while (!wire.empty() && receiver.pending_output().empty())
            {
                auto step = receiver.receive(ssc::byte_view(wire).first(std::min<std::size_t>(wire.size(), 13)));
                if (!step)
                {
                    if (receiver.peer() && !receiver.peer()->accepted) return false;
                    checked(std::move(step));
                }
                if (!step->consumed || !step->plaintext.empty()) throw std::runtime_error("Unexpected handshake progress");
                wire.erase(wire.begin(), wire.begin() + step->consumed);
            }
            return true;
        };
        for (int flight = 0; flight < 32; ++flight)
        {
            if (!transfer(client, server, to_server) || !transfer(server, client, to_client)) return false;
            if (client.status() == tls::phase::open && server.status() == tls::phase::open &&
                client.pending_output().empty() && server.pending_output().empty() &&
                to_server.empty() && to_client.empty()) return true;
        }
        throw std::runtime_error("TLS negotiation stalled");
    }

    bool negotiate_frames(tls::frame_adapter & client, tls::frame_adapter & server)
    {
        auto request = checked(client.negotiate({}));
        expect(request.token.size() > 2u && !request.complete) << fatal;
        auto fragment = checked(server.negotiate(ssc::byte_view(request.token).first(2)));
        expect(fragment.token.empty() && !fragment.complete);
        auto reply = checked(server.negotiate(ssc::byte_view(request.token).subspan(2)));
        for (int flight = 0; flight < 16; ++flight)
        {
            auto next = client.negotiate(reply.token);
            if (!next)
            {
                auto peer = client.peer();
                if (peer && !peer->accepted) return false;
            }
            request = checked(std::move(next));
            if (reply.complete) return request.complete && request.token.empty();
            reply = checked(server.negotiate(request.token));
            if (request.complete)
            {
                expect(reply.complete) << fatal;
                // A TLS 1.3 server may finish by issuing post-handshake tickets.
                if (!reply.token.empty())
                {
                    auto ticket = checked(client.decrypt(reply.token));
                    expect(ticket.consumed == reply.token.size() && ticket.plaintext.empty() && !ticket.control_pending);
                }
                return true;
            }
        }
        throw std::runtime_error("Framed TLS negotiation stalled");
    }

    void check_frame_adapter(creds::rotation const & source, client_options client_policy, server_options server_policy)
    {
        tls::frame_adapter client(checked(tls::session::create(source, client_policy)));
        tls::frame_adapter server(checked(tls::session::create(source, server_policy)));
        ssc::bytes frame(65537);
        for (std::size_t i = 0; i < frame.size(); ++i) frame[i] = std::byte(i % 251);
        expect(!client.encrypt_frame(frame) && !server.decrypt(frame) && !client.take_control());
        expect(negotiate_frames(client, server)) << fatal;
        expect(client.peer().value().accepted && server.peer().value().accepted);
        expect(!client.encrypt_frame({}));

        auto first = checked(client.encrypt_frame(frame));
        auto second = checked(client.encrypt_frame(ssc::byte_view(frame).first(17)));
        first.insert(first.end(), second.begin(), second.end());
        auto header = checked(server.decrypt(ssc::byte_view(first).first(3)));
        expect(header.consumed == 3u && header.plaintext.empty());
        auto rest = checked(server.decrypt(ssc::byte_view(first).subspan(3)));
        expect(rest.consumed + 3 == first.size() && !rest.closed && !rest.control_pending);
        auto expected = frame;
        expected.insert(expected.end(), frame.begin(), frame.begin() + 17);
        expect(std::ranges::equal(rest.plaintext, expected));

        auto response = checked(server.encrypt_frame(expected));
        std::barrier start(2);
        auto sending = std::async(std::launch::async, [&]
        {
            start.arrive_and_wait();
            return checked(client.encrypt_frame(frame));
        });
        start.arrive_and_wait();
        expect(std::ranges::equal(checked(client.decrypt(response)).plaintext, expected));
        expect(std::ranges::equal(checked(server.decrypt(sending.get())).plaintext, frame));

        auto closed = checked(server.decrypt(checked(client.shutdown())));
        expect(closed.closed && closed.control_pending && closed.plaintext.empty());
        expect(checked(client.shutdown()).empty());
        expect(!server.encrypt_frame(frame));
        auto alert = checked(server.take_control());
        expect(!alert.empty() && checked(server.take_control()).empty() && checked(server.shutdown()).empty());
        auto done = checked(client.decrypt(alert));
        expect(done.closed && !done.control_pending);

        tls::frame_adapter sender(checked(tls::session::create(source, client_policy)));
        tls::frame_adapter receiver(checked(tls::session::create(source, server_policy)));
        expect(negotiate_frames(sender, receiver)) << fatal;
        auto damaged = checked(sender.encrypt_frame(frame));
        damaged.back() ^= std::byte{1};
        expect(!receiver.decrypt(damaged));
        expect(!receiver.encrypt_frame(frame) && !receiver.decrypt({}) && !receiver.take_control());
    }
}

void opensf::tests::check_sessions(ssc::provider_context const & provider, ssc::crypto::private_key const & key)
{
    auto leaf = issue_identity(key, 2040, x509::enhanced_key_usage::server_auth);
    auto outbound = issue_identity(key, 2041, x509::enhanced_key_usage::client_auth);
    x509::certificate_collection identities(provider);
    identities.add_range(std::array{leaf, outbound}).value();
    creds::rotation source(provider, creds::required_roles::both);
    auto trust = [&](x509::certificate const & identity)
    {
        x509::chain_policy policy(provider);
        policy.trust_mode = x509::chain_trust_mode::custom_root_trust;
        (void)policy.custom_trust_store.add(x509::certificate_loader::load(provider, identity.raw_data()).value()).value();
        return policy;
    };
    client_options client_policy{"api.example.test", trust(leaf)};
    client_policy.additional_target_hosts = {"api.example.test"};
    expect(!tls::session::create(source, client_policy));
    checked(source.refresh({identities}));
    auto retained_server = checked(tls::session::create(source, server_options{true, trust(outbound)}));
    auto retained_client = checked(tls::session::create(source, ssc::tls::role::client, [&](auto const & local)
    {
        expect(std::ranges::equal(local.raw_data(), outbound.raw_data()));
        source.withdraw();
        return client_policy;
    }));
    expect(handshake(retained_client, retained_server)) << fatal;
    expect(std::ranges::equal(retained_server.peer()->certificate->raw_data(), outbound.raw_data()));
    checked(source.refresh({identities}));
    expect(!tls::session::create(source, ssc::tls::role::server, [&](auto const &) { return client_policy; }));
    ssc::bytes message(20000, std::byte{42});
    for (bool mutual : {false, true})
    {
        auto client = checked(tls::session::create(source, client_policy));
        auto server = checked(tls::session::create(source, server_options{mutual, trust(outbound)}));
        expect(!client.send(message) && !server.send(message));
        expect(!client.consume_output(client.pending_output().size() + 1));
        expect(handshake(client, server)) << fatal;
        expect(client.peer() && client.peer()->accepted && client.peer()->chain && client.peer()->chain->trusted);
        expect(client.peer()->certificate && std::ranges::equal(client.peer()->certificate->raw_data(), leaf.raw_data()));
        expect(client.peer()->matched_target_indices == std::vector<std::size_t>{0, 1});
        expect(server.peer() && server.peer()->accepted && server.peer()->certificate.has_value() == mutual);
        if (mutual) expect(std::ranges::equal(server.peer()->certificate->raw_data(), outbound.raw_data()));

        source.withdraw();
        expect(!tls::session::create(source, client_policy));
        auto first = checked(client.send(message));
        expect(first > 0u && first < message.size()) << fatal;
        expect(checked(client.send(message)) == 0u);
        auto wire = drain(client);
        expect(checked(client.send(ssc::byte_view(message).subspan(first))) == message.size() - first);
        auto second = drain(client);
        wire.insert(wire.end(), second.begin(), second.end());
        auto header = checked(server.receive(ssc::byte_view(wire).first(2)));
        expect(header.consumed == 2u && header.plaintext.empty());
        auto record = checked(server.receive(ssc::byte_view(wire).subspan(2)));
        expect(record.consumed + 2 + second.size() == wire.size());
        expect(std::ranges::equal(record.plaintext, ssc::byte_view(message).first(first)));
        auto rest = checked(server.receive(second));
        expect(std::ranges::equal(rest.plaintext, ssc::byte_view(message).subspan(first)));
        expect(checked(server.send(rest.plaintext)) == rest.plaintext.size());
        expect(checked(client.receive(drain(server))).plaintext == rest.plaintext);

        checked(client.shutdown());
        expect(!client.send(message) && client.status() == tls::phase::closing);
        checked(server.receive(drain(client)));
        expect(server.status() == tls::phase::closed && !server.pending_output().empty());
        checked(client.receive(drain(server)));
        expect(client.status() == tls::phase::closed && !server.send(message));
        checked(source.refresh({identities}));
    }

    auto wrong = checked(tls::session::create(source, client_options{"wrong.example.test", trust(leaf)}));
    auto server = checked(tls::session::create(source, server_options{}));
    expect(!handshake(wrong, server)) << fatal;
    expect(wrong.status() == tls::phase::failed && !wrong.send(message));
    expect(wrong.peer() && !wrong.peer()->accepted &&
        wrong.peer()->errors == ssc::tls::ssl_policy_errors::remote_certificate_name_mismatch);

    using opensf::transport::authorization::pin_thumbprints;
    using errors = ssc::tls::ssl_policy_errors;
    auto server_pin = checked(leaf.legacy_sha1_thumbprint());
    auto client_pin = checked(outbound.legacy_sha1_thumbprint());
    using opensf::transport::authorization::certificate_policy;
    auto by_name = checked(certificate_policy::create({}, {{"api.example.test", {}}, {"NODE.example.test", {}}}));
    auto verify_server = by_name.client_options("127.0.0.1");
    verify_server.certificate_chain_policy = trust(leaf);
    auto verify_client = by_name.server_options();
    verify_client.certificate_chain_policy = trust(outbound);
    auto named_client = checked(tls::session::create(source, verify_server));
    auto named_server = checked(tls::session::create(source, verify_client));
    expect(handshake(named_client, named_server)) << fatal;
    expect(named_client.peer()->matched_target_indices == std::vector<std::size_t>{1});
    expect(named_server.peer()->accepted && named_server.peer()->chain->trusted);
    auto missing_issuer = checked(certificate_policy::create({}, {{"api.example.test", {server_pin}}}))
        .client_options("127.0.0.1");
    missing_issuer.certificate_chain_policy = trust(leaf);
    auto restricted = checked(tls::session::create(source, missing_issuer));
    auto self_signed = checked(tls::session::create(source, verify_client));
    expect(!handshake(restricted, self_signed)) << fatal;
    expect(restricted.peer() && restricted.peer()->chain->trusted && !restricted.peer()->accepted);

    auto strict = checked(pin_thumbprints({{client_pin, false}, {server_pin, true}}));
    auto untrusted = checked(tls::session::create(source, client_options{"api.example.test", {}, strict}));
    auto responder = checked(tls::session::create(source, server_options{}));
    expect(!handshake(untrusted, responder)) << fatal;
    expect(untrusted.peer() && untrusted.peer()->errors == errors::remote_certificate_chain_errors &&
        untrusted.peer()->stages.callback == ssc::tls::validation_stage_status::failed);

    auto client_only = checked(pin_thumbprints({{client_pin, false}}));
    auto denied = checked(tls::session::create(source, client_options{"api.example.test", trust(leaf), client_only}));
    auto trusted = checked(tls::session::create(source, server_options{}));
    expect(!handshake(denied, trusted)) << fatal;
    expect(denied.peer() && denied.peer()->errors == errors::none && !denied.peer()->accepted && !denied.send(message));

    auto server_only = checked(pin_thumbprints({{server_pin, false}}));
    check_frame_adapter(source, client_options{"127.0.0.1", {}, server_only}, server_options{true, {}, client_only});

    tls::frame_adapter rejected_client(checked(tls::session::create(source,
        client_options{"api.example.test", trust(leaf), client_only})));
    tls::frame_adapter unpinned_server(checked(tls::session::create(source, server_options{})));
    expect(!negotiate_frames(rejected_client, unpinned_server));
    expect(!rejected_client.peer().value().accepted && !rejected_client.encrypt_frame(message));

    x509::chain_policy future(provider);
    future.verification_time = checked(leaf.not_after()) + std::chrono::days{1};
    auto expired = checked(tls::session::create(source, client_options{"api.example.test", future, server_only}));
    auto current = checked(tls::session::create(source, server_options{}));
    expect(!handshake(expired, current)) << fatal;
    using flags = x509::chain_status_flags;
    expect(expired.peer() && expired.peer()->chain &&
        (expired.peer()->chain->status & flags::not_time_valid) != flags::none);

    {
        auto client = checked(tls::session::create(source, client_options{"127.0.0.1", {}, server_only}));
        auto listener = checked(tls::session::create(source, server_options{true, {}, client_only}));
        expect(handshake(client, listener)) << fatal;
        expect(client.peer()->errors == (errors::remote_certificate_chain_errors | errors::remote_certificate_name_mismatch));
        expect(listener.peer()->errors == errors::remote_certificate_chain_errors);
        expect(!client.peer()->chain->trusted && !listener.peer()->chain->trusted);
        checked(client.send(ssc::byte_view(message).first(32)));
        expect(std::ranges::equal(checked(listener.receive(drain(client))).plaintext, ssc::byte_view(message).first(32)));
    }

    int calls = 0;
    client_options exception{"wrong.example.test", trust(leaf)};
    exception.remote_certificate_validation_callback = [&](ssc::tls::peer_validation_context const & peer)
    {
        ++calls;
        return strict(peer);
    };
    auto pinned = checked(tls::session::create(source, std::move(exception)));
    auto accepted = checked(tls::session::create(source, server_options{}));
    expect(handshake(pinned, accepted)) << fatal;
    expect(calls == 1 && pinned.peer()->accepted &&
        pinned.peer()->stages.name == ssc::tls::validation_stage_status::failed &&
        pinned.peer()->stages.callback == ssc::tls::validation_stage_status::passed);
    checked(accepted.send(message));
    auto damaged = drain(accepted);
    damaged.back() ^= std::byte{1};
    expect(!pinned.receive(damaged) && pinned.status() == tls::phase::failed && !pinned.send(message));

    auto invalid = checked(tls::session::create(source, server_options{}));
    std::array<std::byte, 5> oversized{std::byte{22}, std::byte{3}, std::byte{3}, std::byte{255}, std::byte{255}};
    auto rejected = invalid.receive(oversized);
    expect(!rejected && rejected.error().code == ssc::errc::limit_exceeded && !invalid.receive({}));
}
