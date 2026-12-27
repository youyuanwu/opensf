#include "ServiceModel/EntityHealthTypes.h"
#include "Reliability/Failover/SubsystemTypes.h"
#include "Hosting2/HostingInterfaceTypes.h"
#include "Management/ManagementSubsystem/ManagementSubsystem.h"
#include "ServiceModel/QueryResponseTypes.h"
#include "Management/healthmanager/HealthCount.h"
#include <boost/test/unit_test.hpp>

import std;
import opensf.common.tracing;

namespace Management
{
    BOOST_AUTO_TEST_CASE(QueryResultActivatesApplicationHealthList)
    {
        std::vector<ServiceModel::ApplicationAggregatedHealthState> items;
        items.emplace_back(L"fabric:/Worker", FABRIC_HEALTH_STATE_WARNING);
        ServiceModel::QueryResult input(std::move(items));
        std::vector<::byte> buffer;
        BOOST_REQUIRE(Common::FabricSerializer::Serialize(&input, buffer).IsSuccess());
        ServiceModel::QueryResult restored;
        BOOST_REQUIRE(Common::FabricSerializer::Deserialize(restored, buffer).IsSuccess());
        BOOST_REQUIRE(restored.MoveList(items).IsSuccess());
        BOOST_REQUIRE_EQUAL(items.size(), 1u);
        BOOST_CHECK(items.front().ApplicationName == L"fabric:/Worker");
        BOOST_CHECK(items.front().AggregatedHealthState == FABRIC_HEALTH_STATE_WARNING);
    }

    BOOST_AUTO_TEST_CASE(QueryResultActivatesApplicationTypeList)
    {
        std::vector<ServiceModel::ApplicationTypeQueryResult> items;
        items.emplace_back(L"Worker", L"2.1", std::map<std::wstring, std::wstring>{},
            ServiceModel::ApplicationTypeStatus::Available, L"");
        ServiceModel::QueryResult input(std::move(items), std::make_unique<ServiceModel::PagingStatus>(L"next"));
        std::vector<::byte> buffer;
        BOOST_REQUIRE(Common::FabricSerializer::Serialize(&input, buffer).IsSuccess());
        ServiceModel::QueryResult restored;
        BOOST_REQUIRE(Common::FabricSerializer::Deserialize(restored, buffer).IsSuccess());
        auto paging = restored.MovePagingStatus();
        BOOST_REQUIRE(paging != nullptr);
        BOOST_CHECK(paging->ContinuationToken == L"next");
        std::vector<ServiceModel::ApplicationTypeQueryResult> result;
        BOOST_REQUIRE(restored.MoveList(result).IsSuccess());
        BOOST_REQUIRE_EQUAL(result.size(), 1u);
        BOOST_CHECK(result.front().ApplicationTypeName == L"Worker");
        BOOST_CHECK(result.front().ApplicationTypeVersion == L"2.1");
    }

    BOOST_AUTO_TEST_CASE(QueryResultActivatesDeployedManifestList)
    {
        std::vector<ServiceModel::DeployedServiceManifestQueryResult> manifests;
        manifests.emplace_back(L"Worker", L"activation-7", L"2.1", ServiceModel::DeploymentStatus::Upgrading);
        ServiceModel::QueryResult input(std::move(manifests));
        std::vector<::byte> buffer;
        BOOST_REQUIRE(Common::FabricSerializer::Serialize(&input, buffer).IsSuccess());
        ServiceModel::QueryResult restored;
        BOOST_REQUIRE(Common::FabricSerializer::Deserialize(restored, buffer).IsSuccess());
        BOOST_REQUIRE(restored.MoveList(manifests).IsSuccess());
        BOOST_REQUIRE_EQUAL(manifests.size(), 1u);
        BOOST_CHECK(manifests.front().ServiceManifestName == L"Worker");
        BOOST_CHECK(manifests.front().ServicePackageActivationId == L"activation-7");
        BOOST_CHECK(manifests.front().ServiceManifestVersion == L"2.1");
        BOOST_CHECK(manifests.front().DeployedServicePackageStatus == ServiceModel::DeploymentStatus::Upgrading);
    }

    BOOST_AUTO_TEST_CASE(QueryResultActivatesDeletedApplicationsItem)
    {
        std::vector<std::wstring> ids{L"Worker_App1", L"Worker_App2"};
        ServiceModel::QueryResult input(std::make_unique<ServiceModel::InternalDeletedApplicationsQueryObject>(ids));
        std::vector<::byte> buffer;
        BOOST_REQUIRE(Common::FabricSerializer::Serialize(&input, buffer).IsSuccess());
        ServiceModel::QueryResult restored;
        BOOST_REQUIRE(Common::FabricSerializer::Deserialize(restored, buffer).IsSuccess());
        ServiceModel::InternalDeletedApplicationsQueryObject result;
        BOOST_REQUIRE(restored.MoveItem(result).IsSuccess());
        BOOST_CHECK(result.ApplicationIds == ids);
    }

    BOOST_AUTO_TEST_CASE(ClusterManagerServiceFromConfiguration)
    {
        auto service = ManagementSubsystem::CreateClusterManagerServiceDescription();
        BOOST_CHECK(service.Name == *ServiceModel::SystemServiceApplicationNameHelper::InternalClusterManagerServiceName);
        BOOST_CHECK(service.IsStateful && service.HasPersistedState);
        BOOST_CHECK_EQUAL(service.TargetReplicaSetSize, 1);
        BOOST_CHECK_EQUAL(service.MinReplicaSetSize, 1);
        BOOST_CHECK_EQUAL(service.Metrics.size(), 2u);
    }

    BOOST_AUTO_TEST_CASE(ClusterNodeHealthThreshold)
    {
        auto policy = ManagementConfig::GetConfig().GetClusterHealthPolicy();
        HealthManager::HealthCount nodes;
        for (int i = 0; i < 18; ++i)
        {
            nodes.AddResult(FABRIC_HEALTH_STATE_OK);
        }

        BOOST_CHECK(nodes.GetHealthState(policy.MaxPercentUnhealthyNodes) == FABRIC_HEALTH_STATE_OK);
        nodes.AddResult(FABRIC_HEALTH_STATE_ERROR);
        BOOST_CHECK(nodes.GetHealthState(policy.MaxPercentUnhealthyNodes) == FABRIC_HEALTH_STATE_WARNING);
        nodes.AddResult(FABRIC_HEALTH_STATE_ERROR);
        BOOST_CHECK(nodes.GetHealthState(policy.MaxPercentUnhealthyNodes) == FABRIC_HEALTH_STATE_ERROR);
    }
}
