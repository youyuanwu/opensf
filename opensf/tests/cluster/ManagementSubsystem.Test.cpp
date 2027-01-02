#include "Common/FabricSerializer.h"
#include "ServiceModel/EntityHealthTypes.h"
#include "Reliability/Failover/SubsystemTypes.h"
#include "Hosting2/HostingInterfaceTypes.h"
#include "Management/ManagementSubsystem/ManagementSubsystem.h"
#include "ServiceModel/QueryResponseTypes.h"
#include "ServiceModel/Query/NamesArgument.h"
#include "Management/ClusterManager/ContainerGroupConfig.h"
#include "Management/healthmanager/HealthCount.h"
#include "Management/CentralSecretService/SecretStoreTypes.h"

import std;
import boost.ut;
import opensf.common.tracing;
import opensf.json;

int main()
{
    using namespace boost::ut;
    using namespace Management;

    "ReplicaQueryNamesRoundTripThroughLegacyUtf16"_test = []
    {
        Query::NamesArgument names{{L"fabric:/app/worker", L"fabric:/\U0001f30d"}};
        auto json = opensf::json::write_legacy_utf16(names);
        expect(json.has_value()) << fatal;
        expect(*json == LR"({"Names":["fabric:\/app\/worker","fabric:\/\ud83c\udf0d"]})");
        auto parsed = opensf::json::read_legacy_object<Query::NamesArgument>(*json);
        expect(parsed.has_value() && std::ranges::equal(parsed->Names, names.Names));
        auto empty = opensf::json::read_legacy_object<Query::NamesArgument>(LR"({"Names":[],"Extra":1})");
        expect(empty.has_value() && empty->Names.empty());
        expect(!opensf::json::read_legacy_object<Query::NamesArgument>(LR"({"Names":"svc"})").has_value());
    };

    "ImageBuilderGenerationConfigKeepsFieldNamesAndTypes"_test = []
    {
        ClusterManager::ContainerGroupConfig config{false, 0, 15, L"plugin", L"3", L"default"};
        auto json = opensf::json::write(config);
        expect(json.has_value()) << fatal;
        expect(*json == R"({"RemoveServiceFabricRuntimeAccess":false,"ReplicaRestartWaitDurationSeconds":0,)"
            R"("QuorumLossWaitDurationSeconds":15,"AzureFilePluginName":"plugin",)"
            R"("ContainersRetentionCount":"3","IsolationLevel":"default"})");
    };

    "SecretVersionsKeepTheirTenDigitStoreRepresentation"_test = []
    {
        CentralSecretService::SecretMetadataDataItem metadata(L"test");
        expect(metadata.LatestVersion == L"0000000000");
        metadata.LatestVersionNumber = 42;
        expect(metadata.LatestVersion == L"0000000042");
        metadata.LatestVersionNumber = std::numeric_limits<int>::max();
        expect(metadata.LatestVersion == L"2147483647");
    };

    "QueryResultActivatesApplicationHealthList"_test = []
    {
        std::vector<ServiceModel::ApplicationAggregatedHealthState> items;
        items.emplace_back(L"fabric:/Worker", FABRIC_HEALTH_STATE_WARNING);
        ServiceModel::QueryResult input(std::move(items));
        std::vector<std::byte> buffer;
        expect(Common::FabricSerializer::Serialize(&input, buffer).IsSuccess()) << fatal;
        ServiceModel::QueryResult restored;
        expect(Common::FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        expect(restored.MoveList(items).IsSuccess()) << fatal;
        expect(eq(items.size(), 1u)) << fatal;
        expect(items.front().ApplicationName == L"fabric:/Worker");
        expect(items.front().AggregatedHealthState == FABRIC_HEALTH_STATE_WARNING);
    };

    "QueryResultActivatesApplicationTypeList"_test = []
    {
        std::vector<ServiceModel::ApplicationTypeQueryResult> items;
        items.emplace_back(L"Worker", L"2.1", std::map<std::wstring, std::wstring>{},
            ServiceModel::ApplicationTypeStatus::Available, L"");
        ServiceModel::QueryResult input(std::move(items), std::make_unique<ServiceModel::PagingStatus>(L"next"));
        std::vector<std::byte> buffer;
        expect(Common::FabricSerializer::Serialize(&input, buffer).IsSuccess()) << fatal;
        ServiceModel::QueryResult restored;
        expect(Common::FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        auto paging = restored.MovePagingStatus();
        expect(paging != nullptr) << fatal;
        expect(paging->ContinuationToken == L"next");
        std::vector<ServiceModel::ApplicationTypeQueryResult> result;
        expect(restored.MoveList(result).IsSuccess()) << fatal;
        expect(eq(result.size(), 1u)) << fatal;
        expect(result.front().ApplicationTypeName == L"Worker");
        expect(result.front().ApplicationTypeVersion == L"2.1");
    };

    "QueryResultActivatesDeployedManifestList"_test = []
    {
        std::vector<ServiceModel::DeployedServiceManifestQueryResult> manifests;
        manifests.emplace_back(L"Worker", L"activation-7", L"2.1", ServiceModel::DeploymentStatus::Upgrading);
        ServiceModel::QueryResult input(std::move(manifests));
        std::vector<std::byte> buffer;
        expect(Common::FabricSerializer::Serialize(&input, buffer).IsSuccess()) << fatal;
        ServiceModel::QueryResult restored;
        expect(Common::FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        expect(restored.MoveList(manifests).IsSuccess()) << fatal;
        expect(eq(manifests.size(), 1u)) << fatal;
        expect(manifests.front().ServiceManifestName == L"Worker");
        expect(manifests.front().ServicePackageActivationId == L"activation-7");
        expect(manifests.front().ServiceManifestVersion == L"2.1");
        expect(manifests.front().DeployedServicePackageStatus == ServiceModel::DeploymentStatus::Upgrading);
    };

    "QueryResultActivatesDeletedApplicationsItem"_test = []
    {
        std::vector<std::wstring> ids{L"Worker_App1", L"Worker_App2"};
        ServiceModel::QueryResult input(std::make_unique<ServiceModel::InternalDeletedApplicationsQueryObject>(ids));
        std::vector<std::byte> buffer;
        expect(Common::FabricSerializer::Serialize(&input, buffer).IsSuccess()) << fatal;
        ServiceModel::QueryResult restored;
        expect(Common::FabricSerializer::Deserialize(restored, buffer).IsSuccess()) << fatal;
        ServiceModel::InternalDeletedApplicationsQueryObject result;
        expect(restored.MoveItem(result).IsSuccess()) << fatal;
        expect(result.ApplicationIds == ids);
    };

    "ClusterManagerServiceFromConfiguration"_test = []
    {
        auto service = ManagementSubsystem::CreateClusterManagerServiceDescription();
        expect(service.Name == *ServiceModel::SystemServiceApplicationNameHelper::InternalClusterManagerServiceName);
        expect(service.IsStateful && service.HasPersistedState);
        expect(eq(service.TargetReplicaSetSize, 1));
        expect(eq(service.MinReplicaSetSize, 1));
        expect(eq(service.Metrics.size(), 2u));
    };

    "ClusterNodeHealthThreshold"_test = []
    {
        auto policy = ManagementConfig::GetConfig().GetClusterHealthPolicy();
        HealthManager::HealthCount nodes;
        for (int i = 0; i < 18; ++i)
        {
            nodes.AddResult(FABRIC_HEALTH_STATE_OK);
        }

        expect(nodes.GetHealthState(policy.MaxPercentUnhealthyNodes) == FABRIC_HEALTH_STATE_OK);
        nodes.AddResult(FABRIC_HEALTH_STATE_ERROR);
        expect(nodes.GetHealthState(policy.MaxPercentUnhealthyNodes) == FABRIC_HEALTH_STATE_WARNING);
        nodes.AddResult(FABRIC_HEALTH_STATE_ERROR);
        expect(nodes.GetHealthState(policy.MaxPercentUnhealthyNodes) == FABRIC_HEALTH_STATE_ERROR);
    };
}
