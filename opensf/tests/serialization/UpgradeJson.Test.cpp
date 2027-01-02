#include "api/definitions/InterfacePointers.h"

import std;
import boost.ut;
import opensf.common.error;
import opensf.common.json;
import opensf.common.serialization;
import opensf.fabrictypes;
import opensf.servicemodel.management;
import opensf.servicemodel.upgrades;

#include "httpgateway/ApplicationUpgradeProgress.h"
#include "httpgateway/FabricUpgradeProgress.h"
#include "httpgateway/FabricOrchestrationUpgradeProgress.h"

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

    boost::ut::suite<"UpgradeJson"> const tests = []
    {
        "UpgradeJson/RollingDescriptionsGateOutputButReadOutOfOrder"_test = []
        {
            ApplicationUpgradeDescriptionWrapper app;
            expect(opensf::deserialize_json(app,
                LR"({"Name":"fabric:/a","TargetApplicationTypeVersion":"2","Parameters":{"key":"first","key":"second"},)"
                LR"("ForceRestart":true,"RollingUpgradeMode":"Monitored","UpgradeReplicaSetCheckTimeoutInSeconds":"60.5",)"
                LR"("MonitoringPolicy":{"FailureAction":"Rollback","HealthCheckWaitDurationInMilliseconds":"1500"},)"
                LR"("ApplicationHealthPolicy":{"ConsiderWarningAsError":true},"UpgradeKind":"Invalid"})").IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(app, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"Name":"fabric:\/a","TargetApplicationTypeVersion":"2","Parameters":[{"Key":"key","Value":"first"}],"UpgradeKind":"Invalid"})");
            expect(opensf::deserialize_json(app, LR"({"UpgradeKind":"Rolling"})").IsSuccess());
            expect(opensf::serialize_json(app, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("RollingUpgradeMode":"Monitored","UpgradeReplicaSetCheckTimeoutInSeconds":60,"ForceRestart":true)"));
            expect(text.contains(LR"("MonitoringPolicy":{"FailureAction":"Rollback","HealthCheckWaitDurationInMilliseconds":"PT0H0M1.5S")"));
            expect(text.contains(LR"("ApplicationHealthPolicy":{"ConsiderWarningAsError":true)"));
            expect(!opensf::deserialize_json(app, LR"({"UpgradeReplicaSetCheckTimeoutInSeconds":-1})").IsSuccess());

            FabricUpgradeDescriptionWrapper fabric;
            expect(opensf::deserialize_json(fabric,
                LR"({"CodeVersion":"1","ConfigVersion":"2","UpgradeKind":"Rolling","RollingUpgradeMode":"UnmonitoredAuto",)"
                LR"("EnableDeltaHealthEvaluation":true,"ClusterUpgradeHealthPolicy":{"MaxPercentDeltaUnhealthyNodes":"9"},)"
                LR"("ApplicationHealthPolicyMap":{"ApplicationHealthPolicyMap":{"fabric:/a":{"ConsiderWarningAsError":true}}}})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(fabric, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("EnableDeltaHealthEvaluation":true,"ClusterUpgradeHealthPolicy":{"MaxPercentDeltaUnhealthyNodes":9)"));
            expect(text.contains(LR"("ApplicationHealthPolicyMap":{"ApplicationHealthPolicyMap":[{"Key":"fabric:\/a","Value":)"));
            expect(!text.contains(LR"("ClusterHealthPolicy":)"));
            expect(opensf::deserialize_json(fabric, LR"({"UpgradeKind":0})").IsSuccess());
            expect(opensf::serialize_json(fabric, text).IsSuccess() && text == LR"({"CodeVersion":"1","ConfigVersion":"2","UpgradeKind":0})");
        };

        "UpgradeJson/NullableUpdatesKeepNumericEnumsAndExplicitFalse"_test = []
        {
            Management::ClusterManager::ApplicationUpgradeUpdateDescription app;
            expect(opensf::deserialize_json(app,
                LR"({"Name":"fabric:/a","UpdateDescription":{"RollingUpgradeMode":"Monitored","ForceRestart":false,)"
                LR"("FailureAction":"Rollback","ReplicaSetCheckTimeoutInMilliseconds":"1500","UpgradeTimeoutInMilliseconds":"PT3S"}})")
                .IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(app, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text == LR"({"Name":"fabric:\/a","UpgradeKind":"Rolling","UpdateDescription":{"RollingUpgradeMode":3,"ForceRestart":false,)"
                           LR"("ReplicaSetCheckTimeoutInMilliseconds":"PT0H0M1.5S","FailureAction":1,"UpgradeTimeoutInMilliseconds":"PT0H0M3S"}})");
            std::vector<std::byte> bytes;
            expect(FabricSerializer::Serialize(&app, bytes).IsSuccess()) << fatal;
            Management::ClusterManager::ApplicationUpgradeUpdateDescription restored;
            expect(FabricSerializer::Deserialize(restored, bytes).IsSuccess()) << fatal;
            expect(opensf::serialize_json(restored, text).IsSuccess()) << fatal;
            expect(text.contains(LR"("ReplicaSetCheckTimeoutInMilliseconds":"1500","FailureAction":1,"UpgradeTimeoutInMilliseconds":"3000")"));
            auto original = restored.get_UpdateDescription();
            expect(opensf::deserialize_json(restored, LR"({"UpdateDescription":{"ForceRestart":true}})").IsSuccess()) << fatal;
            expect(original && original->get_ForceRestart() && !*original->get_ForceRestart());
            expect(opensf::deserialize_json(restored, LR"({"UpdateDescription":null})").IsSuccess());
            expect(opensf::serialize_json(restored, text).IsSuccess() && text.ends_with(LR"("UpdateDescription":{"ForceRestart":true}})"));
            expect(!opensf::deserialize_json(restored, LR"({"Name":"http://host"})").IsSuccess());

            Management::ClusterManager::FabricUpgradeUpdateDescription fabric;
            expect(opensf::deserialize_json(fabric, LR"({"EnableDeltaHealthEvaluation":false,"UpdateDescription":{}})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(fabric, text, gatewayFlags).IsSuccess() &&
                text == LR"({"UpgradeKind":"Rolling","UpdateDescription":{},"EnableDeltaHealthEvaluation":false})");
            expect(opensf::deserialize_json(fabric, LR"({"UpdateDescription":{"UpgradeTimeoutInMilliseconds":"0"}})").IsSuccess());
            expect(opensf::serialize_json(fabric, text).IsSuccess() &&
                text == LR"({"UpgradeKind":1,"UpdateDescription":{"UpgradeTimeoutInMilliseconds":"0"},"EnableDeltaHealthEvaluation":false})");
            expect(!opensf::deserialize_json(fabric, LR"({"UpdateDescription":{"HealthCheckRetryTimeoutInMilliseconds":"bad"}})").IsSuccess());
        };

        "UpgradeJson/DomainProgressKeepsPolymorphicSafetyChecks"_test = []
        {
            constexpr auto input =
                LR"({"DomainName":"UD0","NodeUpgradeProgressList":[{"NodeName":"node","UpgradePhase":"PreUpgradeSafetyCheck","PendingSafetyChecks":[)"
                LR"({"SafetyCheck":{"Kind":"EnsureSeedNodeQuorum"}},{"SafetyCheck":{"Kind":"WaitForPrimarySwap","PartitionId":"12345678-1234-1234-1234-123456789abc"}}]}]})";
            Reliability::UpgradeDomainProgress domain;
            expect(Reliability::UpgradeDomainProgress::FromString(input, domain).IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(domain, text, gatewayFlags).IsSuccess() && text == input);
            expect(opensf::serialize_json(domain, text).IsSuccess()) << fatal;
            expect(text.contains(LR"("UpgradePhase":1)") && text.contains(LR"("Kind":4,"PartitionId":)"));
            expect(!opensf::deserialize_json(domain, LR"({"NodeUpgradeProgressList":[{"PendingSafetyChecks":[false]}]})").IsSuccess());
        };

        "UpgradeJson/ComposeProgressKeepsDistinctCurrentAndFailureDomains"_test = []
        {
            ComposeDeploymentUpgradeProgress progress;
            expect(opensf::deserialize_json(progress,
                LR"({"DeploymentName":"d","ApplicationName":"fabric:/a","UpgradeState":"Failed","UpgradeKind":"Rolling",)"
                LR"("RollingUpgradeMode":"Monitored","UpgradeDuration":"2000","CurrentUpgradeDomainDuration":"500",)"
                LR"("CurrentUpgradeDomainProgress":{"DomainName":"now"},"UpgradeDomainProgressAtFailure":{"DomainName":"then"},)"
                LR"("StartTimestampUtc":"116444736000000000","FailureTimestampUtc":"116444736010000000","ApplicationUpgradeStatusDetails":"reason"})")
                .IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(progress, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("UpgradeDuration":"PT0H0M2S","CurrentUpgradeDomainDuration":"PT0H0M0.5S")"));
            expect(text.contains(LR"("CurrentUpgradeDomainProgress":{"DomainName":"now","NodeUpgradeProgressList":[]},"StartTimestampUtc":"1970-01-01T00:00:00.000Z")"));
            expect(text.ends_with(LR"("UpgradeDomainProgressAtFailure":{"DomainName":"then","NodeUpgradeProgressList":[]},"ApplicationUpgradeStatusDetails":"reason"})"));
            auto nested = std::make_shared<ComposeDeploymentUpgradeProgress>();
            expect(opensf::deserialize_json(nested, text).IsSuccess()) << fatal;
            std::wstring output;
            expect(opensf::serialize_json(nested, output, gatewayFlags).IsSuccess() && output == text);
        };

        "UpgradeJson/GatewayProgressKeepsDomainsAndNestedDescriptions"_test = []
        {
            std::vector<HttpGateway::UpgradeDomainStatus> domains;
            domains.emplace_back(L"UD0", FABRIC_UPGRADE_DOMAIN_STATE_IN_PROGRESS);
            std::wstring text;
            expect(opensf::serialize_json(domains, text, gatewayFlags).IsSuccess() &&
                text == LR"([{"Name":"UD0","State":"InProgress"}])");
            HttpGateway::ApplicationUpgradeProgress app;
            expect(opensf::deserialize_json(app,
                LR"({"Name":"fabric:/a","TypeName":"T","TargetApplicationTypeVersion":"2","UpgradeDomains":[{"Name":"UD0","State":"InProgress"}],)"
                LR"("UpgradeState":"RollingForwardInProgress","UpgradeDescription":{"Name":"fabric:/a","UpgradeKind":"Rolling","RollingUpgradeMode":"Monitored"},)"
                LR"("UpgradeDurationInMilliseconds":"1500","UpgradeStatusDetails":"running"})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(app, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.contains(LR"("UpgradeDomains":[{"Name":"UD0","State":"InProgress"}],"UpgradeState":"RollingForwardInProgress")"));
            expect(text.contains(LR"("UpgradeDescription":{"Name":"fabric:\/a","TargetApplicationTypeVersion":"","Parameters":[],"UpgradeKind":"Rolling","RollingUpgradeMode":"Monitored")"));
            expect(text.contains(LR"("UpgradeDurationInMilliseconds":"PT0H0M1.5S")") && text.ends_with(LR"("UpgradeStatusDetails":"running"})"));

            HttpGateway::FabricUpgradeProgress fabric;
            expect(opensf::deserialize_json(fabric,
                LR"({"CodeVersion":"1","ConfigVersion":"2","UpgradeState":"Failed","UpgradeDomains":[{"Name":"UD0","State":"Completed"}],)"
                LR"("FailureReason":"HealthCheck","UpgradeDomainProgressAtFailure":{"DomainName":"UD1"}})").IsSuccess()) << fatal;
            expect(opensf::serialize_json(fabric, text, gatewayFlags).IsSuccess()) << fatal;
            expect(text.starts_with(LR"({"CodeVersion":"1","ConfigVersion":"2","UpgradeDomains":[{"Name":"UD0","State":"Completed"}],"UpgradeState":"Failed")"));
            expect(!text.contains(L"UpgradeDescription") && text.contains(LR"("FailureReason":"HealthCheck","UpgradeDomainProgressAtFailure":{"DomainName":"UD1")"));

            HttpGateway::FabricOrchestrationUpgradeProgress status;
            constexpr auto input = LR"({"UpgradeState":"RollingForwardCompleted","ProgressStatus":42,"ConfigVersion":"3","Details":"done"})";
            expect(opensf::deserialize_json(status, input).IsSuccess()) << fatal;
            expect(opensf::serialize_json(status, text, gatewayFlags).IsSuccess() && text == input);
        };

        "UpgradeJson/OrchestrationPreservesTimeoutUnitsAndPercentBounds"_test = []
        {
            using namespace Management::UpgradeOrchestrationService;
            StartUpgradeDescription request;
            expect(opensf::deserialize_json(request,
                LR"({"ClusterConfig":"{\"name\":\"a\"}","HealthCheckWaitDurationInSeconds":"1500","MaxPercentUnhealthyNodes":"7.5"})")
                .IsSuccess()) << fatal;
            std::wstring text;
            expect(opensf::serialize_json(request, text).IsSuccess()) << fatal;
            expect(text.contains(LR"("HealthCheckWaitDurationInSeconds":"1500")") && text.contains(LR"("MaxPercentUnhealthyNodes":7)"));
            expect(!opensf::deserialize_json(request, LR"({"MaxPercentUpgradeDomainDeltaUnhealthyNodes":256})").IsSuccess());
            UpgradeOrchestrationServiceState state;
            constexpr auto input = LR"({"CurrentCodeVersion":"1","CurrentManifestVersion":"2","TargetCodeVersion":"3","TargetManifestVersion":"4","PendingUpgradeType":"Full"})";
            expect(opensf::deserialize_json(state, input).IsSuccess()) << fatal;
            expect(opensf::serialize_json(state, text).IsSuccess() && text == input);
        };
    };
}
