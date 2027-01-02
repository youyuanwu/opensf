import std;
import boost.ut;
import opensf.tests.certificates;
import ssc.tls;
import opensf.transport.authorization;
import opensf.transport.credentials;

namespace creds = opensf::transport::credentials;
using ssc::tls::role;
using namespace std::chrono;

namespace
{
    constexpr sys_seconds at = sys_days{year{2026}/January/1};

    void check_rotation(ssc::provider_context const & provider, ssc::x509::certificate const & leaf,
        ssc::x509::certificate const & server_only)
    {
        using namespace boost::ut;
        using namespace opensf::tests;
        using enum creds::health_status;
        x509::certificate_collection initial(provider);
        (void)initial.add(leaf).value();
        x509::certificate_collection renewal(provider);
        (void)renewal.add(server_only).value();
        auto now = at;
        creds::rotation rotation(provider, creds::required_roles::both, [&] { return now; });
        expect(!rotation.current(role::client));
        auto first = rotation.refresh({initial}).value();
        expect(first.identities_changed);
        auto retained = rotation.current(role::server).value();
        expect(retained->prepared == first.active->server.usable.front().prepared);
        first.active.reset();

        auto fresh = rotation.refresh({initial}).value();
        expect(!fresh.identities_changed && fresh.active->server.usable.front().prepared != retained->prepared);
        auto failed = rotation.refresh({renewal});
        expect(!failed && failed.error().code == ssc::crypto::key_errc::incompatible_key);
        expect(rotation.current(role::server).value()->prepared == fresh.active->server.usable.front().prepared);
        expect(rotation.current(role::client).value()->prepared == fresh.active->client.usable.front().prepared);

        auto changed = rotation.refresh({renewal, initial}).value();
        expect(changed.identities_changed && changed.active->client.errors.size() == 1u);
        auto client = rotation.current(role::client).value();
        auto server = rotation.current(role::server).value();
        expect(client->candidate.from == creds::origin::secondary && server->candidate.from == creds::origin::primary);
        expect(server->thumbprint == server_only.legacy_sha1_thumbprint().value());
        expect(rotation.health(role::client, days{7}).value().status == healthy);
        now = client->expires - days{7};
        auto warning = rotation.health(role::client, days{7}).value();
        expect(warning.status == expiring && warning.thumbprint == client->thumbprint && warning.expires == client->expires);
        now = client->expires;
        expect(!rotation.current(role::client) && rotation.health(role::client, days{7}).value().status == expired);
        expect(rotation.current(role::server).value() == server);
        now = client->valid_from - seconds{1};
        expect(!rotation.current(role::client) && rotation.health(role::client, days{7}).value().status == not_yet_valid);

        now = at;
        rotation.withdraw();
        expect(!rotation.current(role::client) && !rotation.current(role::server));
        expect(!rotation.health(role::server, days{7}));
        expect(retained->prepared && signs_with(retained->identity, leaf));
        expect(rotation.refresh({initial}).value().identities_changed);

        bool preparing = true;
        creds::rotation late(provider, creds::required_roles::server, [&]
        {
            return std::exchange(preparing, false) ? at : retained->expires;
        });
        auto result = late.refresh({initial});
        expect(!result && result.error().code == x509::store_errc::not_found);
        expect(!late.current(role::server));
    }
}

