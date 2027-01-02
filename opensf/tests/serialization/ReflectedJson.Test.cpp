#include "Common/macro.h"
#include "ServiceModel/QueryResultMacroDefinitions.h"
#include "ServiceModel/ServiceEndpoints.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.manifest;
import opensf.servicemodel.naming;
import opensf.servicemodel.query;
import opensf.servicemodel.queryresults;
import opensf.servicemodel.upgrades;

#include "ServiceModel/ApplicationNameQueryResultWrapper.h"
#include "ServiceModel/ApplicationQueryResultWrapper.h"
#include "ServiceModel/ServiceNameQueryResultWrapper.h"
#include "ServiceModel/ServiceQueryResultWrapper.h"
#include "httpgateway/DeployedApplicationQueryResultWrapper.h"

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace ServiceModel;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto gatewayFlags = static_cast<JsonSerializerFlags>(
        JsonSerializerFlags::EnumInStringFormat | JsonSerializerFlags::DateTimeInIsoFormat);

    template<class T>
    void CheckListWireFormat(T const & item, std::wstring const & gatewayJson)
    {
        std::vector<T> results;
        // Read tick strings: the ISO sentinel for a zero date predates the SF parser's range.
        auto input = L"[" + item.ToString() + L"]";
        expect(opensf::deserialize_json(results, input).IsSuccess()) << fatal;
        std::wstring output;
        expect(opensf::serialize_json(results, output, gatewayFlags).IsSuccess()) << fatal;
        expect(output == L"[" + gatewayJson + L"]");
    }

    struct QueryEnvelope : IFabricJsonSerializable
    {
        NodeDeactivationQueryResult Deactivation;
        std::vector<LoadMetricReport> Reports;

        void JsonProperties(JsonFields & fields) override
        {
            fields.Field(L"Deactivation", Deactivation);
            fields.Field(L"Reports", Reports);
        }
    };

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

        "ReflectedJson/LoadReportsPreserveTimestampFlagsAndNumbers"_test = []
        {
            ReplicaLoadInformationQueryResult result;
            expect(opensf::deserialize_json(result,
                LR"({"PartitionId":"12345678-1234-1234-1234-123456789abc","ReplicaOrInstanceId":"9007199254740993",)"
                LR"("ReportedLoad":[{"Name":"cpu","Value":"42.75","CurrentValue":"2.5","LastReportedUtc":"116444736000000000"}]})")
                .IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(result, text, JsonSerializerFlags::DateTimeInIsoFormat).IsSuccess()) << fatal;
            expect(text.contains(LR"("ReplicaOrInstanceId":"9007199254740993")"));
            expect(text.contains(LR"("Value":42,"LastReportedUtc":"1970-01-01T00:00:00.000Z","CurrentValue":2.5)"));
            ReplicaLoadInformationQueryResult restored;
            expect(opensf::deserialize_json(restored, text).IsSuccess()) << fatal;
            expect(restored.ToString().contains(LR"("LastReportedUtc":"116444736000000000")"));
            LoadMetricReport report;
            for (auto invalid : {LR"({"CurrentValue":"nan"})", LR"({"CurrentValue":true})",
                                 LR"({"Value":-1})", LR"({"LastReportedUtc":"invalid"})"})
            {
                expect(!opensf::deserialize_json(report, invalid).IsSuccess());
            }
            LoadMetricReport nonfinite(L"cpu", 0, std::numeric_limits<double>::infinity(), DateTime::Zero);
            text = L"unchanged";
            expect(!opensf::serialize_json(nonfinite, text).IsSuccess());
            expect(text == L"unchanged");
        };

        "ReflectedJson/ApplicationLoadRetainsQuotedCapacities"_test = []
        {
            ApplicationLoadInformationQueryResult result;
            expect(opensf::deserialize_json(result,
                LR"({"ApplicationName":"fabric:/a","MinimumNodes":"1","MaximumNodes":4,"NodeCount":2,)"
                LR"("ApplicationLoadMetricInformation":[{"Name":"cpu","ReservationCapacity":"-1","ApplicationCapacity":"9007199254740993","ApplicationLoad":"3"}]})")
                .IsSuccess()) << fatal;
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&result, bytes).IsSuccess()) << fatal;
            ApplicationLoadInformationQueryResult restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            auto text = restored.ToString();
            expect(text.contains(LR"("MinimumNodes":1,"MaximumNodes":4,"NodeCount":2)"));
            expect(text.contains(LR"("ReservationCapacity":"-1","ApplicationCapacity":"9007199254740993","ApplicationLoad":"3")"));
        };

        "ReflectedJson/DeactivationPreservesEnumFlagsAndSafetyChecks"_test = []
        {
            constexpr auto input =
                LR"({"NodeDeactivationIntent":"Restart","NodeDeactivationStatus":"Completed","NodeDeactivationTask":[)"
                LR"({"NodeDeactivationTaskId":{"Id":"task","NodeDeactivationTaskType":"Repair"},"NodeDeactivationIntent":"Pause"}],)"
                LR"("PendingSafetyChecks":[{"SafetyCheck":{"Kind":"EnsureSeedNodeQuorum"}},)"
                LR"({"SafetyCheck":{"Kind":"EnsurePartitionQuorum","PartitionId":"12345678-1234-1234-1234-123456789abc"}}]})";
            NodeDeactivationQueryResult result;
            expect(opensf::deserialize_json(result, input).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(result, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == input);
            std::wstring numeric;
            expect(opensf::serialize_json(result, numeric).IsSuccess()) << fatal;
            expect(numeric.contains(LR"("NodeDeactivationIntent":2)"));
            expect(numeric.contains(LR"("Kind":2,"PartitionId":)"));
            QueryEnvelope parent;
            expect(opensf::deserialize_json(parent, L"{\"Deactivation\":" + numeric + L"}").IsSuccess()) << fatal;
            parent.Reports.emplace_back(L"mem", 1, 1.5, DateTime::FromUnixTime(0, 0));
            expect(opensf::serialize_json(parent, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(input));
            expect(text.contains(LR"("LastReportedUtc":"1970-01-01T00:00:00.000Z")"));
            expect(!opensf::deserialize_json(result, LR"({"NodeDeactivationStatus":"future"})").IsSuccess());
            expect(!opensf::deserialize_json(result, LR"({"PendingSafetyChecks":[false]})").IsSuccess());
        };

        "ReflectedJson/NodeKeepsUnsignedInstanceAndNestedDeactivation"_test = []
        {
            NodeQueryResult node;
            expect(opensf::deserialize_json(node,
                LR"({"Name":"node0","NodeStatus":"Up","HealthState":"Ok","IsSeedNode":true,"Id":{"Id":"a"},)"
                LR"("InstanceId":"18446744073709551615","NodeUpTimeInSeconds":"9007199254740993",)"
                LR"("NodeDeactivationInfo":{"NodeDeactivationIntent":"Restart","NodeDeactivationStatus":"Completed",)"
                LR"("PendingSafetyChecks":[{"SafetyCheck":{"Kind":"EnsureSeedNodeQuorum"}}]},"NodeUpAt":"116444736000000000"})")
                .IsSuccess()) << fatal;
            expect(node.get_InstanceId() == std::numeric_limits<std::uint64_t>::max());
            expect(opensf::deserialize_json(node, LR"({"InstanceId":null})").IsSuccess());
            auto text = node.ToString();
            expect(text.contains(LR"("NodeStatus":1,"NodeUpTimeInSeconds":"9007199254740993","HealthState":1,"IsSeedNode":true)"));
            expect(text.contains(LR"("Id":{"Id":"a"},"InstanceId":"18446744073709551615")"));
            expect(!text.contains(L"Port"));
            expect(opensf::serialize_json(node, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("NodeStatus":"Up")") && text.contains(LR"("HealthState":"Ok")"));
            expect(text.contains(LR"("SafetyCheck":{"Kind":"EnsureSeedNodeQuorum"})"));
            expect(text.contains(LR"("NodeUpAt":"1970-01-01T00:00:00.000Z")"));
            CheckListWireFormat(node, text);
            for (auto invalid : {LR"({"InstanceId":"18446744073709551616"})", LR"({"InstanceId":"-1"})",
                                 LR"({"NodeStatus":"future"})", LR"({"IsStopped":1})"})
            {
                expect(!opensf::deserialize_json(node, invalid).IsSuccess());
            }
        };

        "ReflectedJson/DeployedCodePreservesLegacyEntryPointTimes"_test = []
        {
            DeployedCodePackageQueryResult package;
            package.put_NodeName(L"internal");
            expect(opensf::deserialize_json(package,
                LR"({"Name":"code","Status":"Active","HostType":"ContainerHost","HostIsolationMode":"Process",)"
                LR"("RunFrequencyInterval":"42.5","HasSetupEntryPoint":false,"MainEntryPoint":{"ProcessId":"9007199254740993",)"
                LR"("Status":"Started","InstanceId":"-1","CodePackageEntryPointStatistics":{"LastExitCode":"4294967295",)"
                LR"("LastActivationTime":"116444736000000000","LastExitTime":"116444736010000000","ExitCount":2}}})")
                .IsSuccess()) << fatal;
            auto const & stats = package.get_EntryPoint().get_Statistics();
            expect(stats.LastExitTime == DateTime::FromUnixTime(0, 0));
            expect(stats.LastActivationTime == DateTime::FromUnixTime(1, 0));
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&package, bytes).IsSuccess()) << fatal;
            DeployedCodePackageQueryResult restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(restored.get_NodeName() == L"internal");
            auto text = restored.ToString();
            expect(!text.contains(L"internal") && !text.contains(L"ServiceNameInternalUseOnly"));
            expect(text.contains(LR"("RunFrequencyInterval":42,"SetupEntryPoint":{)"));
            expect(text.contains(LR"("ProcessId":"9007199254740993")") && text.contains(LR"("InstanceId":"-1")"));
            expect(opensf::serialize_json(restored, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("Status":"Active")") && text.contains(LR"("Status":"Started")"));
            expect(text.contains(LR"("HostType":"ContainerHost","HostIsolationMode":"Process")"));
            expect(text.contains(LR"("LastExitCode":4294967295,"LastActivationTime":"1970-01-01T00:00:00.000Z","LastExitTime":"1970-01-01T00:00:01.000Z")"));
            CheckListWireFormat(restored, text);
            expect(!opensf::deserialize_json(package,
                LR"({"SetupEntryPoint":{"CodePackageEntryPointStatistics":{"ExitCount":-1}}})").IsSuccess());
        };

        "ReflectedJson/DeploymentAndNetworkQueriesKeepWireNames"_test = []
        {
            auto roundTrip = [](auto result, std::wstring_view input)
            {
                expect(opensf::deserialize_json(result, input).IsSuccess()) << fatal;
                std::wstring text;
                expect(opensf::serialize_json(result, text, JsonSerializerFlags::EnumInStringFormat).IsSuccess()) << fatal;
                expect(text == input);
            };
            roundTrip(DeployedServiceManifestQueryResult{},
                LR"({"Name":"pkg","Version":"2","Status":"Active","ServicePackageActivationId":"a"})");
            roundTrip(DeployedServiceTypeQueryResult{},
                LR"({"ServiceTypeName":"type","CodePackageName":"code","ServiceManifestName":"pkg","Status":"Registered","ServicePackageActivationId":"a"})");
            roundTrip(DeployedNetworkCodePackageQueryResult{},
                LR"({"ApplicationName":"app","NetworkName":"n","CodePackageName":"code","CodePackageVersion":"1",)"
                LR"("ServiceManifestName":"pkg","ServicePackageActivationId":"a","ContainerAddress":"ip","ContainerId":"id"})");
            roundTrip(DeployedNetworkQueryResult{}, LR"({"NetworkName":"n"})");
            roundTrip(ApplicationNetworkQueryResult{}, LR"({"networkName":"n"})");
            roundTrip(NetworkApplicationQueryResult{}, LR"({"ApplicationName":"app"})");
            roundTrip(NetworkNodeQueryResult{}, LR"({"nodeName":"node0"})");
        };

        "ReflectedJson/ApplicationParametersRetainMapAndUriSemantics"_test = []
        {
            ApplicationQueryResult app;
            expect(opensf::deserialize_json(app,
                LR"({"Name":"fabric:/apps/a","TypeName":"Type","TypeVersion":"1","Status":"Ready",)"
                LR"("Parameters":{"x":"first","x":"second","n":2},"HealthState":"Ok","ApplicationDefinitionKind":"Compose"})")
                .IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(app, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"Name":"fabric:\/apps\/a","TypeName":"Type","TypeVersion":"1","Status":"Ready",)"
                           LR"("Parameters":[{"Key":"n","Value":"2.000000"},{"Key":"x","Value":"first"}],)"
                           LR"("HealthState":"Ok","ApplicationDefinitionKind":"Compose"})");
            expect(!opensf::deserialize_json(app, LR"({"Name":"bad name"})").IsSuccess());
            expect(!opensf::deserialize_json(app, LR"({"Parameters":{"x":false}})").IsSuccess());
            ApplicationTypeQueryResult type;
            expect(opensf::deserialize_json(type,
                LR"({"DefaultParameterList":[{"Value":"v","Key":"p"}],"Status":"Available","ApplicationTypeDefinitionKind":"Compose"})")
                .IsSuccess()) << fatal;
            expect(opensf::serialize_json(type, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("DefaultParameterList":[{"Key":"p","Value":"v"}],"Status":"Available","ApplicationTypeDefinitionKind":"Compose")"));
            expect(opensf::deserialize_json(type, LR"({"StatusDetails":"done"})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(type, text, gatewayFlags).IsSuccess() && text.contains(LR"("StatusDetails":"done")"));
        };

        "ReflectedJson/ServiceAndReplicaFieldsDependOnKindOnlyWhenWriting"_test = []
        {
            ServiceQueryResult service;
            expect(opensf::deserialize_json(service,
                LR"({"HasPersistedState":true,"Name":"fabric:/svc","ServiceKind":"Stateless","ServiceStatus":"Active"})")
                .IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(service, text, gatewayFlags).IsSuccess()) << fatal;
            expect(!text.contains(L"HasPersistedState") && text.contains(LR"("ServiceKind":"Stateless")"));
            expect(opensf::deserialize_json(service, LR"({"ServiceKind":"Stateful"})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(service, text, gatewayFlags).IsSuccess() && text.contains(LR"("HasPersistedState":true)"));

            ServiceReplicaQueryResult replica;
            expect(opensf::deserialize_json(replica,
                LR"({"InstanceId":"42","ReplicaRole":"Primary","ReplicaId":"9007199254740993","ServiceKind":"Stateful",)"
                LR"("ReplicaStatus":"Ready","HealthState":"Ok","LastInBuildDurationInSeconds":"-1"})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(replica, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"ServiceKind":"Stateful","ReplicaId":"9007199254740993","ReplicaRole":"Primary",)"
                           LR"("ReplicaStatus":"Ready","HealthState":"Ok","Address":"","NodeName":"","LastInBuildDurationInSeconds":"-1"})");
            expect(opensf::deserialize_json(replica, LR"({"ServiceKind":1})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(replica, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("ServiceKind":"Stateless","InstanceId":"42","ReplicaStatus":"Ready")"));
            expect(!text.contains(L"ReplicaRole") && !text.contains(L"ReplicaId"));
            expect(!opensf::deserialize_json(replica, LR"({"ReplicaRole":"invalid role"})").IsSuccess());
        };

        "ReflectedJson/DeploymentQueriesKeepNamingUriValidationAndCasing"_test = []
        {
            ComposeDeploymentStatusQueryResult compose;
            expect(opensf::deserialize_json(compose,
                LR"({"DeploymentName":"d","ApplicationName":"fabric:/a","ComposeDeploymentStatus":"Ready"})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(compose, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"DeploymentName":"d","ApplicationName":"fabric:\/a","ComposeDeploymentStatus":"Ready"})");
            expect(!opensf::deserialize_json(compose, LR"({"ApplicationName":"http://host"})").IsSuccess());
            SingleInstanceDeploymentQueryResult single;
            expect(opensf::deserialize_json(single,
                LR"({"deploymentName":"d","applicationUri":"fabric:/a","status":"Failed","statusDetails":"reason"})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(single, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"deploymentName":"d","applicationUri":"fabric:\/a","status":"Failed","statusDetails":"reason"})");
            expect(opensf::deserialize_json(single, LR"({"statusDetails":""})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(single, text).IsSuccess() && !text.contains(L"statusDetails"));
        };

        "ReflectedJson/GatewayWrappersKeepIdOrderAndPagedItems"_test = []
        {
            auto checkName = [](auto result, auto makeWrapper)
            {
                expect(opensf::deserialize_json(result, LR"({"Name":"fabric:/a/b"})").IsSuccess()) << fatal;
                auto wrapper = makeWrapper(std::move(result));
                std::wstring text;
                expect(opensf::serialize_json(wrapper, text, gatewayFlags).IsSuccess()) << fatal;
                expect(text == LR"({"Id":"a~b","Name":"fabric:\/a\/b"})");
            };
            checkName(ApplicationNameQueryResult{}, [](auto && name) { return ApplicationNameQueryResultWrapper(std::move(name), true); });
            checkName(ServiceNameQueryResult{}, [](auto && name) { return ServiceNameQueryResultWrapper(std::move(name), true); });

            ApplicationQueryResult app;
            expect(opensf::deserialize_json(app, LR"({"Name":"fabric:/a","Parameters":{"x":"v"}})").IsSuccess()) << fatal;
            ApplicationQueryResultWrapper wrappedApp(std::move(app));
            std::wstring text;
            expect(opensf::serialize_json(wrappedApp, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.ends_with(LR"("ApplicationDefinitionKind":"Invalid","Id":"a"})"));
            expect(text.contains(LR"("Parameters":[{"Key":"x","Value":"v"}])"));

            DeployedApplicationQueryResult deployed;
            expect(opensf::deserialize_json(deployed, LR"({"Name":"fabric:/a","Status":"Active"})").IsSuccess()) << fatal;
            HttpGateway::DeployedApplicationQueryResultWrapper wrappedDeployment(deployed);
            expect(opensf::serialize_json(wrappedDeployment, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"Id":"a","Name":"fabric:\/a","TypeName":"","Status":"Active")"));

            ServiceQueryResult service;
            expect(opensf::deserialize_json(service, LR"({"Name":"fabric:/a/s","ServiceKind":"Stateless"})").IsSuccess()) << fatal;
            ServiceList page;
            page.Items.emplace_back(service, true);
            expect(opensf::serialize_json(page.Items.front(), text, gatewayFlags).IsSuccess()) << fatal;
            expect(!text.contains(L"HasPersistedState") && text.ends_with(LR"("IsServiceGroup":false,"Id":"a~s"})"));
            std::wstring paged;
            expect(opensf::serialize_json(page, paged, gatewayFlags).IsSuccess()) << fatal;
            expect(paged == LR"({"ContinuationToken":"","Items":[)" + text + L"]}");
            ServiceList restored;
            expect(opensf::deserialize_json(restored, paged).IsSuccess()) << fatal;
            expect(opensf::deserialize_json(restored, LR"({"ContinuationToken":"next","Items":[]})").IsSuccess());
            expect(restored.Items.size() == 1u);
            IFabricJsonSerializable & body = restored;
            expect(opensf::serialize_json(body, paged, gatewayFlags).IsSuccess() &&
                paged == LR"({"ContinuationToken":"next","Items":[)" + text + L"]}");
        };

        "ReflectedJson/ProvisionedPackagesPreserveArrayAndVersionKeys"_test = []
        {
            InternalProvisionedApplicationTypeQueryResult result;
            constexpr auto input = LR"({"ApplicationTypeName":"T","ServiceManifestName":["S"],"CodePackageIds":["C"],"ConfigPackageIds":["F"],"DataPackageIds":[]})";
            expect(opensf::deserialize_json(result, input).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(result, text).IsSuccess() && text == input);
            ProvisionedFabricCodeVersionQueryResultItem const code(L"1");
            ProvisionedFabricConfigVersionQueryResultItem const config(L"2");
            expect(opensf::serialize_json(code, text).IsSuccess() && text == LR"({"CodeVersion":"1"})");
            expect(opensf::serialize_json(config, text).IsSuccess() && text == LR"({"ConfigVersion":"2"})");
        };

        "ReflectedJson/PartitionsSelectEpochNameAndRangeByKind"_test = []
        {
            ServicePartitionQueryResult partition;
            expect(opensf::deserialize_json(partition,
                LR"({"PrimaryEpoch":false,"CurrentConfigurationEpoch":{"ConfigurationVersion":"9007199254740993","DataLossVersion":"2"},)"
                LR"("PartitionInformation":{"LowKey":"-9223372036854775808","HighKey":"9223372036854775807","Name":"unused",)"
                LR"("ServicePartitionKind":"Int64Range","Id":"12345678-1234-1234-1234-123456789abc"},)"
                LR"("ServiceKind":"Stateful","TargetReplicaSetSize":"3.5","MinReplicaSetSize":2,"PartitionStatus":"Ready"})")
                .IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(partition, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("LowKey":"-9223372036854775808","HighKey":"9223372036854775807")"));
            expect(text.contains(LR"("TargetReplicaSetSize":3,"MinReplicaSetSize":2)"));
            expect(!text.contains(L"unused") && !text.contains(L"InstanceCount"));
            expect(text.ends_with(LR"("CurrentConfigurationEpoch":{"ConfigurationVersion":"9007199254740993","DataLossVersion":"2"}})"));
            partition.SetRenameAsPrimaryEpoch(true);
            expect(opensf::deserialize_json(partition,
                LR"({"PrimaryEpoch":{"DataLossVersion":"4"},"CurrentConfigurationEpoch":false})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(partition, text).IsSuccess()) << fatal;
            expect(!text.contains(L"CurrentConfigurationEpoch"));
            expect(text.ends_with(LR"("PrimaryEpoch":{"ConfigurationVersion":"9007199254740993","DataLossVersion":"4"}})"));
            std::vector<ServicePartitionQueryResult> page(1);
            page.front().SetRenameAsPrimaryEpoch(true);
            expect(opensf::deserialize_json(page.front(), text).IsSuccess()) << fatal;
            std::wstring list;
            expect(opensf::serialize_json(page, list).IsSuccess() && list == L"[" + text + L"]");
            expect(!opensf::deserialize_json(partition, LR"({"PrimaryEpoch":false})").IsSuccess());
            expect(opensf::deserialize_json(partition,
                LR"({"InstanceCount":"-1.8","ServiceKind":"Stateless","PartitionInformation":{"ServicePartitionKind":"Named"}})")
                .IsSuccess()) << fatal;
            expect(opensf::serialize_json(partition, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("Name":"unused"},"InstanceCount":-1)") && !text.contains(L"LowKey"));
            expect(!text.contains(L"Epoch") && !text.contains(L"ReplicaSetSize"));
            expect(!opensf::deserialize_json(partition, LR"({"InstanceCount":-2147483648.5})").IsSuccess());
        };

        "ReflectedJson/DeployedReplicaRetainsOptionalActivationAndReconfiguration"_test = []
        {
            DeployedServiceReplicaQueryResult replica;
            expect(opensf::deserialize_json(replica,
                LR"({"ServiceKind":"Stateful","ServiceName":"fabric:/svc","ReplicaId":"9007199254740993","InstanceId":"7",)"
                LR"("ReplicaRole":"Primary","ReplicaStatus":"Ready","HostProcessId":"42","ReconfigurationInformation":{)"
                LR"("PreviousConfigurationRole":"ActiveSecondary","ReconfigurationPhase":"Two","ReconfigurationType":"SwapPrimary",)"
                LR"("ReconfigurationStartTimeUtc":"116444736000000000"}})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(replica, text, gatewayFlags).IsSuccess()) << fatal;
            expect(!text.contains(L"ServicePackageActivationId") && !text.contains(L"InstanceId"));
            expect(text.contains(LR"("ReplicaId":"9007199254740993","ReplicaRole":"Primary")"));
            expect(text.contains(LR"("ReconfigurationType":"SwapPrimary","ReconfigurationStartTimeUtc":"1970-01-01T00:00:00.000Z")"));
            expect(opensf::deserialize_json(replica, LR"({"ServicePackageActivationId":"first"})").IsSuccess()) << fatal;
            auto first = replica.get_ServicePackageActivationIdSPtr();
            expect(opensf::deserialize_json(replica, LR"({"ServiceKind":"Stateless","ServicePackageActivationId":""})").IsSuccess()) << fatal;
            expect(first && *first == L"first");
            expect(opensf::serialize_json(replica, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("ServicePackageActivationId":"","HostProcessId":"42")"));
            expect(text.contains(LR"("InstanceId":"7")") && !text.contains(L"ReconfigurationInformation"));
        };

        "ReflectedJson/ReplicaDetailSelectsDeployedItemNameWithoutAliasing"_test = []
        {
            DeployedServiceReplicaDetailQueryResult detail;
            expect(opensf::deserialize_json(detail,
                LR"({"DeployedServiceReplicaInstance":{"ServiceKind":"Stateless","InstanceId":"3","ReplicaId":"5","ReplicaRole":"None","ReplicaStatus":"Ready",)"
                LR"("HostProcessId":"7"},"ServiceKind":"Stateless","InstanceId":"3"})").IsSuccess()) << fatal;
            auto original = detail.get_DeployedServiceReplicaQueryResult();
            expect(original && original->get_InstanceId() == 3) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(detail, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("DeployedServiceReplicaInstance":{"ServiceKind":"Stateless")"));
            expect(!text.contains(LR"("DeployedServiceReplica":)") && !text.contains(L"ReadStatus"));
            expect(!text.contains(L"ReplicaId") && !text.contains(L"ReconfigurationInformation"));
            expect(opensf::deserialize_json(detail,
                LR"({"ServiceKind":"Stateful","DeployedServiceReplica":{"ServiceKind":"Stateful","ReplicaId":"8","InstanceId":"6",)"
                LR"("ReplicaRole":"Primary","ReplicaStatus":"Ready","HostProcessId":"9"}})").IsSuccess()) << fatal;
            expect(detail.get_DeployedServiceReplicaQueryResult() != original && original->get_InstanceId() == 3);
            expect(opensf::serialize_json(detail, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("DeployedServiceReplica":{"ServiceKind":"Stateful")"));
            expect(!text.contains(L"DeployedServiceReplicaInstance") && !text.contains(L"InstanceId"));
        };

        "ReflectedJson/ReplicaDetailsActivateNestedStatusAndQueues"_test = []
        {
            DeployedServiceReplicaDetailQueryResult detail;
            expect(opensf::deserialize_json(detail,
                LR"({"ServiceKind":"Stateful","ReplicaId":"4","ReadStatus":"Granted","WriteStatus":"NoWriteQuorum",)"
                LR"("ReplicatorStatus":{"Kind":"Primary","ReplicationQueueStatus":{"QueueUtilizationPercentage":"30.5",)"
                LR"("QueueMemorySize":"9007199254740993","FirstSequenceNumber":"-1"},"RemoteReplicators":[{"ReplicaId":"12",)"
                LR"("LastAcknowledgementProcessedTimeUtc":"116444736000000000","RemoteReplicatorAcknowledgementStatus":{)"
                LR"("ReplicationStreamAcknowledgementDetail":{"AverageApplyDuration":"24","NotReceivedCount":"3"}}}]},)"
                LR"("ReplicaStatus":{"Kind":"KeyValueStore","DatabaseRowCountEstimate":"13","ProviderKind":"TStore",)"
                LR"("MigrationStatus":{"CurrentPhase":"Migration","State":"Processing","NextPhase":"TargetDatabaseSwap"}}})")
                .IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(detail, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("ReadStatus":"Granted","WriteStatus":"NoWriteQuorum")"));
            expect(text.contains(LR"("Kind":"Primary","ReplicationQueueStatus":{"QueueUtilizationPercentage":30,"QueueMemorySize":"9007199254740993")"));
            expect(text.contains(LR"("ReplicaId":"12","LastAcknowledgementProcessedTimeUtc":"1970-01-01T00:00:00.000Z")"));
            expect(text.contains(LR"("AverageApplyDuration":"24","NotReceivedCount":"3")"));
            expect(text.contains(LR"("Kind":"KeyValueStore","DatabaseRowCountEstimate":"13")"));
            expect(text.contains(LR"("CurrentPhase":"Migration","State":"Processing","NextPhase":"TargetDatabaseSwap")"));
            expect(!text.contains(L"DeployedServiceReplica"));
            expect(!opensf::deserialize_json(detail,
                LR"({"ReplicatorStatus":{"Kind":"Primary","ReplicationQueueStatus":{"QueueUtilizationPercentage":-1}}})").IsSuccess());
            expect(opensf::deserialize_json(detail,
                LR"({"ReplicatorStatus":{"Kind":"IdleSecondary","IsInBuild":true,"CopyQueueStatus":{"LastSequenceNumber":"19"}}})")
                .IsSuccess()) << fatal;
            expect(opensf::serialize_json(detail, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("IsInBuild":true,"CopyQueueStatus":{)") && text.contains(LR"("LastSequenceNumber":"19")"));
        };

        "ReflectedJson/ReplicaStatusLeavesMatchStandaloneAndNestedFormats"_test = []
        {
            ReplicatorQueueStatus queue;
            expect(opensf::deserialize_json(queue,
                LR"({"QueueMemorySize":"9007199254740993","LastSequenceNumber":"-1","QueueUtilizationPercentage":"42.5"})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(queue, text).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"QueueUtilizationPercentage":42,"QueueMemorySize":"9007199254740993")"));
            expect(!opensf::deserialize_json(queue, LR"({"QueueUtilizationPercentage":-1})").IsSuccess());
            RemoteReplicatorStatus remote;
            expect(opensf::deserialize_json(remote,
                LR"({"ReplicaId":"12","LastAcknowledgementProcessedTimeUtc":"116444736000000000","RemoteReplicatorAcknowledgementStatus":{)"
                LR"("ReplicationStreamAcknowledgementDetail":{"AverageApplyDuration":"24","NotReceivedCount":"3"}}})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(remote, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("ReplicaId":"12","LastAcknowledgementProcessedTimeUtc":"1970-01-01T00:00:00.000Z")"));
            expect(text.contains(LR"("AverageApplyDuration":"24","NotReceivedCount":"3")"));
            Store::MigrationQueryResult migration;
            constexpr auto input = LR"({"CurrentPhase":"Migration","State":"Processing","NextPhase":"TargetDatabaseSwap"})";
            expect(opensf::deserialize_json(migration, input).IsSuccess()) << fatal;
            expect(opensf::serialize_json(migration, text, gatewayFlags).IsSuccess() && text == input);
        };

        "ReflectedJson/ServiceTypesDeriveKindAndKeepPlacementPolicies"_test = []
        {
            ServiceTypeQueryResult result;
            expect(opensf::deserialize_json(result,
                LR"({"ServiceTypeDescription":{"Kind":{"Ignored":true},"IsStateful":true,"ServiceTypeName":"Worker",)"
                LR"("HasPersistedState":true,"UseImplicitHost":true,"Extensions":[{"Key":"k","Value":"v"}],)"
                LR"("LoadMetrics":[{"Name":"cpu","Weight":"High","DefaultLoad":7,"PrimaryDefaultLoad":"1","SecondaryDefaultLoad":"2.5"}],)"
                LR"("ServicePlacementPolicies":[{"DomainName":"fd:/rack","Type":"RequireDomain"}]},)"
                LR"("ServiceManifestVersion":"1","ServiceManifestName":"pkg","IsServiceGroup":false})").IsSuccess()) << fatal;
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&result, bytes).IsSuccess()) << fatal;
            ServiceTypeQueryResult restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"ServiceTypeDescription":{"Kind":"Stateful","IsStateful":true,"ServiceTypeName":"Worker",)"
                           LR"("PlacementConstraints":"","HasPersistedState":true,"Extensions":[{"Key":"k","Value":"v"}],)"
                           LR"("LoadMetrics":[{"Name":"cpu","Weight":"High","PrimaryDefaultLoad":7,"SecondaryDefaultLoad":2,"DefaultLoad":7}],)"
                           LR"("ServicePlacementPolicies":[{"DomainName":"fd:\/rack","Type":"RequireDomain"}]},)"
                           LR"("ServiceManifestVersion":"1","ServiceManifestName":"pkg","IsServiceGroup":false})");
            std::vector<ServiceTypeQueryResult> list;
            expect(opensf::deserialize_json(list, L"[" + text + L"]").IsSuccess()) << fatal;
            std::wstring paged;
            expect(opensf::serialize_json(list, paged, gatewayFlags).IsSuccess() && paged == L"[" + text + L"]");
            expect(opensf::deserialize_json(restored, LR"({"ServiceTypeDescription":{"Kind":"Stateful","IsStateful":false}})").IsSuccess());
            expect(opensf::serialize_json(restored, text).IsSuccess()) << fatal;
            expect(text.contains(LR"("Kind":"Stateless","IsStateful":false)") && text.contains(LR"("UseImplicitHost":true)"));
            expect(!text.contains(L"HasPersistedState"));
            expect(!opensf::deserialize_json(restored, LR"({"ServiceTypeDescription":{"ServicePlacementPolicies":[{"Type":"future"}]}})").IsSuccess());
        };

        "ReflectedJson/LoadAliasesHaveDeclarationOrderPrecedence"_test = []
        {
            auto check = [](auto metric)
            {
                std::wstring text;
                for (auto input : {LR"({"DefaultLoad":"5.75","PrimaryDefaultLoad":2})", LR"({"PrimaryDefaultLoad":2,"DefaultLoad":5})",
                                   LR"({"DefaultLoad":null,"PrimaryDefaultLoad":5})"})
                {
                    expect(opensf::deserialize_json(metric, input).IsSuccess()) << fatal;
                    expect(opensf::serialize_json(metric, text).IsSuccess()) << fatal;
                    expect(text.contains(LR"("PrimaryDefaultLoad":5,"SecondaryDefaultLoad":0,"DefaultLoad":5)"));
                }
                expect(!opensf::deserialize_json(metric, LR"({"DefaultLoad":1,"PrimaryDefaultLoad":-1})").IsSuccess());
                expect(!opensf::deserialize_json(metric, LR"({"DefaultLoad":4294967296})").IsSuccess());
            };
            check(ServiceModel::ServiceLoadMetricDescription{});
            check(Reliability::ServiceLoadMetricDescription{});
        };

        "ReflectedJson/GroupTypesKeepIndependentMetricAliases"_test = []
        {
            ServiceGroupTypeDescription group;
            expect(opensf::deserialize_json(group,
                LR"({"ServiceTypeDescription":{"ServiceTypeName":"group"},"ServiceGroupTypeMemberDescription":[)"
                LR"({"ServiceTypeName":"member","LoadMetrics":[{"DefaultLoad":9,"PrimaryDefaultLoad":7},{"PrimaryDefaultLoad":2}]}],)"
                LR"("UseImplicitFactory":true})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(group, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("Kind":"Stateless","IsStateful":false)") && text.ends_with(LR"("UseImplicitFactory":true})"));
            expect(text.contains(LR"("DefaultLoad":9},{"Name":"","Weight":"Low","PrimaryDefaultLoad":2)"));
            ServiceGroupMemberTypeQueryResult result;
            expect(opensf::deserialize_json(result, text).IsSuccess()) << fatal;
            expect(opensf::serialize_json(result, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"ServiceGroupTypeMemberDescription":[{"ServiceTypeName":"member")"));
            expect(text.ends_with(LR"("ServiceManifestVersion":"","ServiceManifestName":""})"));
            Reliability::ServiceCorrelationDescription correlation;
            expect(opensf::deserialize_json(correlation, LR"({"ServiceName":"fabric:/a","Scheme":"AlignedAffinity"})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(correlation, text, gatewayFlags).IsSuccess() &&
                text == LR"({"ServiceName":"fabric:\/a","Scheme":"AlignedAffinity"})");
        };

        "ReflectedJson/PartitionDescriptionsSelectFieldsAndKeepManifestStrings"_test = []
        {
            PartitionDescription numeric;
            ServicePartitionDescription manifest;
            constexpr auto input = LR"({"Names":["p"],"Count":"2","LowKey":"-1","HighKey":"9007199254740993","PartitionScheme":"UniformInt64Range"})";
            expect(opensf::deserialize_json(numeric, input).IsSuccess()) << fatal;
            expect(opensf::deserialize_json(manifest, input).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(numeric, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"PartitionScheme":"UniformInt64Range","Count":2,"LowKey":"-1","HighKey":"9007199254740993"})");
            expect(opensf::serialize_json(manifest, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"PartitionScheme":"UniformInt64Range","Count":"2","LowKey":"-1","HighKey":"9007199254740993"})");
            expect(opensf::deserialize_json(numeric, LR"({"PartitionScheme":"Named","Names":["q"]})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(numeric, text, gatewayFlags).IsSuccess() &&
                text == LR"({"PartitionScheme":"Named","Count":2,"Names":["p","q"]})");
            expect(opensf::deserialize_json(manifest, LR"({"PartitionScheme":"Singleton"})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(manifest, text, gatewayFlags).IsSuccess() && text == LR"({"PartitionScheme":"Singleton"})");
        };

        "ReflectedJson/GroupMembersKeepInitializationBytesAndMetricShapes"_test = []
        {
            ServiceGroupMemberQueryResult group;
            expect(opensf::deserialize_json(group,
                LR"({"Name":"fabric:/g","ServiceGroupMemberDescription":[{"ServiceKind":"Stateless","ServiceTypeName":"Web",)"
                LR"("ServiceName":"fabric:/g#web","InitializationData":[0,"255",256,-1,"3.9"],"ServiceLoadMetrics":[)"
                LR"({"Name":"cpu","Weight":"Low","PrimaryDefaultLoad":1,"SecondaryDefaultLoad":2}]}]})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(group, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"Name":"fabric:\/g","ServiceGroupMemberDescription":[{"ServiceKind":"Stateless","ServiceTypeName":"Web",)"
                           LR"("ServiceName":"fabric:\/g#web","InitializationData":[0,255,0,255,3],"ServiceLoadMetrics":[)"
                           LR"({"Name":"cpu","Weight":"Low","PrimaryDefaultLoad":1,"SecondaryDefaultLoad":2}]}]})");
            ServiceGroupMemberDescriptionAdaptor member;
            expect(opensf::deserialize_json(member, LR"({"InitializationData":[1,2]})").IsSuccess());
            expect(opensf::deserialize_json(member, LR"({"InitializationData":["3"],"ServiceLoadMetrics":[{"Weight":"High","DefaultLoad":9}]})").IsSuccess());
            expect(opensf::serialize_json(member, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("InitializationData":[1,2,3])") && text.contains(LR"("DefaultLoad":9)"));
            expect(!opensf::deserialize_json(member, LR"({"InitializationData":[2147483648]})").IsSuccess());
            expect(!opensf::deserialize_json(member, LR"({"InitializationData":[null]})").IsSuccess());
        };

        "ReflectedJson/TemplateServicesRetainActivationAndDnsFields"_test = []
        {
            constexpr auto input = LR"({"ApplicationName":"fabric:/a","ServiceName":"fabric:/a/s","ServiceTypeName":"Web",)"
                                   LR"("InitializationData":[1,"2"],"ServicePackageActivationMode":"ExclusiveProcess","ServiceDnsName":"web"})";
            ServiceFromTemplateDescription service;
            ServiceGroupFromTemplateDescription group;
            expect(opensf::deserialize_json(service, input).IsSuccess()) << fatal;
            expect(opensf::deserialize_json(group, input).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(service, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.ends_with(LR"("InitializationData":[1,2],"ServicePackageActivationMode":"ExclusiveProcess","ServiceDnsName":"web"})"));
            expect(opensf::serialize_json(group, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.ends_with(LR"("InitializationData":[1,2],"ServicePackageActivationMode":"ExclusiveProcess"})"));
            expect(!opensf::deserialize_json(group, LR"({"ApplicationName":"http://host"})").IsSuccess());
        };

        "ReflectedJson/ServiceCreationGatesFailoverDurationsByNumericFlags"_test = []
        {
            PartitionedServiceDescWrapper service;
            expect(opensf::deserialize_json(service,
                LR"({"ReplicaRestartWaitDurationSeconds":"8.9","QuorumLossWaitDurationSeconds":9,"StandByReplicaKeepDurationSeconds":10,)"
                LR"("Flags":"5.5","ServiceKind":"Stateful","HasPersistedState":true,"TargetReplicaSetSize":3,"MinReplicaSetSize":2,)"
                LR"("InstanceCount":-1,"PartitionDescription":{"PartitionScheme":"Singleton"},"DefaultMoveCost":"High",)"
                LR"("ServicePackageActivationMode":"ExclusiveProcess","ServiceDnsName":"web"})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(service, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("Flags":5,"ReplicaRestartWaitDurationSeconds":8,"StandByReplicaKeepDurationSeconds":10)"));
            expect(!text.contains(L"InstanceCount") && !text.contains(L"QuorumLossWaitDurationSeconds"));
            expect(text.contains(LR"("DefaultMoveCost":"High","IsDefaultMoveCostSpecified":false,"ServicePackageActivationMode":"ExclusiveProcess")"));
            expect(opensf::deserialize_json(service, LR"({"Flags":2,"HasPersistedState":false})").IsSuccess());
            expect(opensf::serialize_json(service, text).IsSuccess() && !text.contains(L"DurationSeconds"));
            expect(opensf::deserialize_json(service, LR"({"HasPersistedState":true})").IsSuccess());
            expect(opensf::serialize_json(service, text).IsSuccess() && text.contains(LR"("Flags":2,"QuorumLossWaitDurationSeconds":9)"));
            expect(opensf::deserialize_json(service, LR"({"ServiceKind":"Stateless"})").IsSuccess());
            expect(opensf::serialize_json(service, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("InstanceCount":-1)") && !text.contains(L"Flags") && !text.contains(L"ReplicaSetSize"));
            expect(!opensf::deserialize_json(service, LR"({"Flags":"FABRIC_STATEFUL_SERVICE_SETTINGS_NONE"})").IsSuccess());
            expect(!opensf::deserialize_json(service, LR"({"QuorumLossWaitDurationSeconds":-1})").IsSuccess());
        };

        "ReflectedJson/ServiceGroupsAppendMembersAfterScalingPolicies"_test = []
        {
            ServiceGroupDescriptionAdaptor group;
            expect(opensf::deserialize_json(group,
                LR"({"ServiceKind":"Stateless","ServiceName":"fabric:/group","InitializationData":["1",2],)"
                LR"("ServiceGroupMemberDescription":[{"ServiceName":"member","ServiceTypeName":"Web","InitializationData":[255]}],)"
                LR"("ScalingPolicies":[{"ScalingTrigger":{"Kind":"AveragePartitionLoad","MetricName":"cpu","LowerLoadThreshold":0.5,)"
                LR"("UpperLoadThreshold":1.5,"ScaleIntervalInSeconds":60},"ScalingMechanism":{"Kind":"PartitionInstanceCount",)"
                LR"("MinInstanceCount":1,"MaxInstanceCount":5,"ScaleIncrement":2}}]})").IsSuccess()) << fatal;
            expect(group.get_ScalingPolicies().size() == 1u && group.get_ScalingPolicies()[0].IsPartitionScaled());
            std::wstring text;
            expect(opensf::serialize_json(group, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("ScalingTrigger":{"Kind":"AveragePartitionLoad","MetricName":"cpu","LowerLoadThreshold":0.5)"));
            expect(text.ends_with(LR"("ScaleIncrement":2}}],"ServiceGroupMemberDescription":[{"ServiceName":"member","ServiceTypeName":"Web","InitializationData":[255],"ServiceLoadMetrics":[]}]})"));
            expect(opensf::serialize_json(group, text).IsSuccess() && text.contains(LR"("ScalingMechanism":{"Kind":1)"));
            Reliability::ServiceScalingPolicyDescription policy;
            expect(opensf::deserialize_json(policy, LR"({"ScalingTrigger":null,"ScalingMechanism":null})").IsSuccess());
            expect(opensf::serialize_json(policy, text).IsSuccess() && text == L"{}");
            expect(!opensf::deserialize_json(policy, LR"({"ScalingTrigger":{"Kind":"Invalid"}})").IsSuccess());
            expect(!opensf::deserialize_json(policy, LR"({"ScalingMechanism":{"Kind":99}})").IsSuccess());
        };

        "ReflectedJson/ServiceUpdatesKeepCountPrecedenceAndDurationUnits"_test = []
        {
            Naming::ServiceUpdateDescription update;
            expect(opensf::deserialize_json(update,
                LR"({"TargetReplicaSetSize":"7.9","InstanceCount":3,"MinReplicaSetSize":2,"Flags":"5","ServiceKind":"Stateful",)"
                LR"("ReplicaRestartWaitDurationInMilliseconds":"1500","QuorumLossWaitDurationInMilliseconds":"PT2S",)"
                LR"("StandByReplicaKeepDurationInMilliseconds":"-1000","InitializationData":[1],"DefaultMoveCost":"High",)"
                LR"("RepartitionDescription":{"Kind":"Named","NamesToAdd":["a"],"NamesToRemove":["b"]},)"
                LR"("ScalingPolicies":[{"ScalingTrigger":{"Kind":"AverageServiceLoad","MetricName":"cpu","LowerLoadThreshold":1,)"
                LR"("UpperLoadThreshold":2,"ScaleIntervalInSeconds":30,"UseOnlyPrimaryLoad":true},"ScalingMechanism":{)"
                LR"("Kind":"AddRemoveIncrementalNamedPartition","MinPartitionCount":1,"MaxPartitionCount":4,"ScaleIncrement":1}}]})")
                .IsSuccess()) << fatal;
            expect(update.get_TargetReplicaSetSize() == 7);
            expect(update.get_ScalingPolicyWrapper().size() == 1u && update.get_ScalingPolicyWrapper()[0].IsServiceScaled());
            std::wstring text;
            expect(opensf::serialize_json(update, text).IsSuccess()) << fatal;
            expect(text.contains(LR"("TargetReplicaSetSize":7,"MinReplicaSetSize":2,"ReplicaRestartWaitDurationInMilliseconds":"1500",)"
                                 LR"("QuorumLossWaitDurationInMilliseconds":"2000","StandByReplicaKeepDurationInMilliseconds":"-1000")"));
            expect(!text.contains(L"InitializationData") && !text.contains(L"DefaultMoveCost"));
            expect(opensf::deserialize_json(update, LR"({"ReplicaRestartWaitDurationInMilliseconds":""})").IsSuccess());
            expect(opensf::serialize_json(update, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("ReplicaRestartWaitDurationInMilliseconds":"PT0H0M1.5S")"));
            expect(text.contains(LR"("RepartitionDescription":{"Kind":3,"NamesToAdd":["a"],"NamesToRemove":["b"]})"));
            expect(text.contains(LR"("UseOnlyPrimaryLoad":true},"ScalingMechanism":{"Kind":"AddRemoveIncrementalNamedPartition")"));
            std::vector<Naming::ServiceUpdateDescription> list;
            expect(opensf::deserialize_json(list, L"[" + text + L"]").IsSuccess()) << fatal;
            std::wstring nested;
            expect(opensf::serialize_json(list, nested, gatewayFlags).IsSuccess() && nested == L"[" + text + L"]");
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&update, bytes).IsSuccess()) << fatal;
            Naming::ServiceUpdateDescription restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(opensf::serialize_json(restored, nested, gatewayFlags).IsSuccess() && nested == text);
            expect(opensf::deserialize_json(update, LR"({"ServiceKind":"Stateless","InstanceCount":-1,"TargetReplicaSetSize":null})").IsSuccess());
            expect(opensf::serialize_json(update, text).IsSuccess() && text.contains(LR"("InstanceCount":-1)"));
            expect(!text.contains(L"ReplicaSetSize") && !text.contains(L"DurationInMilliseconds"));
            expect(!opensf::deserialize_json(update, LR"({"QuorumLossWaitDurationInMilliseconds":"bad"})").IsSuccess());
            expect(!opensf::deserialize_json(update, LR"({"TargetReplicaSetSize":2,"InstanceCount":2147483648})").IsSuccess());
        };

        "ReflectedJson/ResolvedServicePreservesVersionTokenAndEndpointRoles"_test = []
        {
            constexpr auto token = LR"({"PartitionId":"12345678-1234-1234-1234-123456789abc","FMVersion":"9007199254740993",)"
                                   LR"("StoreVersion":"-1","GenerationNumber":{"Generation":"42","NodeId":{"Id":"a"}}})";
            Naming::ResolvedServicePartitionMetadata metadata;
            expect(opensf::deserialize_json(metadata, token).IsSuccess()) << fatal;
            std::wstring version;
            expect(opensf::serialize_json(metadata, version).IsSuccess() && version == token);
            Naming::ResolvedServicePartitionWrapper result;
            expect(opensf::deserialize_json(result,
                LR"({"Name":"fabric:/a","PartitionInformation":{"ServicePartitionKind":"Named","Name":"p"},)"
                LR"("Endpoints":[{"Kind":"StatefulPrimary","Address":"tcp://primary"},{"Kind":"StatefulSecondary","Address":"secondary"}]})")
                .IsSuccess()) << fatal;
            result.get_Version() = version;
            std::wstring text;
            expect(opensf::serialize_json(result, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("Endpoints":[{"Kind":"StatefulPrimary","Address":"tcp:\/\/primary"},{"Kind":"StatefulSecondary","Address":"secondary"}],"Version":"{\")"));
            Naming::ResolvedServicePartitionWrapper restored;
            expect(opensf::deserialize_json(restored, text).IsSuccess() && restored.get_Version() == token);
        };
    };
}
