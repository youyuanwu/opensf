import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.modelv2;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace ServiceModel::ModelV2;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto names = JsonSerializerFlags::EnumInStringFormat;

    void check(auto & model, std::wstring_view input)
    {
        expect(opensf::deserialize_json(model, input).IsSuccess()) << fatal;
        std::wstring text;
        expect(opensf::serialize_json(model, text, names).IsSuccess()) << fatal;
        expect(text == input);
        IFabricJsonSerializable & http = model;
        expect(opensf::serialize_json(http, text, names).IsSuccess() && text == input);
    }

    boost::ut::suite<"ModelV2Json"> const tests = []
    {
        "ModelV2Json/GatewayRoutesKeepNestedMatchersAndDestinationOrder"_test = []
        {
            constexpr auto input = LR"({"name":"edge","properties":{"description":"gateway","sourceNetwork":{"name":"public","endpointRefs":[]},)"
                                   LR"("destinationNetwork":{"name":"private","endpointRefs":[{"name":"api"}]},"status":"Ready","statusDetails":"",)"
                                   LR"("tcp":[{"name":"db","port":1433,"destination":{"applicationName":"app","serviceName":"db","endpointName":"sql"}}],)"
                                   LR"("http":[{"name":"web","port":80,"hosts":[{"name":"example.org","routes":[{"name":"users",)"
                                   LR"("match":{"path":{"value":"\/v1","rewrite":"\/","type":"Prefix"},"headers":[{"name":"x-id","value":"42","type":"Exact"}]},)"
                                   LR"("destination":{"applicationName":"app","serviceName":"svc","endpointName":"api"}}]}]}],"ipAddress":"10.0.0.1"}})";
            GatewayResourceDescription gateway;
            check(gateway, input);
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&gateway, bytes).IsSuccess()) << fatal;
            GatewayResourceDescription restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(restored.ToString() == input);
            std::wstring text;
            expect(opensf::serialize_json(gateway, text).IsSuccess() && text.contains(LR"("status":2)") && text.contains(LR"("type":1)"));
            expect(!opensf::deserialize_json(gateway, LR"({"properties":{"tcp":[{"port":-1}]}})").IsSuccess());
            expect(!opensf::deserialize_json(gateway, LR"({"properties":{"http":[{"hosts":[{"routes":[{"match":{"path":{"type":"future"}}}]}]}]}})").IsSuccess());
        };

        "ModelV2Json/EmptyRoutingListsAreOmittedButNetworkEndpointsRemain"_test = []
        {
            GatewayResourceDescription gateway;
            expect(GatewayResourceDescription::FromString(
                LR"({"name":"edge","properties":{"tcp":[],"http":[{"name":"web","port":"80.5","hosts":[]}],"status":"Ready"}})", gateway).IsSuccess()) << fatal;
            expect(gateway.ToString() == LR"({"name":"edge","properties":{"description":"","sourceNetwork":{"name":"","endpointRefs":[]},)"
                                         LR"("destinationNetwork":{"name":"","endpointRefs":[]},"status":"Ready","statusDetails":"","http":[{"name":"web","port":80}],"ipAddress":""}})");
            HttpRouteMatchRule rule;
            check(rule, LR"({"path":{"value":"x","rewrite":"","type":"Prefix"}})");
            NetworkResourceDescription request;
            check(request, LR"({"name":"net","properties":{"kind":"Local","networkAddressPrefix":"10.0.0.0\/24"}})");
            NetworkResourceDescriptionQueryResult result;
            check(result, LR"({"name":"net","properties":{"kind":"Local","networkAddressPrefix":"10.0.0.0\/24","status":"Ready","statusDetails":""}})");
        };

        "ModelV2Json/CodePackagesPreserveResourceLimitsAndInstanceView"_test = []
        {
            ContainerCodePackageDescription package;
            check(package, LR"({"name":"worker","image":"example","imageRegistryCredential":{"server":"registry","username":"user"},)"
                           LR"("entryPoint":"run","commands":["start"],"reliableCollectionsRefs":[{"name":"db","doNotPersistState":false}],)"
                           LR"("volumeRefs":[{"name":"data","destinationPath":"data","readOnly":true}],"endpoints":[{"name":"api","port":8080}],)"
                           LR"("environmentVariables":[{"name":"mode","value":"dev"}],"settings":[{"name":"color","value":"blue"}],)"
                           LR"("resources":{"requests":{"memoryInGB":0.5,"cpu":0.25},"limits":{"memoryInGB":1.5,"cpu":0.75}},)"
                           LR"("instanceView":{"restartCount":-1,"currentState":{"state":"running","exitCode":0},"previousState":{"state":"exited","exitCode":4294967295}},)"
                           LR"("diagnostics":{"enabled":false,"sinkRefs":[]},"labels":[{"name":"tag","value":"v1"}]})");
            expect(!opensf::deserialize_json(package, LR"({"instanceView":{"currentState":{"exitCode":4294967296}}})").IsSuccess());
            expect(!opensf::deserialize_json(package, LR"({"resources":{"limits":{"cpu":"invalid"}}})").IsSuccess());
            ContainerCodePackageDescription sparse;
            expect(opensf::deserialize_json(sparse,
                LR"({"commands":[],"endpoints":[],"resources":{"requests":{"memoryInGB":"0.5","cpu":"0.25"}},"settings":[],"labels":[]})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(sparse, text).IsSuccess() &&
                text == LR"({"name":"","image":"","imageRegistryCredential":{},"resources":{"requests":{"memoryInGB":0.5,"cpu":0.25}}})");
        };

        "ModelV2Json/ScalingUsesDifferentTriggerAndMetricDiscriminators"_test = []
        {
            AutoScalingPolicy policy;
            check(policy, LR"({"name":"load","trigger":{"Kind":"AverageLoad","metric":{"kind":"Resource","name":"cpu"},)"
                          LR"("lowerLoadThreshold":0.25,"upperLoadThreshold":0.75,"scaleIntervalInSeconds":30},)"
                          LR"("mechanism":{"kind":"AddRemoveReplica","minCount":1,"maxCount":5,"scaleIncrement":2}})");
            std::wstring text;
            expect(opensf::serialize_json(policy, text).IsSuccess() && text.contains(LR"("trigger":{"Kind":0,"metric":{"kind":0,)"));
            expect(!opensf::deserialize_json(policy, LR"({"mechanism":{"kind":"future"}})").IsSuccess());
            AverageLoadScalingTrigger trigger;
            check(trigger, LR"({"Kind":"AverageLoad","lowerLoadThreshold":0.5,"upperLoadThreshold":1.5,"scaleIntervalInSeconds":30})");
            expect(!opensf::deserialize_json(trigger, LR"({"scaleIntervalInSeconds":-1})").IsSuccess());
        };

        "ModelV2Json/ServiceAndReplicaInheritOnlyTheirWireFields"_test = []
        {
            ApplicationDescription app;
            check(app, LR"({"name":"app","properties":{"description":"","debugParams":"","services":[{"name":"svc","properties":{"osType":"Linux",)"
                       LR"("codePackages":[],"autoScalingPolicies":[],"networkRefs":[],"description":"","replicaCount":2,"healthState":"Ok","status":"Active"}}]}})");
            ContainerServiceQueryResult service;
            check(service, LR"({"name":"svc","properties":{"osType":"Linux","codePackages":[],"autoScalingPolicies":[],"networkRefs":[],)"
                           LR"("description":"","replicaCount":1,"healthState":"Ok","status":"Active"}})");
            ServiceReplicaDescription replica;
            check(replica, LR"({"osType":"Linux","codePackages":[],"autoScalingPolicies":[],"networkRefs":[],"diagnostics":{"enabled":true,"sinkRefs":["s"]},"replicaName":"r"})");
            ApplicationDescriptionQueryResult query;
            check(query, LR"({"name":"app","properties":{"description":"test","healthState":"Ok","status":"Ready"}})");
            expect(opensf::deserialize_json(query, LR"({"properties":{"statusDetails":"problem","unhealthyEvaluation":"reason","serviceNames":["a"]}})").IsSuccess());
            std::wstring text;
            expect(opensf::serialize_json(query, text, names).IsSuccess() &&
                text == LR"({"name":"app","properties":{"description":"test","serviceNames":["a"],"healthState":"Ok","statusDetails":"problem","status":"Ready","unhealthyEvaluation":"reason"}})");
        };

        "ModelV2Json/DiagnosticsKeepStringKindsAndShadowedFields"_test = []
        {
            constexpr auto input = LR"({"kind":"pipeline","name":"sink","description":"test","accountName":"account","namespace":"ns",)"
                                   LR"("maConfigUrl":"ma","fluentdConfigUrl":"fluent","autoKeyConfigUrl":"config"})";
            AzureInternalMonitoringPipelineSink sink;
            expect(opensf::deserialize_json(sink, input).IsSuccess()) << fatal;
            expect(sink.get_AccountName() == L"account" && sink.get_Namespace() == L"ns");
            DiagnosticsSinkBase sliced = sink;
            std::wstring text;
            expect(opensf::serialize_json(sliced, text).IsSuccess() && text == input);
            sink.put_AccountName(L"changed");
            auto expected = std::wstring(input);
            expected.pop_back();
            expected += LR"(,"accountName":"changed","namespace":"ns","maConfigUrl":"ma","fluentdConfigUrl":"fluent","autoKeyConfigUrl":"config"})";
            expect(opensf::serialize_json(sink, text).IsSuccess() && text == expected);
            IFabricJsonSerializable & http = sink;
            expect(opensf::serialize_json(http, text).IsSuccess() && text == expected);
            expect(opensf::deserialize_json(sink, text).IsSuccess());
            sliced = sink;
            expect(opensf::serialize_json(sliced, text).IsSuccess() && text.contains(LR"("accountName":"changed")"));
            DiagnosticsDescription2 diagnostics;
            check(diagnostics, L"{\"sinks\":[" + std::wstring(input) + LR"(],"enabled":true,"defaultSinkRefs":["sink"]})");
        };
    };
}