void opensf::tests::check_bindings(ssc::provider_context const & provider, ssc::crypto::private_key const & key)
{
    using namespace boost::ut;
    auto leaf = issue_identity(key, 2040);
    auto renewal = issue_identity(key, 2050, x509::enhanced_key_usage::server_auth);
    x509::certificate_collection primary(provider);
    primary.add_range(std::array{issue(provider, 2060), leaf}).value();
    x509::certificate_collection secondary(provider);
    secondary.add_range(std::array{renewal, leaf}).value();
    creds::settings config{primary, secondary};

    for (auto usage : {role::client, role::server})
    {
        auto selected = creds::acquire(provider, config, usage, at).value();
        expect(selected.usable.size() == 1u && selected.errors.size() == 1u) << fatal;
        expect(selected.errors[0].candidate.index == 0u &&
            selected.errors[0].reason.code == ssc::crypto::key_errc::key_not_found);
        auto const & best = selected.usable.front();
        expect(best.usage == usage && best.prepared && best.candidate.from == creds::origin::primary);
        expect(best.candidate.index == 1u && best.expires == leaf.not_after().value());
        expect(best.thumbprint == leaf.legacy_sha1_thumbprint().value());
    }

    config.use_secondary_if_newer = true;
    auto merged = creds::acquire(provider, config, role::server, at).value();
    expect(merged.usable.size() == 3u) << fatal;
    expect(merged.usable[0].candidate.from == creds::origin::secondary &&
        merged.usable[0].thumbprint == renewal.legacy_sha1_thumbprint().value());
    expect(merged.usable[1].candidate.from == creds::origin::primary &&
        merged.usable[2].candidate.from == creds::origin::secondary);
    auto client = creds::acquire(provider, config, role::client, at).value();
    expect(client.usable.size() == 2u && client.errors.size() == 2u) << fatal;
    expect(client.errors.back().candidate.from == creds::origin::secondary &&
        client.errors.back().reason.code == ssc::crypto::key_errc::incompatible_key);

    primary.clear();
    (void)primary.add(issue(provider, 2060)).value();
    config = {primary, secondary};
    auto fallback = creds::acquire(provider, config, role::server, at).value();
    expect(fallback.usable.size() == 2u && fallback.usable.front().candidate.from == creds::origin::secondary);
    expect(fallback.errors.size() == 1u && fallback.errors.front().candidate.from == creds::origin::primary);

    auto peer = issue_identity(key, 2040);
    primary.clear();
    primary.add_range(std::array{peer, leaf}).value();
    auto tied = creds::acquire(provider, {primary}, role::server, leaf.not_before().value()).value();
    expect(tied.usable.size() == 2u) << fatal;
    auto sha256 = ssc::crypto::hash_algorithm::sha256;
    expect(tied.usable[0].identity.fingerprint(sha256).value().value <
        tied.usable[1].identity.fingerprint(sha256).value().value);

    check_rotation(provider, leaf, renewal);
}

