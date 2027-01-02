#include "Common/CryptoUtility.h"
#include "Common/DateTime.h"
#include "Common/Thumbprint.h"
#include "Common/X509FindValue.h"
#include <openssl/x509.h>

import std;
import boost.ut;
import opensf.tests.certificates;
import opensf.common.certificates;
import opensf.common.strings;

namespace certs = opensf::common::certificates;
namespace x509 = ssc::x509;

namespace
{
    using boost::ut::expect;
    using boost::ut::fatal;
    using opensf::tests::issue;
    using opensf::tests::test_store;
    using Common::CryptoUtility;
    using Common::StringUtility;
    using Common::X509FindValue;
    namespace find_type = Common::X509FindType;
    constexpr auto location = Common::X509StoreLocation::LocalMachine;

    void compare_certificate(Common::CertContextUPtr const & legacy, x509::certificate const & selected)
    {
        expect(legacy.get() != nullptr) << fatal;
        int size = i2d_X509(legacy.get(), nullptr);
        expect(size > 0) << fatal;
        std::vector<std::byte> der(size);
        auto cursor = reinterpret_cast<unsigned char *>(der.data());
        expect(i2d_X509(legacy.get(), &cursor) == size) << fatal;
        expect(std::ranges::equal(der, selected.raw_data()));

        Common::Thumbprint thumbprint;
        expect(thumbprint.Initialize(legacy.get()).IsSuccess()) << fatal;
        expect(std::ranges::equal(std::span(thumbprint.Hash(), thumbprint.HashSizeInBytes()),
            selected.legacy_sha1_thumbprint().value()));

        auto expected = Common::DateTime::FromUnixTime(selected.not_after().value().time_since_epoch().count(), 0);
        Common::DateTime expiration;
        // Legacy ASN1_TIME_diff samples whole seconds, then adds a separately sampled clock.
        auto start = Common::DateTime::Now();
        expect(CryptoUtility::GetCertificateExpiration(legacy, expiration).IsSuccess()) << fatal;
        auto elapsed = Common::DateTime::Now() - start;
        expect(expiration >= expected && expiration < expected + Common::TimeSpan::FromSeconds(1) + elapsed);
    }

    const boost::ut::suite<"CertificateCompatibility"> tests = []
    {
        using namespace boost::ut;

        "CertificateCompatibility/SelectorsAndRenewals"_test = []
        {
            auto provider = ssc::provider_context::create().value();
            test_store store;
            auto expired = issue(provider, 2015);
            auto current = issue(provider, 2040);
            auto trailing = issue(provider, 2045);
            std::filesystem::create_directory(store.directory / "nested");
            store.write(std::filesystem::path("nested") / "old.crt",
                expired.export_pem().value() + "\n" + trailing.export_pem().value());
            store.write("current.pem", current.export_pem().value());
            store.write("ignored.txt", trailing.export_pem().value());

            auto path = StringUtility::Utf8ToUtf16(store.directory.native());
            auto snapshot = certs::discover_path(provider, store.directory).value();
            expect(snapshot.size() == 2u) << fatal;
            auto compare = [&](find_type::Enum type, std::wstring const & value, certs::selector const & selector,
                               std::initializer_list<x509::certificate> expected)
            {
                X509FindValue::SPtr filter;
                expect(X509FindValue::Create(type, value, filter).IsSuccess()) << fatal;
                Common::CertContexts legacy;
                expect(CryptoUtility::GetCertificate(location, path, filter, legacy).IsSuccess()) << fatal;
                auto matches = certs::find_all(provider, snapshot, selector).value();
                expect(legacy.size() == expected.size() && matches.size() == expected.size()) << fatal;
                std::size_t index = 0;
                for (auto const & cert : expected)
                {
                    expect(std::ranges::equal(matches.at(index).raw_data(), cert.raw_data()));
                    compare_certificate(legacy[index], matches.at(index));
                    ++index;
                }

                Common::CertContextUPtr first;
                expect(CryptoUtility::GetCertificate(location, path, filter, first).IsSuccess()) << fatal;
                auto selected = certs::find_first(provider, snapshot, selector).value();
                expect(selected.has_value()) << fatal;
                compare_certificate(first, *selected);
            };

            compare(find_type::FindBySubjectName, L"CN=node.example.test",
                x509::by_subject{current.subject_name().value()}, {current, expired});
            compare(find_type::FindBySubjectName, L"NODE.EXAMPLE.TEST",
                x509::by_common_name{"NODE.EXAMPLE.TEST"}, {current, expired});
            compare(find_type::FindByExtension, L"2.5.29.17:3=API.EXAMPLE.TEST",
                x509::by_dns_san{"API.EXAMPLE.TEST"}, {current, expired});
            auto hex = ssc::crypto::to_hex(expired.legacy_sha1_thumbprint().value());
            compare(find_type::FindByThumbprint, StringUtility::Utf8ToUtf16(hex),
                certs::by_legacy_sha1_thumbprint{hex}, {expired});
            for (auto end = hex.size(); end > 2; end -= 2) hex.insert(end - 2, 1, ' ');
            compare(find_type::FindByThumbprint, StringUtility::Utf8ToUtf16(hex),
                certs::by_legacy_sha1_thumbprint{hex}, {expired});
        };

        "CertificateCompatibility/NoMatchAndMalformedNeighbor"_test = []
        {
            auto provider = ssc::provider_context::create().value();
            test_store store;
            auto path = StringUtility::Utf8ToUtf16(store.directory.native());
            auto cert = issue(provider, 2040);
            store.write("valid.crt", cert.export_pem().value());
            X509FindValue::SPtr filter;
            expect(X509FindValue::Create(find_type::FindBySubjectName, L"node.example", filter).IsSuccess()) << fatal;
            Common::CertContexts legacy;
            auto missing = CryptoUtility::GetCertificate(location, path, filter, legacy);
            expect(missing.IsError(Common::ErrorCodeValue::CertificateNotFound) && legacy.empty());
            auto snapshot = certs::discover_path(provider, store.directory).value();
            expect(certs::find_all(provider, snapshot, x509::by_common_name{"node.example"}).value().empty());

            // Legacy skips an invalid neighbor. Discovery must not publish a partial snapshot.
            store.write("broken.pem", "not a certificate");
            expect(CryptoUtility::GetCertificate(location, path, nullptr, legacy).IsSuccess()) << fatal;
            expect(legacy.size() == 1u) << fatal;
            compare_certificate(legacy.front(), cert);
            auto failed = certs::discover_path(provider, store.directory);
            expect(!failed && failed.error().code == x509::certificate_errc::invalid_encoding);
        };
    };
}
