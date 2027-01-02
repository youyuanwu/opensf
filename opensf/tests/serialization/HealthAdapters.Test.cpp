#include "Common/ScopedHeap.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.fabrictypes;
import opensf.servicemodel.health;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    boost::ut::suite<"HealthAdapters"> const tests = []
    {
        using namespace boost::ut;
        using namespace Common;
        using namespace ServiceModel;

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
