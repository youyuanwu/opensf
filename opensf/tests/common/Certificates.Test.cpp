import std;
import boost.ut;
import opensf.tests.certificates;
import opensf.common.certificates;

namespace certs = opensf::common::certificates;
namespace x509 = ssc::x509;
namespace fs = std::filesystem;
using opensf::tests::issue;
using opensf::tests::test_store;

namespace
{
    x509::certificate with_embedded_null(ssc::provider_context const & provider,
        x509::certificate const & cert, std::string_view name)
    {
        auto der = cert.export_der();
        // A self-signed certificate encodes the issuer before the identical subject.
        auto field = std::ranges::find_end(der, std::as_bytes(std::span(name)));
        if (field.size() < 2) throw std::logic_error("missing certificate fixture field");
        field[1] = std::byte{};
        return x509::certificate_loader::load(provider, der).value();
    }
}

int main()
{
    using namespace boost::ut;

    "DiscoveryDistinguishesAbsentEmptyAndMalformedSources"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        test_store store;
        auto missing = store.directory / "missing";
        auto absent = certs::discover_path(provider, missing);
        expect(!absent && absent.error().code == x509::store_errc::store_not_found);
        expect(!fs::exists(missing));
        expect(!certs::discover_path(provider, {}));
        store.write("ignored.txt", "not a certificate");
        auto empty = certs::discover_path(provider, store.directory).value();
        expect(empty.empty() && empty.selected_provider() == provider.selected_provider());

        auto cert = issue(provider, 2040);
        store.write("a.crt", cert.export_pem().value());
        auto snapshot = certs::discover_path(provider, store.directory).value();
        expect(snapshot.size() == 1u && !snapshot.at(0).has_private_key()) << fatal;
        store.write("z.pem", "not a certificate");
        auto failed = certs::discover_path(provider, store.directory);
        expect(!failed && failed.error().code == x509::certificate_errc::invalid_encoding);
        expect(!certs::discover_path(provider, store.directory / "z.pem"));
        expect(std::ranges::equal(snapshot.at(0).raw_data(), cert.raw_data()));
    };

    "ExplicitFileDiscoveryIgnoresTheSuffixAndRetainsTheSource"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        test_store store;
        auto cert = issue(provider, 2040);
        auto path = store.directory / "leaf.data";
        auto der = cert.raw_data();
        store.write(path.filename(), {reinterpret_cast<char const *>(der.data()), der.size()});
        auto snapshot = certs::discover_path(provider, path).value();
        expect(snapshot.size() == 1u && snapshot.at(0).source_path() == path) << fatal;
        expect(std::ranges::equal(snapshot.at(0).raw_data(), der));
        auto unknown = certs::discover_store(provider, "UnknownStore");
        expect(!unknown && unknown.error().code == ssc::errc::not_supported);
    };

    opensf::tests::run_store_tests();

    "SelectionOrdersRenewalsWithoutFilteringOrAcquiringKeys"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto first = issue(provider, 2040);
        auto expired = issue(provider, 2015);
        auto last = issue(provider, 2040);
        x509::certificate_collection source(provider);
        source.add_range(std::array{first, expired, last}).value();

        x509::by_common_name name{"NODE.example.test"};
        auto matches = certs::find_all(provider, source, name).value();
        auto selected = certs::find_first(provider, source, name).value();
        expect(std::ranges::equal(source.at(0).raw_data(), first.raw_data()));
        source.clear();
        expect(matches.size() == 3u && selected.has_value()) << fatal;
        expect(std::ranges::equal(matches.at(0).raw_data(), last.raw_data()));
        expect(std::ranges::equal(matches.at(1).raw_data(), first.raw_data()));
        expect(std::ranges::equal(matches.at(2).raw_data(), expired.raw_data()));
        expect(std::ranges::equal(selected->raw_data(), matches.at(0).raw_data()));
        expect(!selected->has_private_key() && selected->selected_provider() == provider.selected_provider());
    };

    "SubjectAndSanAreDistinctExactSelectors"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto cert = issue(provider, 2040);
        x509::certificate_collection source(provider);
        source.import_from_pem(cert.export_pem().value()).value();
        expect(certs::find_all(provider, source, x509::by_subject{cert.subject_name().value()}).value().size() == 1u);
        expect(certs::find_first(provider, source, x509::by_dns_san{"API.example.test"}).value().has_value());
        expect(!certs::find_first(provider, source, x509::by_common_name{"node"}).value());
        expect(certs::find_all(provider, source, x509::by_dns_san{"node.example.test"}).value().empty());
        expect(certs::find_all(provider, source, x509::by_dns_san{"*.example.test"}).value().empty());
    };

    "ThumbprintsRequireAnExactDigestAndValidHex"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        auto cert = issue(provider, 2040);
        x509::certificate_collection source(provider);
        source.add_range(std::array{cert, issue(provider, 2045)}).value();
        auto hex = ssc::crypto::to_hex(cert.legacy_sha1_thumbprint().value());
        hex.insert(2, " ");
        auto selected = certs::find_first(provider, source, certs::by_legacy_sha1_thumbprint{hex}).value();
        expect(selected && std::ranges::equal(selected->raw_data(), cert.raw_data()));
        auto digest = cert.fingerprint(ssc::crypto::hash_algorithm::sha256).value();
        expect(certs::find_all(provider, source, x509::by_fingerprint{digest}).value().size() == 1u);
        expect(!certs::find_first(provider, source, certs::by_legacy_sha1_thumbprint{"ab"}).value());
        for (auto invalid : {"abxz", "abc", "a b"})
        {
            auto result = certs::find_all(provider, source, certs::by_legacy_sha1_thumbprint{invalid});
            expect(!result && result.error().code == ssc::errc::invalid_argument);
        }
    };

    "SelectionPreservesFilterSpecificErrors"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        x509::certificate_collection source(provider);
        auto invalid = certs::find_first(provider, source, x509::by_common_name{});
        expect(!invalid && invalid.error().code == ssc::errc::invalid_argument);
        auto cert = issue(provider, 2040);
        source.add_range(std::array{with_embedded_null(provider, cert, "node.example.test"), cert}).value();
        auto found = certs::find_all(provider, source, x509::by_common_name{"node.example.test"}).value();
        expect(found.size() == 1u && std::ranges::equal(found.at(0).raw_data(), cert.raw_data()));
        source.clear();
        source.add_range(std::array{cert, with_embedded_null(provider, cert, "api.example.test")}).value();
        auto malformed = certs::find_first(provider, source, x509::by_dns_san{"api.example.test"});
        expect(!malformed && malformed.error().code == x509::certificate_errc::invalid_extension);
    };
}
