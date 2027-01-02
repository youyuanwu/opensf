#include "Common/ScopedHeap.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.fabrictypes;
import opensf.servicemodel.health;
import opensf.servicemodel.manifest;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    struct HealthPolicyEnvelope : Common::IFabricJsonSerializable
    {
        ServiceModel::ClusterHealthPolicy Policy;
        ServiceModel::ApplicationHealthPolicyMap Applications;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(L"Policy", Policy);
            fields.Field(L"Applications", Applications);
        }
    };

    boost::ut::suite<"HealthAdapters"> const tests = []
    {
        using namespace boost::ut;
        using namespace Common;
        using namespace ServiceModel;

        constexpr auto gatewayFlags = static_cast<JsonSerializerFlags>(
            JsonSerializerFlags::EnumInStringFormat | JsonSerializerFlags::DateTimeInIsoFormat);

        "HealthAdapters/ClusterResultKeepsEventAndEvaluationFormats"_test = []
        {
            ClusterHealth result;
            expect(ClusterHealth::FromString(
                LR"({"HealthEvents":[{"SourceId":"source","Property":"property","HealthState":"Warning",)"
                LR"("TimeToLiveInMilliSeconds":"1500","Description":"slow","SequenceNumber":"9007199254740993",)"
                LR"("RemoveWhenExpired":true,"SourceUtcTimestamp":"116444736000000000","LastModifiedUtcTimestamp":"116444736010000000",)"
                LR"("IsExpired":false,"LastOkTransitionAt":"116444736020000000","LastWarningTransitionAt":"116444736030000000",)"
                LR"("LastErrorTransitionAt":"116444736040000000"}],"AggregatedHealthState":"Error","UnhealthyEvaluations":[)"
                LR"({"HealthEvaluation":{"Kind":"Node","NodeName":"n","AggregatedHealthState":"Error","UnhealthyEvaluations":[)"
                LR"({"HealthEvaluation":{"Kind":"Event","UnhealthyEvent":{"SourceId":"nested","HealthState":"Warning",)"
                LR"("TimeToLiveInMilliSeconds":"2000"},"ConsiderWarningAsError":true}}]}}],)"
                LR"("NodeHealthStates":[{"Name":"n","Id":{"Id":"a"},"AggregatedHealthState":"Error"}],)"
                LR"("ApplicationHealthStates":[{"Name":"app","AggregatedHealthState":"Ok"}]})", result).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(result, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"HealthEvents":[{"SourceId":"source","Property":"property","HealthState":"Warning","TimeToLiveInMilliSeconds":"PT0H0M1.5S")"));
            expect(text.contains(LR"("SequenceNumber":"9007199254740993","RemoveWhenExpired":true,"SourceUtcTimestamp":"1970-01-01T00:00:00.000Z")"));
            expect(text.contains(LR"("LastErrorTransitionAt":"1970-01-01T00:00:04.000Z")"));
            expect(text.contains(LR"("NodeName":"n","UnhealthyEvaluations":[{"HealthEvaluation":{"Kind":"Event")"));
            expect(text.contains(LR"("UnhealthyEvent":{"SourceId":"nested")") && text.contains(LR"("ConsiderWarningAsError":true)"));
            expect(!text.contains(L"HealthStatistics"));
            expect(text.ends_with(LR"("NodeHealthStates":[{"Name":"n","Id":{"Id":"a"},"AggregatedHealthState":"Error"}],"ApplicationHealthStates":[{"Name":"app","AggregatedHealthState":"Ok"}]})"));
            auto numeric = result.ToString();
            expect(numeric.contains(LR"("TimeToLiveInMilliSeconds":"1500")") && numeric.contains(LR"("SourceUtcTimestamp":"116444736000000000")"));
            ClusterHealth restored;
            expect(ClusterHealth::FromString(numeric, restored).IsSuccess() && restored.ToString() == numeric);
            expect(!ClusterHealth::FromString(LR"({"UnhealthyEvaluations":[{"HealthEvaluation":{"Kind":"future"}}]})", restored).IsSuccess());
        };

        "HealthAdapters/StatisticsReplaceRatherThanAppendAndRoundTripBinary"_test = []
        {
            ApplicationHealth result;
            expect(opensf::deserialize_json(result,
                LR"({"Name":"app","HealthStatistics":{"HealthStateCountList":[{"EntityKind":"Service",)"
                LR"("HealthStateCount":{"OkCount":"3.8","WarningCount":2,"ErrorCount":1}}]},)"
                LR"("ServiceHealthStates":[{"ServiceName":"svc","AggregatedHealthState":"Ok"}],)"
                LR"("DeployedApplicationHealthStates":[{"ApplicationName":"app","NodeName":"n","AggregatedHealthState":"Warning"}]})")
                .IsSuccess()) << fatal;
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&result, bytes).IsSuccess()) << fatal;
            ApplicationHealth restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("HealthStatistics":{"HealthStateCountList":[{"EntityKind":"Service","HealthStateCount":{"OkCount":3,"ErrorCount":1,"WarningCount":2}}]},"Name":"app")"));
            expect(text.contains(LR"("ServiceHealthStates":[{"ServiceName":"svc","AggregatedHealthState":"Ok"}])"));
            expect(text.contains(LR"("DeployedApplicationHealthStates":[{"ApplicationName":"app","NodeName":"n","AggregatedHealthState":"Warning"}])"));
            expect(opensf::deserialize_json(restored, LR"({"HealthStatistics":null})").IsSuccess());
            expect(restored.get_HealthStats() && restored.get_HealthStats()->get_HealthCounts().size() == 1u);
            expect(opensf::deserialize_json(restored, LR"({"HealthStatistics":{"HealthStateCountList":[]}})").IsSuccess());
            expect(restored.get_HealthStats() && restored.get_HealthStats()->get_HealthCounts().empty());
            expect(!opensf::deserialize_json(restored,
                LR"({"HealthStatistics":{"HealthStateCountList":[{"HealthStateCount":{"ErrorCount":-1}}]}})").IsSuccess());
        };

        "HealthAdapters/EntityResultsRetainDistinctNamesAndReplicaAliases"_test = []
        {
            ReplicaHealth replica;
            expect(opensf::deserialize_json(replica,
                LR"({"InstanceId":"9007199254740993","ReplicaId":"7","ServiceKind":"Stateless","HealthStatistics":false})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(replica, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("InstanceId":"9007199254740993","HealthEvents":[])") && !text.contains(L"ReplicaId"));
            expect(opensf::deserialize_json(replica, LR"({"ServiceKind":"Stateful","InstanceId":null})").IsSuccess());
            expect(opensf::serialize_json(replica, text).IsSuccess() && text.contains(LR"("ReplicaId":"9007199254740993")"));
            expect(!opensf::deserialize_json(replica, LR"({"InstanceId":"9223372036854775808"})").IsSuccess());

            auto roundTrip = [](auto result, std::wstring_view input)
            {
                expect(opensf::deserialize_json(result, input).IsSuccess()) << fatal;
                std::wstring output;
                expect(opensf::serialize_json(result, output, gatewayFlags).IsSuccess()) << fatal;
                expect(output == input);
            };
            roundTrip(NodeHealth{}, LR"({"HealthEvents":[],"AggregatedHealthState":"Ok","UnhealthyEvaluations":[],"Name":"n"})");
            roundTrip(ServiceHealth{},
                LR"({"HealthEvents":[],"AggregatedHealthState":"Ok","UnhealthyEvaluations":[],"Name":"svc",)"
                LR"("PartitionHealthStates":[{"PartitionId":"12345678-1234-1234-1234-123456789abc","AggregatedHealthState":"Ok"}]})");
            roundTrip(PartitionHealth{},
                LR"({"HealthEvents":[],"AggregatedHealthState":"Ok","UnhealthyEvaluations":[],"PartitionId":"12345678-1234-1234-1234-123456789abc",)"
                LR"("ReplicaHealthStates":[{"ServiceKind":"Stateless","PartitionId":"12345678-1234-1234-1234-123456789abc","ReplicaId":"7","AggregatedHealthState":"Ok"}]})");
            roundTrip(DeployedApplicationHealth{},
                LR"({"HealthEvents":[],"AggregatedHealthState":"Ok","UnhealthyEvaluations":[],"Name":"app","NodeName":"n",)"
                LR"("DeployedServicePackageHealthStates":[{"ApplicationName":"app","ServiceManifestName":"pkg","NodeName":"n","AggregatedHealthState":"Ok","ServicePackageActivationId":"id"}]})");
            roundTrip(DeployedServicePackageHealth{},
                LR"({"ApplicationName":"app","ServiceManifestName":"pkg","NodeName":"n","ServicePackageActivationId":"id",)"
                LR"("HealthEvents":[],"AggregatedHealthState":"Ok","UnhealthyEvaluations":[]})");
        };

        "HealthAdapters/ClusterChunksPreserveTotalsAndBothChildTrees"_test = []
        {
            constexpr auto input =
                LR"({"HealthState":"Warning","NodeHealthStateChunks":{"TotalCount":5,"Items":[{"NodeName":"n","HealthState":"Ok"}]},)"
                LR"("ApplicationHealthStateChunks":{"TotalCount":1,"Items":[{"ApplicationName":"app","ApplicationTypeName":"type","HealthState":"Warning",)"
                LR"("ServiceHealthStateChunks":{"TotalCount":1,"Items":[{"ServiceName":"svc","HealthState":"Warning","PartitionHealthStateChunks":{)"
                LR"("TotalCount":1,"Items":[{"PartitionId":"12345678-1234-1234-1234-123456789abc","HealthState":"Warning","ReplicaHealthStateChunks":{)"
                LR"("TotalCount":3,"Items":[{"ReplicaOrInstanceId":"9007199254740993","HealthState":"Warning"}]}}]}}]},)"
                LR"("DeployedApplicationHealthStateChunks":{"TotalCount":1,"Items":[{"NodeName":"n","HealthState":"Ok",)"
                LR"("DeployedServicePackageHealthStateChunks":{"TotalCount":1,"Items":[{"ServiceManifestName":"pkg","HealthState":"Ok","ServicePackageActivationId":"id"}]}}]}}]}})";
            ClusterHealthChunk chunk;
            expect(opensf::deserialize_json(chunk, input).IsSuccess()) << fatal;
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&chunk, bytes).IsSuccess()) << fatal;
            ClusterHealthChunk restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text, gatewayFlags).IsSuccess() && text == input);
            expect(opensf::deserialize_json(restored,
                LR"({"NodeHealthStateChunks":{"TotalCount":"6.5","Items":[{"NodeName":"second","HealthState":2}]}})").IsSuccess());
            expect(restored.get_NodeHealthStateChunks().get_TotalCount() == 6u && restored.get_NodeHealthStateChunks().get_Count() == 2u);
            expect(!opensf::deserialize_json(restored, LR"({"NodeHealthStateChunks":{"TotalCount":4294967296}})").IsSuccess());
            expect(!opensf::deserialize_json(restored, LR"({"ApplicationHealthStateChunks":{"Items":[false]}})").IsSuccess());
        };

        "HealthAdapters/ReportTimeToLiveBounds"_test = []
        {
            auto report = [](TimeSpan ttl)
            {
                return HealthInformation(L"source", L"property", ttl, FABRIC_HEALTH_STATE::FABRIC_HEALTH_STATE_OK,
                    L"description", 42, DateTime::Zero, true);
            };

            ScopedHeap heap;
            FABRIC_HEALTH_INFORMATION output{};
            expect(report(TimeSpan::MaxValue).ToCommonPublicApi(heap, output).IsSuccess()) << fatal;
            expect(output.TimeToLiveSeconds == 0u);
            HealthInformation restored;
            expect(restored.FromCommonPublicApi(output).IsSuccess()) << fatal;
            expect(restored.TimeToLive == TimeSpan::MaxValue);
            expect(restored.RemoveWhenExpired);

            expect(report(TimeSpan::FromSeconds(4294967295)).ToCommonPublicApi(heap, output).IsSuccess()) << fatal;
            expect(output.TimeToLiveSeconds == 0xffffffffu);
            for (auto seconds : {-1LL, 4294967296LL})
            {
                auto error = report(TimeSpan::FromSeconds(seconds)).ToCommonPublicApi(heap, output);
                expect(static_cast<unsigned>(error.ToHResult()) == 0x80070216u);
            }
        };

        "HealthAdapters/JsonPreservesSdkEnumNameAndSequenceNumber"_test = []
        {
            constexpr auto flags = JsonSerializerFlags::EnumInStringFormat;
            constexpr auto sequence = 9007199254740993LL;
            HealthInformation report(L"source", L"property", TimeSpan::FromSeconds(60),
                FABRIC_HEALTH_STATE_WARNING, L"description", sequence, DateTime::Zero, false);
            std::wstring json;
            expect(opensf::serialize_json(report, json, flags).IsSuccess()) << fatal;
            expect(json.find(L"\"HealthState\":\"Warning\"") != std::wstring::npos);
            expect(json.find(L"\"SequenceNumber\":\"9007199254740993\"") != std::wstring::npos);

            HealthInformation restored;
            expect(opensf::deserialize_json(restored, json, flags).IsSuccess()) << fatal;
            expect(restored.State == FABRIC_HEALTH_STATE_WARNING);
            expect(restored.SequenceNumber == sequence);
        };

        "HealthAdapters/QueryMasksKeepTheirUnsignedJsonContract"_test = []
        {
            auto check = []<class Filter>()
            {
                Filter filter(0xffffffffu);
                expect(filter.ToString() == LR"({"HealthStateFilter":4294967295})");
                expect(Filter::FromString(LR"({"HealthStateFilter":"12","Extra":[1]})", filter).IsSuccess());
                expect(filter.HealthStateFilter == 12u);
                expect(Filter::FromString(LR"({"HealthStateFilter":null})", filter).IsSuccess());
                expect(filter.HealthStateFilter == 12u);
                expect(Filter::FromString(LR"({"HealthStateFilter":0})", filter).IsSuccess());
                expect(filter.HealthStateFilter == 0u);
            };
            check.operator()<HealthEventsFilter>();
            check.operator()<ApplicationHealthStatesFilter>();
            check.operator()<DeployedApplicationHealthStatesFilter>();
            check.operator()<DeployedServicePackageHealthStatesFilter>();
            check.operator()<NodeHealthStatesFilter>();
            check.operator()<PartitionHealthStatesFilter>();
            check.operator()<ReplicaHealthStatesFilter>();
            check.operator()<ServiceHealthStatesFilter>();
        };

        "HealthAdapters/MaskParsingChecksRangeBeforeNarrowing"_test = []
        {
            HealthEventsFilter filter;
            for (auto text : {LR"({"HealthStateFilter":-1})", LR"({"HealthStateFilter":4294967296})",
                     LR"({"HealthStateFilter":"bad"})", LR"({"HealthStateFilter":true})"})
            {
                expect(HealthEventsFilter::FromString(text, filter).IsError(ErrorCodeValue::SerializationError));
            }
            expect(HealthEventsFilter::FromString(LR"({"HealthStateFilter":3.75})", filter).IsSuccess());
            expect(filter.HealthStateFilter == 3u);
            expect(HealthEventsFilter::FromString(LR"({"HealthStateFilter":""})", filter).IsSuccess());
            expect(filter.HealthStateFilter == 0u);
        };

        "HealthAdapters/QueryStatisticsKeepExplicitBooleans"_test = []
        {
            auto check = []<class Filter>()
            {
                Filter filter(true);
                expect(filter.ToString() == LR"({"ExcludeHealthStatistics":true})");
                expect(Filter::FromString(LR"({"Extra":1})", filter).IsSuccess());
                expect(filter.ExcludeHealthStatistics);
                expect(Filter::FromString(LR"({"ExcludeHealthStatistics":false})", filter).IsSuccess());
                expect(!filter.ExcludeHealthStatistics);
                expect(Filter::FromString(LR"({"ExcludeHealthStatistics":1})", filter).IsError(ErrorCodeValue::SerializationError));
            };
            check.operator()<ApplicationHealthStatisticsFilter>();
            check.operator()<DeployedApplicationHealthStatisticsFilter>();
            check.operator()<PartitionHealthStatisticsFilter>();
            check.operator()<ServiceHealthStatisticsFilter>();

            ClusterHealthStatisticsFilter cluster(false, true);
            expect(cluster.ToString() ==
                LR"({"ExcludeHealthStatistics":false,"IncludeSystemApplicationHealthStatistics":true})");
            expect(ClusterHealthStatisticsFilter::FromString(
                LR"({"ExcludeHealthStatistics":true,"IncludeSystemApplicationHealthStatistics":null})", cluster).IsSuccess());
            expect(cluster.ExcludeHealthStatistics && cluster.IncludeSystemApplicationHealthStatistics);
            expect(ClusterHealthStatisticsFilter::FromString(
                LR"({"IncludeSystemApplicationHealthStatistics":false})", cluster).IsSuccess());
            expect(cluster.ExcludeHealthStatistics && !cluster.IncludeSystemApplicationHealthStatistics);
        };

        "HealthAdapters/ChunkFilterPreservesGuidAndQuotedReplicaIds"_test = []
        {
            constexpr auto input = LR"({"HealthStateFilter":"7","PartitionIdFilter":"12345678-1234-1234-1234-123456789abc","ReplicaFilters":[{"HealthStateFilter":3,"ReplicaOrInstanceIdFilter":"9007199254740993"}]})";
            PartitionHealthStateFilter partition;
            expect(PartitionHealthStateFilter::FromJsonString(input, partition).IsSuccess()) << fatal;
            expect(partition.ReplicaFilters.size() == 1u) << fatal;
            expect(partition.ReplicaFilters.front().ReplicaOrInstanceIdFilter == 9007199254740993LL);
            auto text = partition.ToJsonString();
            expect(text.contains(LR"("HealthStateFilter":7)"));
            expect(text.contains(LR"("ReplicaOrInstanceIdFilter":"9007199254740993")"));
            PartitionHealthStateFilter restored;
            expect(PartitionHealthStateFilter::FromJsonString(text, restored).IsSuccess()) << fatal;
            expect(restored.PartitionIdFilter == partition.PartitionIdFilter);
            expect(!PartitionHealthStateFilter::FromJsonString(LR"({"ReplicaFilters":[false]})", restored).IsSuccess());
        };

        "HealthAdapters/ChunkFilterCompatibility"_test = []
        {
            ReplicaHealthStateFilter replica;
            expect(ReplicaHealthStateFilter::FromJsonString(
                LR"({"HealthStateFilter":"4294967295","ReplicaOrInstanceIdFilter":"-9223372036854775808"})", replica).IsSuccess()) << fatal;
            expect(ReplicaHealthStateFilter::FromJsonString(
                LR"({"HealthStateFilter":null,"ReplicaOrInstanceIdFilter":null})", replica).IsSuccess());
            expect(replica.ToJsonString() == LR"({"HealthStateFilter":4294967295,"ReplicaOrInstanceIdFilter":"-9223372036854775808"})");
            for (auto text : {LR"({"HealthStateFilter":4294967296})", LR"({"HealthStateFilter":-0.1})",
                              LR"({"ReplicaOrInstanceIdFilter":"9223372036854775808"})", LR"({"HealthStateFilter":true})"})
            {
                expect(!ReplicaHealthStateFilter::FromJsonString(text, replica).IsSuccess());
            }
            PartitionHealthStateFilter partition;
            expect(!PartitionHealthStateFilter::FromJsonString(LR"({"PartitionIdFilter":"bad"})", partition).IsSuccess());
            NodeHealthStateFilterListWrapper nodes;
            expect(NodeHealthStateFilterListWrapper::FromJsonString(
                LR"({"Items":[{"NodeNameFilter":"node","HealthStateFilter":"3.75"}]})", nodes).IsSuccess()) << fatal;
            expect(nodes.ToJsonString() == LR"({"Items":[{"HealthStateFilter":3,"NodeNameFilter":"node"}]})");
        };

        "HealthAdapters/ChunkQueryNestedBranches"_test = []
        {
            auto input = LR"({"ApplicationFilters":[{"ApplicationNameFilter":"fabric:/app",)"
                LR"("ServiceFilters":[{"PartitionFilters":[{"ReplicaFilters":[{"ReplicaOrInstanceIdFilter":"9007199254740993"}]}]}],)"
                LR"("DeployedApplicationFilters":[{"NodeNameFilter":"n","DeployedServicePackageFilters":[)"
                LR"({"ServiceManifestNameFilter":"a","ServicePackageActivationIdFilter":""},{"ServiceManifestNameFilter":"b"}]}]}]})";
            ClusterHealthChunkQueryDescription query;
            expect(ClusterHealthChunkQueryDescription::FromJsonString(input, query).IsSuccess()) << fatal;
            auto json = query.ToJsonString();
            expect(json.contains(LR"("ReplicaOrInstanceIdFilter":"9007199254740993")"));
            expect(json.contains(LR"("ServiceManifestNameFilter":"a","ServicePackageActivationIdFilter":"")"));
            expect(json.contains(LR"("ServiceManifestNameFilter":"b"})"));
            expect(!json.contains(L"\"ClusterHealthPolicy\""));
            ClusterHealthChunkQueryDescription restored;
            expect(ClusterHealthChunkQueryDescription::FromJsonString(json, restored).IsSuccess()) << fatal;
            expect(restored.ToJsonString().compare(json) == 0);
        };

        "HealthAdapters/PolicyPercentagesAndMaps"_test = []
        {
            ApplicationHealthPolicy policy;
            expect(ApplicationHealthPolicy::FromString(
                LR"({"MaxPercentUnhealthyDeployedApplications":"7.8","ServiceTypeHealthPolicyMap":{"web":{"MaxPercentUnhealthyServices":"8"},"web":{"MaxPercentUnhealthyServices":9}}})",
                policy).IsSuccess()) << fatal;
            auto json = policy.ToString();
            expect(json.contains(LR"("MaxPercentUnhealthyDeployedApplications":7)"));
            expect(json.contains(LR"("ServiceTypeHealthPolicyMap":[{"Key":"web","Value":{"MaxPercentUnhealthyServices":8,)"));
            ApplicationHealthPolicy restored;
            expect(ApplicationHealthPolicy::FromString(json, restored).IsSuccess()) << fatal;
            expect(restored == policy);
            expect(!ApplicationHealthPolicy::FromString(LR"({"ConsiderWarningAsError":0})", restored).IsSuccess());
            expect(!ApplicationHealthPolicy::FromString(LR"({"MaxPercentUnhealthyDeployedApplications":255.1})", restored).IsSuccess());
            expect(!ApplicationHealthPolicy::FromString(LR"({"ServiceTypeHealthPolicyMap":{"web":false}})", restored).IsSuccess());
            ClusterUpgradeHealthPolicy upgrade;
            expect(ClusterUpgradeHealthPolicy::FromString(LR"({"MaxPercentDeltaUnhealthyNodes":"255"})", upgrade).IsSuccess());
            expect(upgrade.ToString() == LR"({"MaxPercentDeltaUnhealthyNodes":255,"MaxPercentUpgradeDomainDeltaUnhealthyNodes":0})");
        };

        "HealthAdapters/ClusterPolicyGateAndDynamicParent"_test = []
        {
            HealthPolicyEnvelope envelope;
            expect(opensf::deserialize_json(envelope,
                LR"({"Policy":{"ApplicationTypeHealthPolicyMap":{"app":"17"}},"Applications":{"ApplicationHealthPolicyMap":{"fabric:/app":{"ConsiderWarningAsError":true}}}})").IsSuccess()) << fatal;
            expect(envelope.Policy.get_ApplicationTypeMap().at(L"app") == 17u);
            auto & config = CommonConfig::GetConfig();
            bool initial = config.get_EnableApplicationTypeHealthEvaluation();
            for (bool enabled : {false, true})
            {
                config.set_EnableApplicationTypeHealthEvaluation(enabled);
                std::wstring json;
                expect(opensf::serialize_json(envelope, json).IsSuccess());
                expect(json.contains(LR"("ApplicationTypeHealthPolicyMap":[{"Key":"app","Value":17}])") == enabled);
                expect(json.contains(LR"("ApplicationHealthPolicyMap":[{"Key":"fabric:\/app","Value":{"ConsiderWarningAsError":true,)"));
                expect(envelope.Policy.ToString().contains(L"ApplicationTypeHealthPolicyMap") == enabled);
            }
            config.set_EnableApplicationTypeHealthEvaluation(initial);
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&envelope.Policy, bytes).IsSuccess()) << fatal;
            ClusterHealthPolicy restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(restored == envelope.Policy);
        };

        "HealthAdapters/ClusterPolicyBodyAndChunkUseTheSameMap"_test = []
        {
            ClusterHealthPolicies body;
            expect(opensf::deserialize_json(body,
                LR"({"ApplicationHealthPolicyMap":{"fabric:/app":{"MaxPercentUnhealthyDeployedApplications":"12"}},"ClusterHealthPolicy":{"MaxPercentUnhealthyNodes":4}})")
                .IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(std::as_const(body), text).IsSuccess()) << fatal;
            expect(text.contains(LR"("ApplicationHealthPolicyMap":[{"Key":"fabric:\/app","Value":)"));
            expect(text.contains(LR"("MaxPercentUnhealthyDeployedApplications":12)"));
            ClusterHealthChunkQueryDescription query;
            expect(ClusterHealthChunkQueryDescription::FromJsonString(
                LR"({"ClusterHealthPolicy":{"MaxPercentUnhealthyNodes":"4"},"ApplicationHealthPolicies":)" + text + L"}",
                query).IsSuccess()) << fatal;
            expect(query.get_HealthPolicy() && *query.get_HealthPolicy() == body.ClusterHealthPolicyEntry);
            expect(query.get_ApplicationHealthPolicies().size() == 1u);
            expect(query.ToJsonString().contains(LR"("MaxPercentUnhealthyDeployedApplications":12)"));
            expect(!ClusterHealthChunkQueryDescription::FromJsonString(
                LR"({"ClusterHealthPolicy":{"ApplicationTypeHealthPolicyMap":[{"Key":"a","Value":256}]}})", query).IsSuccess());
        };

        "HealthAdapters/ChunkQueryRejectsDuplicateNodes"_test = []
        {
            FABRIC_NODE_HEALTH_STATE_FILTER nodes[] = {{0, L"node", nullptr}, {0, L"node", nullptr}};
            FABRIC_NODE_HEALTH_STATE_FILTER_LIST list{2, nodes};
            FABRIC_CLUSTER_HEALTH_CHUNK_QUERY_DESCRIPTION input{};
            input.NodeFilters = &list;
            ClusterHealthChunkQueryDescription duplicate;
            expect(duplicate.FromPublicApi(input).IsError(ErrorCodeValue::InvalidArgument));

            nodes[1].NodeNameFilter = L"other";
            ClusterHealthChunkQueryDescription distinct;
            expect(distinct.FromPublicApi(input).IsSuccess()) << fatal;
            ClusterHealthChunkQueryDescription restored;
            expect(ClusterHealthChunkQueryDescription::FromJsonString(distinct.ToJsonString(), restored).IsSuccess()) << fatal;
            expect(restored.NodeFilters.size() == 2u);
        };
    };
}
