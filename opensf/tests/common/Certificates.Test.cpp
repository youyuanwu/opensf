import std;
import boost.ut;
import ssc.x509;
import opensf.common.certificates;

namespace certs = opensf::common::certificates;
namespace x509 = ssc::x509;

namespace
{
#ifdef _WIN32
    constexpr auto backend = ssc::provider::cng;
#else
    constexpr auto backend = ssc::provider::openssl;
#endif

    x509::certificate issue(ssc::provider_context const & provider, int expiryYear)
    {
        using namespace std::chrono;
        auto key = ssc::crypto::private_key::generate_ec(provider, ssc::crypto::ec_curve::nist_p256).value();
        auto request = x509::certificate_request::create("CN=node.example.test", key,
            ssc::crypto::signature_scheme::ecdsa_p256_sha256).value();
        x509::subject_alternative_name san;
        san.dns_names.emplace_back("api.example.test");
        request.add_extension(san, false).value();
        auto identity = request.create_self_signed(
            sys_days{year{2010}/January/1}, sys_days{year{expiryYear}/January/1}).value();
        return x509::certificate_loader::load(provider, identity.raw_data()).value();
    }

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

    "SelectionOrdersRenewalsWithoutFilteringOrAcquiringKeys"_test = []
    {
        auto provider = ssc::provider_context::create(backend).value();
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
        expect(!selected->has_private_key() && selected->selected_provider() == backend);
    };

    "SubjectAndSanAreDistinctExactSelectors"_test = []
    {
        auto provider = ssc::provider_context::create(backend).value();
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
        auto provider = ssc::provider_context::create(backend).value();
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
        auto provider = ssc::provider_context::create(backend).value();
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
