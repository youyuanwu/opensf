#include "Common/DateTimeInterop.h"
#include "Common/ScopedHeap.h"

import boost.ut;
import opensf.common.error;
import opensf.fabrictypes;
import opensf.servicemodel.query;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    boost::ut::suite<"QueryTime"> const tests = []
    {
        using namespace boost::ut;
        using namespace Common;

        "QueryTime/ClusterLoadRetainsDistinctBalancingTimes"_test = []
        {
            auto start = DateTime::FromUnixTime(0, 0);
            auto end = DateTime::FromUnixTime(1, 100);
            FABRIC_LOAD_METRIC_INFORMATION_LIST metrics{};
            FABRIC_CLUSTER_LOAD_INFORMATION input{};
            input.LastBalancingStartTimeUtc = DateTimeInterop::ToFileTime(start);
            input.LastBalancingEndTimeUtc = DateTimeInterop::ToFileTime(end);
            input.LoadMetricInformation = &metrics;
            ServiceModel::ClusterLoadInformationQueryResult result;
            expect(result.FromPublicApi(input).IsSuccess()) << fatal;

            ScopedHeap heap;
            FABRIC_CLUSTER_LOAD_INFORMATION output{};
            result.ToPublicApi(heap, output);
            expect(DateTimeInterop::FromFileTime(output.LastBalancingStartTimeUtc) == start);
            expect(DateTimeInterop::FromFileTime(output.LastBalancingEndTimeUtc) == end);
        };
    };
}
