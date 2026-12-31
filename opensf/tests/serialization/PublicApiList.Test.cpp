#include "ServiceModel/PublicApiList.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.fabrictypes.internal;
import opensf.servicemodel.health;
import opensf.servicemodel.manifest;
import opensf.servicemodel.naming;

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

        "PublicApiList/SignedPartitionCountBounds"_test = []
        {
            constexpr std::size_t limit = std::numeric_limits<Common::Win32Long>::max();
            expect(CheckedPublicApiCount<Common::Win32Long>(limit) == limit);
            try
            {
                CheckedPublicApiCount<Common::Win32Long>(limit + 1);
                expect(false) << "oversized partition count accepted";
            }
            catch (std::system_error const & error)
            {
                expect(error.code() == Common::detail::ArithmeticOverflowError());
            }
        };

        "PublicApiList/NamedPartitionsUseActualNames"_test = []
        {
            for (auto kind : {FABRIC_SERVICE_KIND_STATEFUL, FABRIC_SERVICE_KIND_STATELESS})
            {
                PartitionedServiceDescWrapper wrapper(kind, L"fabric:/app", L"fabric:/app/service", L"TestType",
                    {0, 0xff}, PartitionSchemeDescription::Named, 1, 0, 0, {L"one", L"two"},
                    1, 1, 1, false, L"", {}, {}, {}, FABRIC_STATEFUL_SERVICE_SETTINGS_NONE, 0, 0, 0,
                    FABRIC_MOVE_COST_LOW, ServicePackageActivationMode::SharedProcess, L"", {});
                Common::ScopedHeap heap;
                FABRIC_SERVICE_DESCRIPTION output{};
                wrapper.ToPublicApi(heap, output);
                auto verify = [&](auto & service)
                {
                    expect(service.InitializationDataSize == 2u) << fatal;
                    expect(service.InitializationData[1] == 0xff);
                    auto & named = *static_cast<FABRIC_NAMED_PARTITION_SCHEME_DESCRIPTION *>(service.PartitionSchemeDescription);
                    expect(named.PartitionCount == 2) << fatal;
                    expect(std::wstring(named.Names[1]) == L"two");

                    PartitionedServiceDescWrapper invalid;
                    named.PartitionCount = -1;
                    expect(invalid.FromPublicApi(output).IsError(Common::ErrorCodeValue::InvalidArgument));
                    named.PartitionCount = 2;
                    named.Names = nullptr;
                    expect(invalid.FromPublicApi(output).IsError(Common::ErrorCodeValue::ArgumentNull));
                    service.InitializationData = nullptr;
                    service.PartitionScheme = FABRIC_PARTITION_SCHEME_SINGLETON;
                    expect(invalid.FromPublicApi(output).IsError(Common::ErrorCodeValue::ArgumentNull));
                };
                if (kind == FABRIC_SERVICE_KIND_STATEFUL)
                {
                    verify(*static_cast<FABRIC_STATEFUL_SERVICE_DESCRIPTION *>(output.Value));
                }
                else
                {
                    verify(*static_cast<FABRIC_STATELESS_SERVICE_DESCRIPTION *>(output.Value));
                }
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
