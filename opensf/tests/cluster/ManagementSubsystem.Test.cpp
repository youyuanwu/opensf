#include "Reliability/Failover/Failover.h"
#include "Management/Common/ManagementCommon.h"
#include "Management/ManagementSubsystem/ManagementSubsystem.h"
#include "Management/healthmanager/HealthCount.h"
#include <boost/test/unit_test.hpp>

namespace Management
{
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
