import std;
import boost.ut;
import opensf.tests.certificates;
import ssc.tls;
import opensf.common.certificates;
import opensf.transport.credentials;

namespace creds = opensf::transport::credentials;

int opensf::tests::run_credential_tests(int argc, char **)
{
    using namespace boost::ut;
    using namespace std::chrono;
    if (argc != 1) return 2;

    "OpenSslPreparesAndMergesRoleSpecificBindings"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto key = ssc::crypto::private_key::generate_ec(provider, ssc::crypto::ec_curve::nist_p256).value();
        check_bindings(provider, key);
    };

    "OpenSslSessionsExchangeRecordsInMemory"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto key = ssc::crypto::private_key::generate_ec(provider, ssc::crypto::ec_curve::nist_p256).value();
        check_sessions(provider, key);
    };

    "ReadersKeepThePreviousGenerationDuringPreparation"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto key = ssc::crypto::private_key::generate_ec(provider, ssc::crypto::ec_curve::nist_p256).value();
        x509::certificate_collection original(provider), renewal(provider);
        (void)original.add(issue_identity(key, 2040)).value();
        (void)renewal.add(issue_identity(key, 2050)).value();
        std::binary_semaphore paused{0}, resume{0};
        std::atomic<bool> pause{false};
        creds::rotation rotation(provider, creds::required_roles::server, [&]
        {
            if (pause.exchange(false))
            {
                paused.release();
                resume.acquire();
            }
            return sys_days{year{2026}/January/1};
        });
        auto first = rotation.refresh({original}).value();
        pause = true;
        auto updating = std::async(std::launch::async, [&] { return rotation.refresh({renewal}); });
        paused.acquire();
        auto during = rotation.current(ssc::tls::role::server);
        resume.release();
        auto second = updating.get().value();
        expect(during && (*during)->prepared == first.active->server.usable.front().prepared);
        expect(rotation.current(ssc::tls::role::server).value()->prepared == second.active->server.usable.front().prepared);
        expect(!rotation.current(ssc::tls::role::client));
    };

    "StoreFailuresAndCandidateFailuresHaveDifferentFallbackRules"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto key = ssc::crypto::private_key::generate_ec(provider, ssc::crypto::ec_curve::nist_p256,
            ssc::crypto::key_export_policy::exportable).value();
        test_store store;
        fs::permissions(store.directory, fs::perms::owner_all);
        auto leaf = issue_identity(key, 2040);
        auto client = issue_identity(key, 2050, x509::enhanced_key_usage::client_auth);
        write_key(store.directory / "leaf.pem", key, leaf.export_pem().value());
        write_key(store.directory / "client.pem", key, client.export_pem().value());
        store.write("missing.crt", issue(provider, 2060).export_pem().value());
        x509::certificate_collection secondary(provider);
        (void)secondary.add(leaf).value();
        creds::settings config{creds::store_query{x509::by_common_name{"node.example.test"}}, secondary};
        config.store.x509_folder = store.directory;
        auto acquire = [&]
        {
            return creds::acquire(provider, config, ssc::tls::role::server, sys_days{year{2026}/January/1});
        };
        auto selected = acquire().value();
        expect(selected.usable.size() == 1u && selected.errors.size() == 2u) << fatal;
        expect(selected.usable[0].candidate.index == 2u && selected.usable[0].candidate.from == creds::origin::primary);
        expect(selected.errors[0].candidate.index == 0u && selected.errors[1].candidate.index == 1u);
        fs::remove(store.directory / "leaf.pem");
        auto fallback = acquire().value();
        expect(fallback.usable.size() == 1u && fallback.usable[0].candidate.from == creds::origin::secondary);
        creds::rotation rotation(provider, creds::required_roles::both, [] { return sys_days{year{2026}/January/1}; });
        auto active = rotation.refresh(config).value().active;
        expect(active->client.usable.front().candidate.from == creds::origin::primary &&
            active->server.usable.front().candidate.from == creds::origin::secondary);
        store.write("bad.crt", "invalid");
        auto failed = acquire();
        expect(!failed && failed.error().code == x509::certificate_errc::invalid_encoding);
        auto rejected = rotation.refresh(config);
        expect(!rejected && rejected.error().code == x509::certificate_errc::invalid_encoding);
        expect(rotation.current(ssc::tls::role::server).value()->prepared == active->server.usable.front().prepared);
    };
    return 0;
}
