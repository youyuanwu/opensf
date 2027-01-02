import std;
import boost.ut;
import opensf.tests.certificates;
import opensf.common.certificates;

namespace certs = opensf::common::certificates;

void opensf::tests::run_store_tests()
{
    using namespace boost::ut;

    "WindowsIdentityPreservesTheSelectedStoreAssociation"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto selected = [&]
        {
            auto store = x509::certificate_store::open_memory(provider).value();
            auto key = ssc::crypto::private_key::generate_ec(provider, ssc::crypto::ec_curve::nist_p256).value();
            store.add(issue_identity(key, 2040)).value();
            auto snapshot = store.certificates().value();
            return certs::find_first(provider, snapshot, x509::by_common_name{"node.example.test"}).value().value();
        }();
        certs::identity_candidate candidate{selected, std::nullopt};
        auto identity = certs::load_identity(provider, candidate).value();
        expect(signs_with(identity, selected));
        auto exported = identity.get_private_key().value().export_unencrypted_pkcs8();
        expect(!exported && exported.error().code == ssc::crypto::key_errc::key_not_exportable);
        auto public_only = x509::certificate_loader::load(provider, selected.raw_data()).value();
        auto missing = certs::load_identity(provider, {public_only, std::nullopt});
        expect(!missing && missing.error().code == ssc::crypto::key_errc::key_not_found);
        auto file = certs::load_identity(provider, candidate, "other.prv");
        expect(!file && file.error().code == ssc::errc::not_supported);
        certs::store_options options;
        options.location = static_cast<x509::store_location>(-1);
        auto invalid = certs::find_identity_candidates(provider, x509::by_common_name{"node.example.test"}, options);
        expect(!invalid && invalid.error().code == ssc::errc::invalid_argument);
    };

    "WindowsDirectoryUsesTheReadOnlySscSnapshot"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        test_store store;
        auto first = issue(provider, 2030);
        auto second = issue(provider, 2040);
        store.write("bundle.pem", first.export_pem().value() + "\n" + second.export_pem().value());
        fs::create_directory(store.directory / "nested");
        store.write(fs::path("nested") / "ignored.crt", "not a certificate");
        auto snapshot = certs::discover_path(provider, store.directory).value();
        expect(snapshot.size() == 2u) << fatal;
        expect(std::ranges::equal(snapshot.at(1).raw_data(), second.raw_data()));
        for (auto name : {"mY", "ROOT", "ca"})
        {
            certs::store_options options;
            options.location = static_cast<x509::store_location>(-1);
            auto invalid = certs::discover_store(provider, name, options);
            expect(!invalid && invalid.error().code == ssc::errc::invalid_argument);
        }
    };
}
