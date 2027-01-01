#include "CertificateFixture.h"

import opensf.common.certificates;

namespace certs = opensf::common::certificates;

void opensf::tests::run_store_tests()
{
    using namespace boost::ut;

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
