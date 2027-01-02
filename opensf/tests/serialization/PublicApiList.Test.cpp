#include "ServiceModel/PublicApiList.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.fabrictypes.internal;
import opensf.servicemodel.health;
import opensf.servicemodel.manifest;
import opensf.servicemodel.naming;
import opensf.servicemodel.queryresults;
import opensf.servicemodel.upgrades;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    constexpr std::size_t maxCount = std::numeric_limits<std::uint32_t>::max();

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

        "PublicApiList/StringListWritesCallerStorage"_test = []
        {
            Common::ScopedHeap heap;
            FABRIC_STRING_LIST output{};
            StringList::ToPublicAPI(heap, {L"one", L"two"}, output);
            expect(output.Count == 2u && output.Items != nullptr) << fatal;
            expect(std::wstring_view(output.Items[0]) == L"one");
            expect(std::wstring_view(output.Items[1]) == L"two");

            StringList::ToPublicAPI(heap, {}, output);
            expect(output.Count == 0u && output.Items == nullptr);
        };

        "PublicApiList/SignedPartitionCountBounds"_test = []
        {
            constexpr std::size_t limit = std::numeric_limits<std::int32_t>::max();
            expect(CheckedPublicApiCount<std::int32_t>(limit) == limit);
            try
            {
                CheckedPublicApiCount<std::int32_t>(limit + 1);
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
                    {std::byte{}, std::byte{0xff}}, PartitionSchemeDescription::Named, 1, 0, 0, {L"one", L"two"},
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

        "PublicApiList/ApplicationQueryUpgradeParameters"_test = []
        {
            FABRIC_APPLICATION_PARAMETER current[] = {{L"Mode", L"current", nullptr}};
            FABRIC_APPLICATION_PARAMETER target[] = {{L"Mode", L"new", nullptr}, {L"Port", L"8080", nullptr}};
            FABRIC_APPLICATION_PARAMETER_LIST parameters{1, current};
            FABRIC_APPLICATION_PARAMETER_LIST upgrade{2, target};
            FABRIC_APPLICATION_QUERY_RESULT_ITEM_EX1 ex1{L"2", &upgrade, nullptr};
            FABRIC_APPLICATION_QUERY_RESULT_ITEM input{};
            input.ApplicationName = L"fabric:/app";
            input.ApplicationTypeName = L"AppType";
            input.ApplicationTypeVersion = L"1";
            input.Status = FABRIC_APPLICATION_STATUS_UPGRADING;
            input.ApplicationParameters = &parameters;
            input.Reserved = &ex1;

            Common::ScopedHeap heap;
            FABRIC_APPLICATION_QUERY_RESULT_ITEM output{};
            {
                ApplicationQueryResult result;
                expect(result.FromPublicApi(input).IsSuccess()) << fatal;
                result.ToPublicApi(heap, output);
            }
            expect(output.ApplicationParameters->Count == 1u) << fatal;
            expect(std::wstring(output.ApplicationParameters->Items[0].Value) == L"current");
            auto const & exported = *static_cast<FABRIC_APPLICATION_QUERY_RESULT_ITEM_EX1 *>(output.Reserved);
            expect(exported.UpgradeParameters->Count == 2u) << fatal;
            auto const items = exported.UpgradeParameters->Items;
            expect(std::wstring(items[0].Value) == L"new");
            expect(std::wstring(items[1].Name) == L"Port");
            expect(std::wstring(items[1].Value) == L"8080");

            upgrade.Items = nullptr;
            expect(ApplicationQueryResult().FromPublicApi(input).IsError(Common::ErrorCodeValue::ArgumentNull));
            ex1.UpgradeParameters = nullptr;
            expect(ApplicationQueryResult().FromPublicApi(input).IsSuccess());
        };

        "PublicApiList/UpgradeDomainOrderAndEmptyResults"_test = []
        {
            Common::ScopedHeap heap;
            std::span<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION> domains;
            UpgradeHelper::ToPublicUpgradeDomains(heap, L"", {}, {}, domains);
            expect(domains.empty() && domains.data() == nullptr);
            UpgradeHelper::ToPublicUpgradeDomains(heap, L"active", {L"pending"}, {L"done"}, domains);
            expect(domains.size() == 3u) << fatal;
            expect(domains[0].State == FABRIC_UPGRADE_DOMAIN_STATE_IN_PROGRESS);
            expect(domains[1].State == FABRIC_UPGRADE_DOMAIN_STATE_COMPLETED);
            expect(domains[2].State == FABRIC_UPGRADE_DOMAIN_STATE_PENDING);
            expect(std::wstring_view(domains[2].Name) == L"pending");

            std::span<FABRIC_UPGRADE_DOMAIN_STATUS_DESCRIPTION> changed;
            UpgradeHelper::ToPublicChangedUpgradeDomains(heap, L"", {}, changed);
            expect(changed.empty() && changed.data() == nullptr);
            UpgradeHelper::ToPublicChangedUpgradeDomains(heap, L"active", {L"done"}, changed);
            expect(changed.size() == 2u) << fatal;
            expect(changed.front().State == FABRIC_UPGRADE_DOMAIN_STATE_COMPLETED);
            expect(changed.back().State == FABRIC_UPGRADE_DOMAIN_STATE_IN_PROGRESS);
            expect(std::wstring_view(changed.front().Name) == L"done");
            expect(std::wstring_view(domains.front().Name) == L"active");
        };

        "PublicApiList/EmptyParameterLists"_test = []
        {
            Common::ScopedHeap heap;
            FABRIC_APPLICATION_TYPE_QUERY_RESULT_ITEM type{};
            ApplicationTypeQueryResult().ToPublicApi(heap, type);
            expect(type.DefaultParameters != nullptr) << fatal;
            expect(type.DefaultParameters->Count == 0u);

            FABRIC_APPLICATION_UPGRADE_DESCRIPTION upgrade{};
            ApplicationUpgradeDescriptionWrapper().ToPublicApi(heap, upgrade);
            expect(upgrade.ApplicationParameters == nullptr);

            QueryArgumentMap args;
            FABRIC_STRING_PAIR_LIST pairs{};
            args.Insert(L"Name", L"app");
            args.ToPublicApi(heap, pairs);
            expect(pairs.Count == 1u) << fatal;
            expect(std::wstring(pairs.Items[0].Name) == L"Name");
            args.Erase(L"Name");
            args.ToPublicApi(heap, pairs);
            expect(pairs.Count == 0u);
            expect(pairs.Items == nullptr);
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
