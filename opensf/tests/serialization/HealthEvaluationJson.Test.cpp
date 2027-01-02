import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.health;

extern template class boost::ut::reporter_junit<boost::ut::printer>;

namespace
{
    using namespace Common;
    using namespace ServiceModel;
    using boost::ut::expect;
    using boost::ut::fatal;
    using boost::ut::operator""_test;

    constexpr auto names = JsonSerializerFlags::EnumInStringFormat;

    void check(auto & evaluation, std::wstring_view input)
    {
        expect(opensf::deserialize_json(evaluation, input).IsSuccess()) << fatal;
        std::wstring text;
        expect(opensf::serialize_json(evaluation, text, names).IsSuccess() && text == input);
        HealthEvaluationBaseSPtr activated;
        expect(opensf::deserialize_json(activated, input).IsSuccess()) << fatal;
        expect(std::dynamic_pointer_cast<std::remove_reference_t<decltype(evaluation)>>(activated) != nullptr);
        expect(opensf::serialize_json(activated, text, names).IsSuccess() && text == input);
    }

    boost::ut::suite<"HealthEvaluationJson"> const tests = []
    {
        "HealthEvaluationJson/GroupPreservesNestedReplicaIdentityAndCountOrder"_test = []
        {
            ReplicasHealthEvaluation group;
            constexpr auto input = LR"({"Kind":"Replicas","Description":"group","AggregatedHealthState":"Error","UnhealthyEvaluations":[)"
                                   LR"({"HealthEvaluation":{"Kind":"Replica","Description":"child","AggregatedHealthState":"Warning",)"
                                   LR"("PartitionId":"01234567-89ab-cdef-0123-456789abcdef","ReplicaOrInstanceId":"9007199254740993","UnhealthyEvaluations":[]}}],)"
                                   LR"("MaxPercentUnhealthyReplicasPerPartition":25,"TotalCount":4294967295})";
            check(group, input);
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&group, bytes).IsSuccess()) << fatal;
            ReplicasHealthEvaluation restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(restored, text, names).IsSuccess() && text == input);
            expect(!opensf::deserialize_json(group, LR"({"MaxPercentUnhealthyReplicasPerPartition":256})").IsSuccess());
            expect(!opensf::deserialize_json(group, LR"({"TotalCount":4294967296})").IsSuccess());
            ReplicaHealthEvaluation replica;
            expect(!opensf::deserialize_json(replica, LR"({"PartitionId":"invalid"})").IsSuccess());
            expect(!opensf::deserialize_json(replica, LR"({"ReplicaOrInstanceId":"9223372036854775808"})").IsSuccess());
        };

        "HealthEvaluationJson/DeploymentAndUpgradeDomainKeysRetainTheirPositions"_test = []
        {
            DeployedServicePackageHealthEvaluation package;
            check(package, LR"({"Kind":"DeployedServicePackage","Description":"package","AggregatedHealthState":"Warning","Name":"app",)"
                           LR"("ServiceManifestName":"manifest","NodeName":"node","UnhealthyEvaluations":[],"ServicePackageActivationId":"active"})");
            ApplicationTypeApplicationsHealthEvaluation apps;
            check(apps, LR"({"Kind":"ApplicationTypeApplications","Description":"apps","AggregatedHealthState":"Error",)"
                        LR"("UnhealthyEvaluations":[],"MaxPercentUnhealthyApplications":15,"TotalCount":7,"ApplicationTypeName":"type"})");
            UpgradeDomainDeltaNodesCheckHealthEvaluation delta;
            check(delta, LR"({"Kind":"UpgradeDomainDeltaNodesCheck","Description":"delta","AggregatedHealthState":"Error","UpgradeDomainName":"ud",)"
                         LR"("BaselineErrorCount":2,"BaselineTotalCount":10,"TotalCount":12,"MaxPercentUpgradeDomainDeltaUnhealthyNodes":20,"UnhealthyEvaluations":[]})");
            expect(!opensf::deserialize_json(delta, LR"({"BaselineErrorCount":-1})").IsSuccess());
        };

        "HealthEvaluationJson/EventForwardsTimeAndEnumFlagsThroughChildren"_test = []
        {
            EventHealthEvaluation event;
            expect(opensf::deserialize_json(event,
                LR"({"Kind":"Event","Description":"slow","AggregatedHealthState":"Error","UnhealthyEvent":{"SourceId":"monitor",)"
                LR"("Property":"latency","HealthState":"Warning","TimeToLiveInMilliSeconds":"1500","SequenceNumber":"-9",)"
                LR"("SourceUtcTimestamp":"116444736000000000"},"ConsiderWarningAsError":true})").IsSuccess()) << fatal;
            std::wstring text;
            auto flags = static_cast<JsonSerializerFlags>(names | JsonSerializerFlags::DateTimeInIsoFormat);
            expect(opensf::serialize_json(event, text, flags).IsSuccess()) << fatal;
            expect(text.contains(LR"("HealthState":"Warning","TimeToLiveInMilliSeconds":"PT0H0M1.5S")"));
            expect(text.contains(LR"("SourceUtcTimestamp":"1970-01-01T00:00:00.000Z")"));
            expect(text.ends_with(LR"("ConsiderWarningAsError":true})"));
            IFabricJsonSerializable & http = event;
            std::wstring dynamic;
            expect(opensf::serialize_json(http, dynamic, flags).IsSuccess() && dynamic == text);
            expect(opensf::serialize_json(event, text).IsSuccess() && text.contains(LR"("TimeToLiveInMilliSeconds":"1500")"));
        };
    };
}
