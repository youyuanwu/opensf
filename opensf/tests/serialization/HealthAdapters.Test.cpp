#include <ostream>
#include "Common/ScopedHeap.h"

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
