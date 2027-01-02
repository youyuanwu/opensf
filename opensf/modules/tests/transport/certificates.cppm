export module opensf.tests.transport.certificates;

import std;
import boost.ut;
import opensf.common.strings;
import opensf.servicemodel.security;
export import opensf.tests.certificates;

export namespace opensf::tests
{
    struct tcp_identities
    {
        test_store store;
        ssc::provider_context provider = ssc::provider_context::create().value();

        tcp_identities()
        {
            std::filesystem::permissions(store.directory, std::filesystem::perms::owner_all);
        }

        std::wstring add(char const * path, int expiryYear = 2040)
        {
            using namespace ssc::crypto;
            auto key = private_key::generate_ec(provider, ec_curve::nist_p256, key_export_policy::exportable).value();
            return add(path, key, expiryYear);
        }

        std::wstring add(char const * path, ssc::crypto::private_key const & key, int expiryYear)
        {
            auto cert = issue_identity(key, expiryYear);
            write_key(store.directory / path, key, cert.export_pem().value());
            return Common::StringUtility::Utf8ToUtf16(ssc::crypto::to_hex(cert.legacy_sha1_thumbprint().value()));
        }

        Transport::SecuritySettings settings(std::wstring const & local, std::wstring const & remote,
            std::wstring const & secondary = {}, Common::SecurityConfig::X509NameMap const & names = {},
            Common::SecurityConfig::IssuerStoreKeyValueMap const & stores = {}) const
        {
            Transport::SecuritySettings result;
            auto error = Transport::SecuritySettings::FromConfiguration(L"X509",
                Common::StringUtility::Utf8ToUtf16(store.directory.native()), L"LocalMachine", L"FindByThumbprint",
                local, secondary, L"EncryptAndSign", remote, names, stores, L"", L"", L"", L"", result);
            boost::ut::expect(error.IsSuccess()) << boost::ut::fatal;
            return result;
        }
    };
}
