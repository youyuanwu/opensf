#include "ServiceModel/ServiceEndpoints.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.manifest;
import opensf.servicemodel.query;
import opensf.servicemodel.queryresults;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace ServiceModel;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    boost::ut::suite<"ReflectedJson"> const tests = []
    {
        "ReflectedJson/EndpointFormsShareFirstValueAndEscaping"_test = []
        {
            for (auto text : {LR"({"Endpoints":{"a":"tcp://host","a":"other","n":5}})",
                              LR"({"Endpoints":[{"Key":"a","Value":"tcp://host"},{"Value":"other","Key":"a"},{"Key":"n","Value":5}]})"})
            {
                ServiceEndpoints endpoints;
                expect(endpoints.FromJsonString(text).IsSuccess()) << fatal;
                std::wstring output;
                expect(endpoints.ToJsonString(output).IsSuccess()) << fatal;
                expect(output == LR"({"Endpoints":{"a":"tcp:\/\/host","n":"5.000000"}})");
            }
            ServiceEndpoints endpoints;
            for (auto text : {L"tcp://host:123", LR"({"Endpoints":false})", LR"({"Endpoints":{"a":"x"})", L"{}{}"})
            {
                expect(endpoints.FromJsonString(text).IsError(ErrorCodeValue::SerializationError));
            }
        };

        "ReflectedJson/ContinuationTokenKeepsBothFormats"_test = []
        {
            ApplicationTypeQueryContinuationToken const token(L"App+Type", L"1/2");
            std::wstring text;
            expect(opensf::serialize_json(token, text).IsSuccess()) << fatal;
            expect(text == LR"({"Name":"App+Type","Version":"1\/2"})");
            ApplicationTypeQueryContinuationToken parsed;
            expect(Parser::ParseContinuationToken(L"Legacy+1.0", parsed).IsSuccess()) << fatal;
            expect(parsed.get_ApplicationTypeName() == L"Legacy" && parsed.get_ApplicationTypeVersion() == L"1.0");
            ApplicationTypeQueryContinuationToken partial;
            expect(Parser::ParseContinuationToken(LR"({"Name":"MissingVersion"})", partial).IsError(ErrorCodeValue::InvalidArgument));
        };

        "ReflectedJson/DeletedApplicationsPreserveArraySemantics"_test = []
        {
            InternalDeletedApplicationsQueryObject query({L"existing"});
            expect(opensf::deserialize_json(query, LR"({"ApplicationIds":["a",42],"Future":1})").IsSuccess()) << fatal;
            expect(opensf::deserialize_json(query, LR"({"ApplicationIds":null})").IsSuccess());
            std::wstring text;
            expect(opensf::serialize_json(query, text).IsSuccess()) << fatal;
            expect(text == LR"({"ApplicationIds":["existing","a","42.000000"]})");
            expect(!opensf::deserialize_json(query, LR"({"ApplicationIds":true})").IsSuccess());
        };

        "ReflectedJson/SharingScopeStaysNumericAcrossBinaryRoundTrip"_test = []
        {
            PackageSharingPolicyList policies;
            expect(policies.FromJsonString(
                LR"({"PackageSharingPolicy":[{"SharedPackageName":"code","PackageSharingScope":"2.8"},{"PackageSharingScope":null}]})")
                .IsSuccess()) << fatal;
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&policies, bytes).IsSuccess()) << fatal;
            PackageSharingPolicyList restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text).IsSuccess()) << fatal;
            expect(text == LR"({"PackageSharingPolicy":[{"SharedPackageName":"code","PackageSharingScope":2},{"SharedPackageName":"","PackageSharingScope":0}]})");
            expect(!policies.FromJsonString(LR"({"PackageSharingPolicy":[{"PackageSharingScope":4294967296}]})").IsSuccess());
            expect(!policies.FromJsonString(LR"({"PackageSharingPolicy":[{"PackageSharingScope":-1}]})").IsSuccess());
        };

        "ReflectedJson/NetworkPoliciesBindNestedEndpoints"_test = []
        {
            NetworkPoliciesDescription policies;
            expect(NetworkPoliciesDescription::FromString(
                LR"({"ContainerNetworkPolicies":[{"NetworkRef":"blue","EndpointBindings":[{"EndpointRef":"http","Extra":5}]}]})",
                policies).IsSuccess()) << fatal;
            expect(policies.ContainerNetworkPolicies.size() == 1u) << fatal;
            auto & network = policies.ContainerNetworkPolicies.front();
            expect(network.EndpointBindings.size() == 1u) << fatal;
            auto & binding = network.EndpointBindings.front();
            expect(binding.EndpointRef == L"http" && network.NetworkRef == L"blue");
            expect(ContainerNetworkPolicyEndpointBindingDescription::FromString(LR"({"EndpointRef":null})", binding).IsSuccess());
            expect(binding.EndpointRef == L"http");
            expect(!ContainerNetworkPolicyDescription::FromString(LR"({"EndpointBindings":[false]})", network).IsSuccess());
        };

        "ReflectedJson/ContainerInfoKeepsGatewayByteEnvelope"_test = []
        {
            ContainerInfoData const info{std::wstring(L"/\U0001f30d\0extra", 9)};
            std::unique_ptr<std::vector<std::byte>> bytes;
            expect(opensf::serialize_json(info, bytes, JsonSerializerFlags::EnumInStringFormat).IsSuccess()) << fatal;
            std::string_view text(reinterpret_cast<char const *>(bytes->data()), bytes->size());
            expect(text == R"({"Content":"\/\ud83c\udf0d"})");
            ContainerInfoData parsed;
            expect(opensf::deserialize_json(parsed, bytes).IsSuccess()) << fatal;
            expect(parsed.Content == L"/\U0001f30d");
        };
    };
}
