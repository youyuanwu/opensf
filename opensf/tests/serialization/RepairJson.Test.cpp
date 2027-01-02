#include "Common/StringUtility.h"
#include "Management/RepairManager/RepairTaskTypes.h"
#include "Management/RepairManager/ApproveRepairTaskMessageBody.h"
#include "Management/RepairManager/CancelRepairTaskMessageBody.h"
#include "Management/RepairManager/DeleteRepairTaskMessageBody.h"
#include "Management/RepairManager/UpdateRepairTaskHealthPolicyMessageBody.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace Management::RepairManager;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto gatewayFlags = static_cast<JsonSerializerFlags>(
        JsonSerializerFlags::EnumInStringFormat | JsonSerializerFlags::DateTimeInIsoFormat);

    boost::ut::suite<"RepairJson"> const tests = []
    {
        "RepairJson/ClusterScopeMatchesActivatedScope"_test = []
        {
            ClusterRepairScopeIdentifier cluster;
            RepairScopeIdentifierBaseSPtr scope;
            constexpr auto input = LR"({"Kind":"Cluster"})";
            expect(opensf::deserialize_json(cluster, input).IsSuccess());
            expect(opensf::deserialize_json(scope, input).IsSuccess()) << fatal;
            expect(std::dynamic_pointer_cast<ClusterRepairScopeIdentifier>(scope) != nullptr);
            std::wstring text;
            expect(opensf::serialize_json(cluster, text, gatewayFlags).IsSuccess() && text == input);
            expect(opensf::serialize_json(scope, text, gatewayFlags).IsSuccess() && text == input);
            expect(!opensf::deserialize_json(cluster, LR"({"Kind":"unknown"})").IsSuccess());
        };

        "RepairJson/TaskRetainsNumericFlagsAndPolymorphicNodeImpact"_test = []
        {
            RepairTask task;
            expect(opensf::deserialize_json(task,
                LR"({"Scope":{"Kind":"Cluster"},"TaskId":"task","Version":"9007199254740993","State":"Executing","Flags":"5.5",)"
                LR"("Action":"restart","Target":{"Kind":"Node","NodeNames":["node"]},"Impact":{"Kind":"Node","NodeImpactList":[)"
                LR"({"NodeName":"node","ImpactLevel":"Restart"}]},"ResultStatus":"Pending","ResultCode":"-2147483648",)"
                LR"("History":{"CreatedUtcTimestamp":"116444736000000000","PreparingHealthCheckStartUtcTimestamp":"116444736010000000"},)"
                LR"("PreparingHealthCheckState":"Succeeded","RestoringHealthCheckState":"NotStarted","PerformPreparingHealthCheck":true})")
                .IsSuccess()) << fatal;
            expect(task.get_IsCancelRequested());
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&task, bytes).IsSuccess()) << fatal;
            RepairTask restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"Scope":{"Kind":"Cluster"},"TaskId":"task","Version":"9007199254740993")"));
            expect(text.contains(LR"("State":"Executing","Flags":5,"Action":"restart","Target":{"Kind":"Node","NodeNames":["node"]})"));
            expect(text.contains(LR"("Impact":{"Kind":"Node","NodeImpactList":[{"NodeName":"node","ImpactLevel":"Restart"}]})"));
            expect(text.contains(LR"("ResultStatus":"Pending","ResultCode":-2147483648)"));
            expect(text.contains(LR"("PreparingHealthCheckStartUtcTimestamp":"1970-01-01T00:00:01.000Z")"));
            std::vector<RepairTask> tasks;
            tasks.push_back(std::move(restored));
            std::wstring list;
            expect(opensf::serialize_json(tasks, list, gatewayFlags).IsSuccess() && list == L"[" + text + L"]");
            expect(!opensf::deserialize_json(task, LR"({"Flags":"CancelRequested"})").IsSuccess());
            expect(!opensf::deserialize_json(task, LR"({"ResultCode":2147483648})").IsSuccess());
            expect(!opensf::deserialize_json(task, LR"({"Target":{"Kind":"Unknown"}})").IsSuccess());
            NodeRepairImpactDescription impact;
            constexpr auto input = LR"({"Kind":"Node","NodeImpactList":[{"NodeName":"node","ImpactLevel":"Restart"}]})";
            expect(opensf::deserialize_json(impact, input).IsSuccess()) << fatal;
            expect(opensf::serialize_json(impact, text, gatewayFlags).IsSuccess() && text == input);
            NodeRepairTargetDescription target;
            expect(opensf::deserialize_json(target, LR"({"Kind":"Node","NodeNames":["a","b"]})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(target, text, gatewayFlags).IsSuccess() && text == LR"({"Kind":"Node","NodeNames":["a","b"]})");
        };

        "RepairJson/CommandsPreserveHttpDispatchAndNullableChecks"_test = []
        {
            auto check = [](auto & request, std::wstring_view input)
            {
                IFabricJsonSerializable & body = request;
                expect(opensf::deserialize_json(body, input).IsSuccess()) << fatal;
                std::wstring text;
                expect(opensf::serialize_json(request, text, gatewayFlags).IsSuccess() && text == input);
                expect(opensf::deserialize_json(request, input).IsSuccess()) << fatal;
                expect(opensf::serialize_json(body, text, gatewayFlags).IsSuccess() && text == input);
            };
            ApproveRepairTaskMessageBody approve;
            check(approve, LR"({"Scope":{"Kind":"Cluster"},"TaskId":"a","Version":"1"})");
            CancelRepairTaskMessageBody cancel;
            check(cancel, LR"({"TaskId":"a","Version":"-1","RequestAbort":true})");
            DeleteRepairTaskMessageBody remove;
            check(remove, LR"({"TaskId":"a","Version":"9007199254740993"})");
            UpdateRepairTaskHealthPolicyMessageBody policy;
            check(policy, LR"({"TaskId":"a","Version":"0","PerformPreparingHealthCheck":false})");
            expect(opensf::deserialize_json(policy, LR"({"PerformPreparingHealthCheck":null,"PerformRestoringHealthCheck":true})").IsSuccess());
            expect(policy.get_PerformPreparingHealthCheck() && !*policy.get_PerformPreparingHealthCheck());
            expect(policy.get_PerformRestoringHealthCheck() && *policy.get_PerformRestoringHealthCheck());
        };
    };
}
