export module opensf.tests.certificates;

import std;
import boost.ut;
export import ssc.x509;

export namespace opensf::tests
{
    // The individual test executables define these hooks in ordinary translation units.
    extern "C++"
    {
        void run_store_tests();
        int run_credential_tests(int argc, char ** argv);
        void check_bindings(ssc::provider_context const & provider, ssc::crypto::private_key const & key);
        void check_sessions(ssc::provider_context const & provider, ssc::crypto::private_key const & key);
    }

    namespace fs = std::filesystem;
    namespace x509 = ssc::x509;

    struct test_store
    {
        fs::path directory;

        test_store()
        {
            std::array<std::byte, 12> id;
            ssc::random::fill(id).value();
            directory = fs::temp_directory_path() / ("opensf-certificates-" + ssc::crypto::to_hex(id));
            if (!fs::create_directory(directory)) throw std::runtime_error("cannot create certificate fixture");
        }

        ~test_store()
        {
            std::error_code ec;
            fs::remove_all(directory, ec);
            boost::ut::expect(!ec);
        }

        void write(fs::path const & name, std::string_view contents) const
        {
            std::ofstream stream(directory / name, std::ios::binary);
            stream.exceptions(std::ios::badbit | std::ios::failbit);
            stream << contents;
            stream.close();
        }
    };

    inline void write_key(fs::path const & path, ssc::crypto::private_key const & key,
        std::string_view certificate = {})
    {
        auto pem = key.export_unencrypted_pkcs8_pem().value();
        std::ofstream stream(path, std::ios::binary);
        stream.exceptions(std::ios::badbit | std::ios::failbit);
        if (!certificate.empty()) stream << certificate << '\n';
        stream.write(reinterpret_cast<char const *>(pem.bytes().data()), pem.bytes().size());
        stream.close();
    }

    inline x509::certificate issue_identity(ssc::crypto::private_key const & key, int expiryYear,
        char const * purpose = nullptr)
    {
        using namespace std::chrono;
        auto request = x509::certificate_request::create("CN=node.example.test", key,
            ssc::crypto::signature_scheme::ecdsa_p256_sha256).value();
        x509::subject_alternative_name san;
        san.dns_names.emplace_back("api.example.test");
        request.add_extension(san, false).value();
        if (purpose) request.add_extension(x509::enhanced_key_usage{{purpose}}, false).value();
        return request.create_self_signed(
            sys_days{year{2010}/January/1}, sys_days{year{expiryYear}/January/1}).value();
    }

    inline x509::certificate issue(ssc::provider_context const & provider, int expiryYear)
    {
        auto key = ssc::crypto::private_key::generate_ec(provider, ssc::crypto::ec_curve::nist_p256).value();
        auto identity = issue_identity(key, expiryYear);
        return x509::certificate_loader::load(provider, identity.raw_data()).value();
    }

    inline bool signs_with(ssc::x509::certificate const & identity, ssc::x509::certificate const & leaf)
    {
        constexpr auto scheme = ssc::crypto::signature_scheme::ecdsa_p256_sha256;
        auto signature = identity.get_private_key().value().sign(scheme, leaf.raw_data()).value();
        return leaf.public_key().value().verify(scheme, leaf.raw_data(), signature).value();
    }
}
