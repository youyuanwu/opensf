#include "ServiceModel/PublicApiList.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.fabrictypes.internal;
import opensf.servicemodel.health;
import opensf.servicemodel.manifest;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    constexpr std::size_t maxCount = std::numeric_limits<Common::Win32ULong>::max();

    struct OversizedStringMap : std::map<std::wstring, std::wstring>
    {
        std::size_t size() const { return maxCount + 1; }
    };

    boost::ut::suite<"PublicApiList"> const tests = []
    {
        using namespace boost::ut;
        using namespace ServiceModel;

        "PublicApiList/CountBounds"_test = []
        {
            expect(CheckedPublicApiCount(maxCount) == maxCount);
            try
            {
                CheckedPublicApiCount(maxCount + 1);
                expect(false) << "oversized list accepted";
            }
            catch (std::system_error const & error)
            {
                expect(error.code() == Common::detail::ArithmeticOverflowError());
            }
        };

        "PublicApiList/OversizedStringMapLeavesOutputUnchanged"_test = []
        {
            Common::ScopedHeap heap;
            FABRIC_STRING_PAIR item{};
            FABRIC_STRING_PAIR_LIST output{1, &item};
            auto error = PublicApiHelper::ToPublicApiStringPairList(heap, OversizedStringMap{}, output);
            expect(static_cast<unsigned>(error.ToHResult()) == 0x80070216u);
            expect(output.Count == 1u);
            expect(output.Items == &item);
        };

        "PublicApiList/ServiceGroupMembersAndMetrics"_test = []
        {
            Common::ScopedHeap heap;
            std::vector<ServiceGroupTypeDescription> groups(1);
            auto & members = groups.front().Members;
            members.resize(2);
            members[1].LoadMetrics.resize(1);
            members[1].LoadMetrics.front().PrimaryDefaultLoad = 0xffffffffu;

            FABRIC_SERVICE_GROUP_TYPE_DESCRIPTION_LIST output{};
            ServiceGroupTypeDescription::ToPublicApi(heap, groups, output);
            expect(output.Count == 1u) << fatal;
            auto const & list = *output.Items[0].Members;
            expect(list.Count == 2u) << fatal;
            expect(list.Items[0].LoadMetrics->Count == 0u);
            expect(list.Items[0].LoadMetrics->Items == nullptr);
            expect(list.Items[1].LoadMetrics->Count == 1u) << fatal;
            expect(list.Items[1].LoadMetrics->Items[0].PrimaryDefaultLoad == 0xffffffffu);

            ServiceGroupTypeDescription::ToPublicApi(heap, {}, output);
            expect(output.Count == 0u);
            expect(output.Items == nullptr);
        };
    };
}
