import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.failover;
import opensf.servicemodel.management;
import opensf.servicemodel.manifest;
import opensf.servicemodel.query;
import opensf.servicemodel.queryresults;
import opensf.servicemodel.security;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace ServiceModel;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto names = JsonSerializerFlags::EnumInStringFormat;

    void check(auto & model, std::wstring_view input)
    {
        expect(opensf::deserialize_json(model, input).IsSuccess()) << fatal;
        std::wstring text;
        expect(opensf::serialize_json(model, text, names).IsSuccess() && text == input);
        IFabricJsonSerializable & http = model;
        expect(opensf::serialize_json(http, text, names).IsSuccess() && text == input);
    }

    boost::ut::suite<"ServiceRequestJson"> const tests = []
    {
        "ServiceRequestJson/NetworkRequestsRetainPascalCaseAndStatus"_test = []
        {
            NetworkDescription network;
            check(network, LR"({"NetworkType":"Local","NetworkAddressPrefix":"10.0.0.0\/24"})");
            NetworkInformation info;
            check(info, LR"({"NetworkType":"Local","NetworkName":"net","NetworkAddressPrefix":"10.0.0.0\/24","NetworkStatus":"Ready"})");
            expect(!opensf::deserialize_json(info, LR"({"NetworkStatus":"future"})").IsSuccess());
            DeleteNetworkDescription remove;
            check(remove, LR"({"NetworkName":"net"})");
        };

        "ServiceRequestJson/DeploymentTranslatesNamedSharingScopeToNumericQuery"_test = []
        {
            DeployServicePackageToNodeMessage request;
            check(request, LR"({"ServiceManifestName":"manifest","ApplicationTypeName":"app","ApplicationTypeVersion":"v1","NodeName":"n",)"
                           LR"("PackageSharingPolicy":[{"SharedPackageName":"worker","PackageSharingScope":"Code"}]})");
            std::wstring text;
            expect(request.GetSharingPoliciesFromRest(text).IsSuccess() &&
                text == LR"({"PackageSharingPolicy":[{"SharedPackageName":"worker","PackageSharingScope":2}]})");
            expect(!opensf::deserialize_json(request, LR"({"PackageSharingPolicy":[{"PackageSharingScope":"future"}]})").IsSuccess());
        };

        "ServiceRequestJson/MetadataKeepsMapShapeAndCase"_test = []
        {
            Transport::ClaimsRetrievalMetadata claims;
            expect(opensf::deserialize_json(claims,
                LR"({"type":"aad","metadata":[{"Key":"tenant","Value":"first"},{"Key":"tenant","Value":"second"}]})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(claims, text).IsSuccess() && text == LR"({"type":"aad","metadata":{"tenant":"first"}})");
            expect(claims.get_IsAAD() && claims.get_AADTenant() == L"first");
            TokenValidationServiceMetadata token;
            check(token, LR"({"Metadata":"data","ServiceName":"svc","ServiceDnsName":"service.example"})");
            RepositoryCredentialsDescription repository;
            check(repository, LR"({"username":"sample","password":"","Type":"PlainText"})");
            expect(opensf::deserialize_json(repository, LR"({"email":"test@example.org","IsPasswordEncrypted":true})").IsSuccess());
            expect(!repository.IsPasswordEncrypted && opensf::serialize_json(repository, text).IsSuccess() &&
                text == LR"({"username":"sample","password":"","email":"test@example.org","Type":"PlainText"})");
        };

        "ServiceRequestJson/FailoverUnitKeepsGuidEnvelope"_test = []
        {
            Reliability::FailoverUnitId unit;
            check(unit, LR"({"Id":"01234567-89ab-cdef-0123-456789abcdef"})");
            expect(!opensf::deserialize_json(unit, LR"({"Id":"invalid"})").IsSuccess());
        };
    };
}
