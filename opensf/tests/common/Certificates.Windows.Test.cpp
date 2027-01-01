#include "CertificateFixture.h"

import opensf.common.certificates;

namespace certs = opensf::common::certificates;

void opensf::tests::run_store_tests()
{
    using namespace boost::ut;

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
