import std;
import boost.ut;
import opensf.tests.certificates;

int main()
{
    using namespace boost::ut;
    using namespace ssc::crypto;
    namespace fs = std::filesystem;
    "CreateOneboxIdentities"_test = []
    {
        auto provider = ssc::provider_context::create().value();
        for (auto role : {"gateway", "user", "admin", "unlisted", "Node0", "Node1", "Node2"})
        {
            expect(fs::create_directory(role)) << fatal;
            fs::permissions(role, fs::perms::owner_all);
            auto key = private_key::generate_ec(provider, ec_curve::nist_p256, key_export_policy::exportable).value();
            auto cert = opensf::tests::issue_identity(key, 2040);
            auto pin = to_hex(cert.legacy_sha1_thumbprint().value());
            opensf::tests::write_key(fs::path(role) / (pin + ".pem"), key, cert.export_pem().value());
        }
    };
}
