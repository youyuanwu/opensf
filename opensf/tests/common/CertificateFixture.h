#pragma once

import std;
import boost.ut;
import ssc.x509;

namespace opensf::tests
{
    void run_store_tests();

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

    inline x509::certificate issue_identity(ssc::crypto::private_key const & key, int expiryYear)
    {
        using namespace std::chrono;
        auto request = x509::certificate_request::create("CN=node.example.test", key,
            ssc::crypto::signature_scheme::ecdsa_p256_sha256).value();
        x509::subject_alternative_name san;
        san.dns_names.emplace_back("api.example.test");
        request.add_extension(san, false).value();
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
