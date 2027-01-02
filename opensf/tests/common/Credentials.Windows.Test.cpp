import std;
import boost.ut;
import opensf.tests.certificates;
import ssc.tls;
import opensf.transport.credentials;

namespace creds = opensf::transport::credentials;

namespace
{
    struct disposable_key
    {
        ssc::crypto::private_key key;

        ~disposable_key()
        {
            auto deleted = key.delete_persisted();
            if (!deleted)
            {
                std::cerr << "Failed to remove test key: " << deleted.error().operation << '\n';
                std::terminate();
            }
        }
    };
}

int opensf::tests::run_credential_tests(int argc, char ** argv)
{
    using namespace boost::ut;
    using namespace std::chrono;
    using namespace ssc::crypto;
    "SchannelRejectsEphemeralKeysWithoutPersistingThem"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto key = private_key::generate_ec(provider, ec_curve::nist_p256).value();
        x509::certificate_collection primary(provider);
        (void)primary.add(issue_identity(key, 2040)).value();
        auto selected = creds::acquire(provider, {primary}, ssc::tls::role::server, sys_days{year{2026}/January/1}).value();
        expect(selected.usable.empty() && selected.errors.size() == 1u) << fatal;
        expect(selected.errors.front().reason.code == ssc::errc::not_supported);
    };

    if (argc == 1) return 0;
    if (argc != 2 || std::string_view(argv[1]) != "--windows-keys") return 2;
    "SchannelPreparesAndMergesRoleSpecificBindings"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        constexpr auto location = key_storage_location::current_user;
        std::array<std::byte, 16> id;
        ssc::random::fill(id).value();
        auto name = "OpenSF-Credential-Test-" + to_hex(id);
        {
            disposable_key fixture{private_key::create_persisted_ec(provider, location, name, ec_curve::nist_p256).value()};
            check_bindings(provider, fixture.key);
            check_sessions(provider, fixture.key);
        }
        auto removed = private_key::open_persisted(provider, location, name);
        expect(!removed && removed.error().code == key_errc::key_not_found);
    };
    return 0;
}