int main(int argc, char ** argv)
{
    using namespace boost::ut;
    using namespace opensf::tests;

    "OutOfWindowLeavesAreSkippedBeforeKeyAcquisition"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto leaf = issue(provider, 2040);
        x509::certificate_collection primary(provider);
        (void)primary.add(leaf).value();
        for (auto instant : {leaf.not_before().value() - seconds{1}, leaf.not_after().value()})
        {
            auto result = creds::acquire(provider, {primary}, role::server, instant).value();
            expect(result.usable.empty() && result.errors.empty());
        }
        auto eligible = creds::acquire(provider, {primary}, role::server, leaf.not_before().value()).value();
        expect(eligible.usable.empty() && eligible.errors.size() == 1u);
        auto invalid = creds::acquire(provider, {primary}, static_cast<role>(-1), at);
        expect(!invalid && invalid.error().code == ssc::errc::invalid_argument);
    };

    "AnEmptyRefreshDoesNotPublishAnonymousCredentials"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        creds::rotation rotation(provider, creds::required_roles::client);
        auto result = rotation.refresh({x509::certificate_collection(provider)});
        expect(!result && result.error().code == x509::store_errc::not_found);
        expect(!rotation.current(role::client));
        auto negative = rotation.health(role::client, seconds{-1});
        expect(!negative && negative.error().code == ssc::errc::invalid_argument);
    };

    "FabricPinsRequireAnUnambiguousLeafPolicy"_test = []
    {
        using opensf::transport::authorization::pin_thumbprints;
        auto provider = ssc::provider_context::create().value();
        auto leaf = issue(provider, 2040);
        auto digest = leaf.legacy_sha1_thumbprint().value();
        expect(!pin_thumbprints({}));
        expect(!pin_thumbprints({{digest, false}, {digest, true}}));
        digest.pop_back();
        auto malformed = pin_thumbprints({{leaf.legacy_sha1_thumbprint().value()}, {digest}});
        expect(!malformed && malformed.error().code == ssc::errc::invalid_argument);
    };

    "FabricNamesBindEveryMatchedTargetToItsImmediateIssuer"_test = []
    {
        using opensf::transport::authorization::certificate_policy;
        using enum ssc::tls::validation_stage_status;
        using errors = ssc::tls::ssl_policy_errors;
        auto provider = ssc::provider_context::create().value();
        auto leaf = issue(provider, 2040);
        auto issuer = issue(provider, 2041);
        auto root = issue(provider, 2042);
        auto pin = issuer.legacy_sha1_thumbprint().value();
        auto wrong = root.legacy_sha1_thumbprint().value();
        expect(!certificate_policy::create({}, {{"", {pin}}}));
        expect(!certificate_policy::create({}, {{"*.example.test", {pin}}}));
        expect(!certificate_policy::create({}, {{"api.example.test", {ssc::bytes(19)}}}));
        auto policy = certificate_policy::create({{wrong, false}}, {
            {"Fabric Client", {pin}}, {"api.example.test", {wrong}}, {"second.example.test", {pin}}}).value();
        auto options = policy.client_options("api.example.test");
        expect(options.target_host == "api.example.test" && options.additional_target_hosts.size() == 2u);
        auto & allow = options.remote_certificate_validation_callback;
        x509::chain_result chain;
        chain.trusted = true;
        chain.elements = {{leaf}, {issuer}, {root}};
        std::array<std::size_t, 3> matches{0, 1, 2};
        ssc::tls::peer_validation_context peer{&leaf, &chain, errors::none, {passed, passed, passed}, matches};
        expect(allow(peer).value());
        peer.matched_target_indices = std::span(matches).first(2);
        expect(!allow(peer).value());
        peer.matched_target_indices = std::span(matches).first(1);
        expect(!allow(peer).value());
        peer.matched_target_indices = matches;
        peer.stages.name = incomplete;
        expect(!allow(peer).value());
        peer.stages.name = passed;
        chain.trusted = false;
        chain.status = x509::chain_status_flags::untrusted_root;
        peer.errors = errors::remote_certificate_chain_errors;
        peer.stages.path = failed;
        expect(!allow(peer).value());
    };

    "FabricIssuerKeysRestrictOnlyTheImmediateIssuerAndAreCapturedPerConnection"_test = []
    {
        using namespace opensf::transport::authorization;
        using enum ssc::tls::validation_stage_status;
        auto provider = ssc::provider_context::create().value();
        auto key = ssc::crypto::private_key::generate_ec(provider, ssc::crypto::ec_curve::nist_p256).value();
        auto leaf = issue(provider, 2040);
        auto issuer = issue_identity(key, 2041);
        auto renewal = issue_identity(key, 2042);
        auto root = issue(provider, 2043);
        auto policy = certificate_policy::create({}, {{"api.example.test", {}}}).value();
        x509::chain_result chain;
        chain.trusted = true;
        chain.elements = {{leaf}, {issuer}, {root}};
        std::array<std::size_t, 1> targets{1};
        ssc::tls::peer_validation_context peer{&leaf, &chain, ssc::tls::ssl_policy_errors::none,
            {passed, passed, passed}, targets};
        auto capture = [&] { return policy.client_options("localhost").remote_certificate_validation_callback; };
        expect(capture()(peer).value());
        policy.restrict_issuers({});
        expect(!capture()(peer).value());
        x509::certificate_collection certificates(provider);
        (void)certificates.add(renewal).value();
        issuer_keys keys;
        keys.add(certificates).value();
        policy.restrict_issuers(std::move(keys));
        auto retained = capture();
        expect(retained(peer).value());
        policy.restrict_issuers({});
        expect(!capture()(peer).value() && retained(peer).value());
        chain.elements = {{leaf}, {root}, {issuer}};
        expect(!retained(peer).value());
        chain.elements = {{leaf}};
        expect(!retained(peer).value());
    };

    "AdminPinsUseTheAdmittedClientPathAndTheirOwnChainRequirement"_test = []
    {
        using opensf::transport::authorization::certificate_policy;
        using enum ssc::tls::validation_stage_status;
        auto provider = ssc::provider_context::create().value();
        auto leaf = issue(provider, 2040);
        auto pin = leaf.legacy_sha1_thumbprint().value();
        auto admin = certificate_policy::create({{pin, false}}, {}).value();
        auto strict = certificate_policy::create({{pin, true}}, {}).value();
        ssc::tls::peer_validation_result peer;
        peer.certificate = leaf;
        peer.chain.emplace();
        peer.chain->elements = {{leaf}};
        peer.chain->status = x509::chain_status_flags::untrusted_root;
        peer.errors = ssc::tls::ssl_policy_errors::remote_certificate_chain_errors;
        peer.stages = {failed, passed, not_requested, not_requested, passed};
        expect(!admin.matches_admitted_client(peer));
        peer.accepted = true;
        expect(admin.matches_admitted_client(peer).value());
        expect(!strict.matches_admitted_client(peer).value());
        peer.stages.callback = incomplete;
        expect(!admin.matches_admitted_client(peer));
        peer.stages.callback = passed;
        peer.chain->elements = {{issue(provider, 2041)}};
        expect(!admin.matches_admitted_client(peer).value());
    };

    "LinuxPeerIdentityComparesKeyValueNotFullSpki"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto leaf = issue(provider, 2040);
        auto key = leaf.public_key().value();
        auto der = leaf.export_der();
        auto spki = std::ranges::search(der, key.export_subject_public_key_info());
        auto parameters = std::ranges::search(spki, key.encoded_parameters().value().value());
        expect(!parameters.empty()) << fatal;
        // Change only the curve OID. This fixture is for field comparison, not certificate validation.
        parameters.back() ^= std::byte{1};
        auto other = x509::certificate_loader::load(provider, der).value();
        expect(opensf::transport::authorization::match_peer_key_value(leaf, other).value());
    };

    "ImplicitPeersStillRequireCompletedValidationAndAnEligiblePath"_test = []
    {
        using opensf::transport::authorization::certificate_policy;
        using errors = ssc::tls::ssl_policy_errors;
        using flags = x509::chain_status_flags;
        using enum ssc::tls::validation_stage_status;
        auto provider = ssc::provider_context::create().value();
        auto leaf = issue(provider, 2040);
        auto policy = certificate_policy::create({}, {}, opensf::transport::authorization::match_peer_key_value).value();
        auto allow = policy.server_options(leaf).remote_certificate_validation_callback;
        x509::chain_result chain;
        chain.elements = {{leaf}};
        chain.status = flags::untrusted_root;
        ssc::tls::peer_validation_context peer{&leaf, &chain, errors::remote_certificate_chain_errors, {failed, passed}, {}};
        expect(allow(peer).value());
        expect(!policy.server_options(issue(provider, 2040)).remote_certificate_validation_callback(peer).value());
        expect(!policy.server_options().remote_certificate_validation_callback(peer));
        peer.stages.purpose = failed;
        expect(!allow(peer).value());
        peer.stages.purpose = passed;
        peer.stages.revocation = incomplete;
        expect(!allow(peer).value());
        peer.stages.revocation = not_requested;
        chain.status = flags::untrusted_root | flags::not_time_valid;
        expect(!allow(peer).value());
        chain.status = flags::partial_chain;
        expect(!allow(peer).value());
    };

    "FabricPinsNeverOverrideOtherCertificateFailures"_test = []
    {
        using opensf::transport::authorization::pin_thumbprints;
        using errors = ssc::tls::ssl_policy_errors;
        using flags = x509::chain_status_flags;
        using enum ssc::tls::validation_stage_status;
        auto provider = ssc::provider_context::create().value();
        auto leaf = issue(provider, 2040);
        auto digest = leaf.legacy_sha1_thumbprint().value();
        auto allow = pin_thumbprints({{digest, false}}).value();
        expect(!allow({nullptr, nullptr, errors::remote_certificate_not_available, {}, {}}).value());

        x509::chain_result chain;
        chain.elements.push_back({leaf});
        chain.status = flags::untrusted_root;
        ssc::tls::peer_validation_context peer{&leaf, &chain, errors::remote_certificate_chain_errors,
            {failed, passed}, {}};
        expect(allow(peer).value());
        for (auto extra : {flags::not_time_valid, flags::not_signature_valid, flags::revoked, flags::explicit_distrust})
        {
            chain.status = flags::untrusted_root | extra;
            expect(!allow(peer).value());
        }
        chain.status = flags::partial_chain;
        expect(!allow(peer).value());
        chain.status = flags::untrusted_root;
        for (auto stage : {&peer.stages.path, &peer.stages.purpose, &peer.stages.name, &peer.stages.revocation})
        {
            auto original = std::exchange(*stage, incomplete);
            expect(!allow(peer).value());
            *stage = original;
        }
        peer.stages.purpose = failed;
        expect(!allow(peer).value());
        peer.stages.purpose = passed;
        peer.stages.revocation = failed;
        expect(!allow(peer).value());
    };

    return run_credential_tests(argc, argv);
}
