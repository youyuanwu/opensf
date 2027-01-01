#include "CertificateFixture.h"

import opensf.common.certificates;

namespace certs = opensf::common::certificates;

namespace
{
    auto generate_key(ssc::provider_context const & provider)
    {
        return ssc::crypto::private_key::generate_ec(provider, ssc::crypto::ec_curve::nist_p256,
            ssc::crypto::key_export_policy::exportable).value();
    }

    void write_key(std::filesystem::path const & path, ssc::crypto::private_key const & key,
        std::string_view certificate = {})
    {
        auto pem = key.export_unencrypted_pkcs8_pem().value();
        std::ofstream stream(path, std::ios::binary);
        stream.exceptions(std::ios::badbit | std::ios::failbit);
        if (!certificate.empty()) stream << certificate << '\n';
        stream.write(reinterpret_cast<char const *>(pem.bytes().data()), pem.bytes().size());
        stream.close();
    }
}

void opensf::tests::run_store_tests()
{
    using namespace boost::ut;

    "LinuxIdentityKeepsDuplicateSourcesAndRejectsReplacedLeaves"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        test_store store;
        fs::permissions(store.directory, fs::perms::owner_all);
        certs::store_options options;
        options.x509_folder = store.directory;
        auto key = generate_key(provider);
        auto leaf = issue_identity(key, 2040);
        auto pem = leaf.export_pem().value();
        auto combined = store.directory / "z.pem";
        write_key(combined, key, pem);
        store.write("a.crt", pem);
        store.write("other.crt", issue(provider, 2050).export_pem().value());
        auto all = certs::find_identity_candidates(provider, x509::by_common_name{"node.example.test"}, options).value();
        expect(all.size() == 3u && all.front().certificate_path == store.directory / "other.crt");
        auto filter = x509::by_fingerprint{leaf.fingerprint(ssc::crypto::hash_algorithm::sha256).value()};
        auto matches = certs::find_identity_candidates(provider, filter, options).value();
        expect(matches.size() == 2u) << fatal;
        expect(matches[0].certificate_path == combined && matches[1].certificate_path == store.directory / "a.crt");
        expect(!matches[0].leaf.has_private_key() && !matches[1].leaf.has_private_key());
        auto identity = certs::load_identity(provider, matches[0]).value();
        expect(!certs::load_identity(provider, matches[0], combined));
        expect(!certs::load_identity(provider, matches[1]));
        write_key(combined, key, issue_identity(key, 2050).export_pem().value());
        auto changed = certs::load_identity(provider, matches[0]);
        expect(!changed && changed.error().code == ssc::errc::invalid_state);
        fs::remove(combined);
        expect(!certs::load_identity(provider, matches[0]));
        expect(signs_with(identity, leaf));
        store.write("bad.pem", "invalid");
        auto failed = certs::find_identity_candidates(provider, filter, options);
        expect(!failed && failed.error().code == x509::certificate_errc::invalid_encoding);
    };

    "LinuxIdentityRequiresAnExplicitMatchingReadableSidecar"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        test_store store;
        fs::permissions(store.directory, fs::perms::owner_all);
        certs::store_options options;
        options.x509_folder = store.directory;
        auto key = generate_key(provider);
        auto leaf = issue_identity(key, 2040);
        store.write("leaf.crt", leaf.export_pem().value());
        auto candidates = certs::find_identity_candidates(provider, x509::by_common_name{"node.example.test"}, options).value();
        expect(candidates.size() == 1u) << fatal;
        auto const & candidate = candidates.front();
        auto path = store.directory / "leaf.prv";
        auto missing = certs::load_identity(provider, candidate, path);
        expect(!missing && missing.error().code == x509::store_errc::store_not_found);
        write_key(path, generate_key(provider));
        auto mismatch = certs::load_identity(provider, candidate, path);
        expect(!mismatch && mismatch.error().code == ssc::crypto::key_errc::key_mismatch);
        write_key(path, key);
        expect(!certs::load_identity(provider, candidate));
        auto identity = certs::load_identity(provider, candidate, path).value();
        expect(signs_with(identity, leaf));
        fs::permissions(path, fs::perms::none);
        auto readable = std::ifstream(path).is_open();
        auto denied = certs::load_identity(provider, candidate, path);
        fs::permissions(path, fs::perms::owner_read | fs::perms::owner_write);
        if (!readable) expect(!denied && denied.error().code == x509::store_errc::access_denied);
        else expect(denied.has_value());
    };

    "LinuxPersonalStoreScansConfiguredFilesThenPemRecursively"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        test_store store;
        auto leaf = issue(provider, 2030);
        auto renewal = issue(provider, 2040);
        fs::create_directory(store.directory / "nested");
        store.write(fs::path("nested") / "leaf.custom", leaf.export_pem().value() + "\n" + renewal.export_pem().value());
        store.write("a.pem", renewal.export_pem().value());
        store.write("ignored.crt", "not a certificate");
        store.write("ignored.prv", "not a certificate");
        certs::store_options options;
        options.x509_folder = store.directory;
        options.certificate_extension = ".custom";
        for (auto name : {"mY", ""})
        {
            auto snapshot = certs::discover_store(provider, name, options).value();
            expect(snapshot.size() == 2u) << fatal;
            expect(std::ranges::equal(snapshot.at(0).raw_data(), leaf.raw_data()));
            auto latest = certs::find_first(provider, snapshot, x509::by_common_name{"node.example.test"}).value();
            expect(latest && std::ranges::equal(latest->raw_data(), renewal.raw_data()));
        }
        options.certificate_extension = ".pem";
        expect(certs::discover_store(provider, "My", options).value().size() == 1u);
        options.location = x509::store_location::current_user;
        expect(!certs::discover_store(provider, "My", options));
    };

    "LinuxDiscoveryRejectsMalformedAndOversizedCandidates"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        test_store store;
        auto pem = issue(provider, 2040).export_pem().value();
        store.write("a.crt", pem);
        store.write("b.pem", pem + "bad footer\n" + pem);
        auto malformed = certs::discover_path(provider, store.directory);
        expect(!malformed && malformed.error().code == x509::certificate_errc::invalid_encoding);
        fs::resize_file(store.directory / "b.pem", x509::certificate_limits{}.max_input_bytes + 1);
        auto oversized = certs::discover_path(provider, store.directory);
        expect(!oversized && oversized.error().code == ssc::errc::limit_exceeded);
    };

    "LinuxDiscoveryDoesNotCreateOrIgnoreInaccessibleStores"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        test_store store;
        certs::store_options options;
        options.x509_folder = store.directory / "personal";
        auto missing = certs::discover_store(provider, "My", options);
        expect(!missing && missing.error().code == x509::store_errc::store_not_found);
        expect(fs::create_directory(options.x509_folder)) << fatal;
        auto invalid = certs::find_identity_candidates(provider, x509::by_common_name{}, options);
        expect(!invalid && invalid.error().code == ssc::errc::invalid_argument);
        fs::permissions(options.x509_folder, fs::perms::none);
        std::error_code ec;
        fs::directory_iterator probe(options.x509_folder, ec);
        auto read = certs::discover_store(provider, "My", options);
        fs::permissions(options.x509_folder, fs::perms::owner_all);
        if (ec == std::errc::permission_denied)
            expect(!read && read.error().code == x509::store_errc::access_denied);
        else
            expect(!ec && read && read->empty());
    };
}
