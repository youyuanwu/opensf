#include "CertificateFixture.h"

import ssc.tls;
import opensf.transport.credentials;

namespace creds = opensf::transport::credentials;
using ssc::tls::role;
using namespace std::chrono;

namespace
{
    constexpr sys_seconds at = sys_days{year{2026}/January/1};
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

    return run_credential_tests(argc, argv);
}
