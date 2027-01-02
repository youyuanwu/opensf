import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.servicemodel.failover;
import opensf.servicemodel.naming;
import opensf.servicemodel.query;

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

    template<class Base, class Model>
    void check(Model & model, std::wstring_view input)
    {
        expect(opensf::deserialize_json(model, input).IsSuccess()) << fatal;
        std::wstring text;
        expect(opensf::serialize_json(model, text, gatewayFlags).IsSuccess() && text == input);
        std::shared_ptr<Base> activated;
        expect(opensf::deserialize_json(activated, input).IsSuccess()) << fatal;
        expect(std::dynamic_pointer_cast<Model>(activated) != nullptr);
        expect(opensf::serialize_json(activated, text, gatewayFlags).IsSuccess() && text == input);
    }

    boost::ut::suite<"PolymorphicJson"> const tests = []
    {
        "PolymorphicJson/PrimaryAndSecondaryKeepRoleSpecificQueuesAndTimes"_test = []
        {
            PrimaryReplicatorStatusQueryResult primary;
            check<ReplicatorStatusQueryResult>(primary, LR"({"Kind":"Primary","RemoteReplicators":[]})");
            expect(opensf::deserialize_json(primary,
                LR"({"ReplicationQueueStatus":{"QueueMemorySize":"9007199254740993","FirstSequenceNumber":"-1"}})").IsSuccess());
            std::wstring text;
            expect(opensf::serialize_json(primary, text, gatewayFlags).IsSuccess() &&
                text.contains(LR"("QueueMemorySize":"9007199254740993","FirstSequenceNumber":"-1")"));
            SecondaryReplicatorStatusQueryResult secondary;
            check<ReplicatorStatusQueryResult>(secondary,
                LR"({"Kind":"ActiveSecondary","LastReplicationOperationReceivedTimeUtc":"1970-01-01T00:00:00.000Z","IsInBuild":false,)"
                LR"("LastCopyOperationReceivedTimeUtc":"1970-01-01T00:00:01.000Z","LastAcknowledgementSentTimeUtc":"1970-01-01T00:00:02.000Z"})");
            expect(opensf::deserialize_json(secondary,
                LR"({"Kind":"IdleSecondary","CopyQueueStatus":{"LastSequenceNumber":"19"},"IsInBuild":true})").IsSuccess());
            expect(opensf::serialize_json(secondary, text).IsSuccess() &&
                text.contains(LR"("IsInBuild":true,"CopyQueueStatus":{)") && text.contains(LR"("LastAcknowledgementSentTimeUtc":"116444736020000000")"));
            expect(!opensf::deserialize_json(secondary, LR"({"CopyQueueStatus":{"QueueUtilizationPercentage":-1}})").IsSuccess());
        };

        "PolymorphicJson/StoreProgressDependsOnFilterPresenceNotKeyOrder"_test = []
        {
            KeyValueStoreQueryResult store;
            check<ReplicaStatusQueryResult>(store,
                LR"({"Kind":"KeyValueStore","DatabaseRowCountEstimate":"9007199254740993","DatabaseLogicalSizeEstimate":"18446744073709551615",)"
                LR"("StatusDetails":"copy","ProviderKind":"TStore","MigrationStatus":{"CurrentPhase":"Migration","State":"Processing","NextPhase":"TargetDatabaseSwap"}})");
            expect(opensf::deserialize_json(store, LR"({"CopyNotificationCurrentProgress":"77"})").IsSuccess());
            std::wstring text;
            expect(opensf::serialize_json(store, text).IsSuccess() && !text.contains(L"CopyNotificationCurrentProgress"));
            expect(opensf::deserialize_json(store, LR"({"CopyNotificationCurrentKeyFilter":""})").IsSuccess());
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&store, bytes).IsSuccess()) << fatal;
            KeyValueStoreQueryResult restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(opensf::serialize_json(restored, text, gatewayFlags).IsSuccess() &&
                text.contains(LR"("CopyNotificationCurrentKeyFilter":"","CopyNotificationCurrentProgress":"77")"));
            expect(!opensf::deserialize_json(store, LR"({"DatabaseRowCountEstimate":"-1"})").IsSuccess());
            expect(!opensf::deserialize_json(store, LR"({"ProviderKind":"future"})").IsSuccess());
        };

        "PolymorphicJson/ScalingThresholdsCountsAndPrimaryLoad"_test = []
        {
            using namespace Reliability;
            AverageServiceLoadScalingTrigger service;
            check<ScalingTrigger>(service, LR"({"Kind":"AverageServiceLoad","MetricName":"cpu","LowerLoadThreshold":0.25,"UpperLoadThreshold":1.5,"ScaleIntervalInSeconds":30,"UseOnlyPrimaryLoad":true})");
            AveragePartitionLoadScalingTrigger partition;
            check<ScalingTrigger>(partition, LR"({"Kind":"AveragePartitionLoad","MetricName":"cpu","LowerLoadThreshold":0.5,"UpperLoadThreshold":1.5,"ScaleIntervalInSeconds":60})");
            expect(!opensf::deserialize_json(partition, LR"({"ScaleIntervalInSeconds":-1})").IsSuccess());
            InstanceCountScalingMechanism instances;
            check<ScalingMechanism>(instances, LR"({"Kind":"PartitionInstanceCount","MinInstanceCount":1,"MaxInstanceCount":-1,"ScaleIncrement":2})");
            AddRemoveIncrementalNamedPartitionScalingMechanism partitions;
            check<ScalingMechanism>(partitions, LR"({"Kind":"AddRemoveIncrementalNamedPartition","MinPartitionCount":1,"MaxPartitionCount":5,"ScaleIncrement":2})");
            expect(!opensf::deserialize_json(partitions, LR"({"ScaleIncrement":2147483648})").IsSuccess());
        };

        "PolymorphicJson/SafetyChecksKeepSeedAndPartitionShapes"_test = []
        {
            using namespace Reliability;
            SeedNodeSafetyCheck seed;
            check<SafetyCheck>(seed, LR"({"Kind":"EnsureSeedNodeQuorum"})");
            PartitionSafetyCheck partition;
            check<SafetyCheck>(partition, LR"({"Kind":"WaitForPrimarySwap","PartitionId":"01234567-89ab-cdef-0123-456789abcdef"})");
            SeedNodeUpgradeSafetyCheck upgradeSeed;
            check<UpgradeSafetyCheck>(upgradeSeed, LR"({"Kind":"EnsureSeedNodeQuorum"})");
            PartitionUpgradeSafetyCheck upgrade;
            check<UpgradeSafetyCheck>(upgrade, LR"({"Kind":"EnsurePartitionQuorum","PartitionId":"01234567-89ab-cdef-0123-456789abcdef"})");
            expect(!opensf::deserialize_json(upgrade, LR"({"PartitionId":"invalid"})").IsSuccess());
        };
    };
}
