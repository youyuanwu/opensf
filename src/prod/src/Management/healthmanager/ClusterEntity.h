// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Management
{
    namespace HealthManager
    {
        class ClusterEntity
            : public HealthEntity
            , public std::enable_shared_from_this<ClusterEntity>
        {
            DENY_COPY(ClusterEntity);

        public:
            ClusterEntity(
                AttributesStoreDataSPtr && attributes,
                /* [in] */ HealthManagerReplica & healthManagerReplica,
                HealthEntityState::Enum entityState);

            virtual ~ClusterEntity();

            virtual HealthEntityKind::Enum get_EntityKind() const override { return HealthEntityKind::Cluster; }

            __declspec (property(get = get_EntityId)) ClusterHealthId const & EntityId;
            ClusterHealthId const & get_EntityId() const { return *Constants::StoreType_ClusterTypeString; }

            Common::ErrorCode GetClusterUpgradeSnapshot(
                Common::ActivityId const & activityId,
                /* [in][out] */ ClusterUpgradeStateSnapshot & snapshot);

            Common::ErrorCode AppendToClusterUpgradeSnapshot(
                Common::ActivityId const & activityId,
                std::vector<std::wstring> const & upgradeDomains,
                /* [in][out] */ ClusterUpgradeStateSnapshot & snapshot);

            // Called by CM during cluster upgrades
            Common::ErrorCode EvaluateHealth(
                Common::ActivityId const & activityId,
                std::vector<std::wstring> const & upgradeDomains,
                ServiceModel::ClusterHealthPolicySPtr const & policy,
                ServiceModel::ClusterUpgradeHealthPolicySPtr const & upgradePolicy,
                ServiceModel::ApplicationHealthPolicyMapSPtr const & applicationHealthPolicies,
                ClusterUpgradeStateSnapshot const & baseline,
                /* [in][out] */ FABRIC_HEALTH_STATE & aggregatedHealthState,
                /* [in][out] */ ServiceModel::HealthEvaluationList & unhealthyEvaluations,
                /* [in][out] */ std::vector<std::wstring> & applicationsWithoutAppType);

            Common::ErrorCode GetClusterHealthPolicy(
                /* [in][out] */ ServiceModel::ClusterHealthPolicySPtr & healthPolicy);

            // Called by CM through IHealthAggregator. Used to update the policies in preparation for upgrade.
            // The policies are used for cluster evaluation on queries and upgrade health checking during upgrade.
            Common::AsyncOperationSPtr BeginUpdateClusterHealthPolicy(
                Common::ActivityId const & activityId,
                ServiceModel::ClusterHealthPolicySPtr const & healthPolicy,
                ServiceModel::ClusterUpgradeHealthPolicySPtr const & upgradeHealthPolicy,
                ServiceModel::ApplicationHealthPolicyMapSPtr const & applicationHealthPolicies,
                Common::TimeSpan const timeout,
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent);
            Common::ErrorCode EndUpdateClusterHealthPolicy(
                Common::AsyncOperationSPtr const & operation);

            Common::ErrorCode Close() override;

            HEALTH_ENTITY_TEMPLATED_METHODS_DECLARATIONS( ClusterAttributesStoreData )

        protected:
            virtual Common::ErrorCode UpdateContextHealthPoliciesCallerHoldsLock(
                /* [in][out] */ QueryRequestContext & context) override;

            virtual Common::ErrorCode SetDetailQueryResult(
                /* [in][out] */ QueryRequestContext & context,
                FABRIC_HEALTH_STATE entityEventsState,
                std::vector<ServiceModel::HealthEvent> && queryEvents,
                ServiceModel::HealthEvaluationList && unhealthyEvaluations) override;

            virtual Common::ErrorCode SetChildrenAggregatedHealthQueryResult(
                /* [in][out] */ QueryRequestContext & context) override;

            bool CleanupChildren();

        private:
            class UpdateClusterHealthPolicyAsyncOperation;

            static bool CanIgnoreChildEvaluationError(Common::ErrorCode const & error);

            Common::ErrorCode GetClusterAndApplicationHealthPoliciesIfNotSet(
                /* [in][out] */ ServiceModel::ClusterHealthPolicySPtr & healthPolicy,
                /* [in][out] */ ServiceModel::ApplicationHealthPolicyMapSPtr & applicationHealthPolicies);

            Common::ErrorCode GetClusterUpgradeHealthPolicy(
                /* [in][out] */ ServiceModel::ClusterUpgradeHealthPolicySPtr & upgradeHealthPolicy);

            Common::ErrorCode GetNodesAggregatedHealthStates(
                /* [in][out] */ QueryRequestContext & context);

            Common::ErrorCode EvaluateNodesForClusterUpgrade(
                Common::ActivityId const & activityId,
                ServiceModel::ClusterHealthPolicy const & healthPolicy,
                ServiceModel::ClusterUpgradeHealthPolicySPtr const & upgradeHealthPolicy,
                std::vector<std::wstring> const & upgradeDomains,
                ClusterUpgradeStateSnapshot const & baseline,
                /* [in][out] */ FABRIC_HEALTH_STATE & aggregatedHealthState,
                /* [in][out] */ ServiceModel::HealthEvaluationList & unhealthyEvaluations);

            Common::ErrorCode EvaluateNodeChunks(
                Common::ActivityId const & activityId,
                ServiceModel::ClusterHealthPolicy const & healthPolicy,
                ServiceModel::NodeHealthStateFilterList const & nodeFilters,
                /* [in][out] */ FABRIC_HEALTH_STATE & aggregatedHealthState,
                /* [in][out] */ ServiceModel::NodeHealthStateChunkList & childrenHealthStates);

            Common::ErrorCode EvaluateNodes(
                Common::ActivityId const & activityId,
                ServiceModel::ClusterHealthPolicy const & healthPolicy,
                ServiceModel::NodeHealthStatesFilterUPtr const & nodesFilter,
                HealthStatisticsUPtr const & healthStats,
                /* [in][out] */ FABRIC_HEALTH_STATE & aggregatedHealthState,
                /* [in][out] */ ServiceModel::HealthEvaluationList & unhealthyEvaluations,
                /* [in][out] */ ServiceModel::NodeAggregatedHealthStateList & childrenHealthStates);

            Common::ErrorCode EvaluateApplicationsForClusterUpgrade(
                Common::ActivityId const & activityId,
                ServiceModel::ClusterHealthPolicy const & healthPolicy,
                ServiceModel::ApplicationHealthPolicyMap const & applicationHealthPolicies,
                std::vector<std::wstring> const & upgradeDomains,
                /* [in][out] */ FABRIC_HEALTH_STATE & aggregatedHealthState,
                /* [in][out] */ ServiceModel::HealthEvaluationList & unhealthyEvaluations,
                /* [in][out] */ std::vector<std::wstring> & applicationsWithoutAppType);

            Common::ErrorCode EvaluateApplicationChunks(
                Common::ActivityId const & activityId,
                ServiceModel::ClusterHealthPolicy const & healthPolicy,
                ServiceModel::ApplicationHealthPolicyMap const & applicationHealthPolicies,
                ServiceModel::ApplicationHealthStateFilterList const & applicationFilters,
                /* [in][out] */ FABRIC_HEALTH_STATE & aggregatedHealthState,
                /* [in][out] */ ServiceModel::ApplicationHealthStateChunkList & childrenHealthStates);

            Common::ErrorCode EvaluateApplications(
                Common::ActivityId const & activityId,
                ServiceModel::ClusterHealthPolicy const & healthPolicy,
                ServiceModel::ApplicationHealthPolicyMap const & applicationHealthPolicies,
                ServiceModel::ApplicationHealthStatesFilterUPtr const & applicationsFilter,
                HealthStatisticsUPtr const & healthStats,
                ServiceModel::ClusterHealthStatisticsFilterUPtr const & healthStatsFilter,
                /* [in][out] */ FABRIC_HEALTH_STATE & aggregatedHealthState,
                /* [in][out] */ ServiceModel::HealthEvaluationList & unhealthyEvaluations,
                /* [in][out] */ ServiceModel::ApplicationAggregatedHealthStateList & childrenHealthStates);

            Common::ErrorCode ComputeApplicationsHealth(
                Common::ActivityId const & activityId,
                ServiceModel::HealthEvaluationList && systemAppUnhealthyChildren,
                /* [in][out] */ FABRIC_HEALTH_STATE & aggregatedHealthState,
                /* [in] */ GroupHealthStateCount & applicationsHealthCount,
                /* [in] */ std::map<std::wstring, GroupHealthStateCount> & appsPerAppType,
                /* [in][out] */ ServiceModel::HealthEvaluationList & unhealthyEvaluations);

            Common::ErrorCode ComputeDetailQueryResult(
                /* [in][out] */ QueryRequestContext & context,
                FABRIC_HEALTH_STATE entityEventsState,
                std::vector<ServiceModel::HealthEvent> && queryEvents,
                ServiceModel::HealthEvaluationList && unhealthyEvaluations);

            Common::ErrorCode ComputeQueryEntityHealthStateChunkResult(
                /* [in][out] */ QueryRequestContext & context,
                FABRIC_HEALTH_STATE entityEventsState);

            Common::ErrorCode GetApplicationsAggregatedHealthStates(
                /* [in][out] */ QueryRequestContext & context);

            // Get application aggregated health state and unhealthy evaluations
            Common::ErrorCode GetApplicationUnhealthyEvaluations(
                QueryRequestContext & context);

            Common::ErrorCode GetDeployedApplicationsOnNodeAggregatedHealthStates(
                /* [in][out] */ QueryRequestContext & context);

            void HealthStatsTimerCallback();

            // Disables the caching of the partial cluster health.
            // Returns true if it was previously enabled, false otherwise.
            bool DisableCachedEntityStats();

            struct CachedClusterHealth;
            using CachedClusterHealthSPtr = std::shared_ptr<CachedClusterHealth>;
            Common::ErrorCode ComputeClusterHealthWithoutEvents(
                bool canCache,
                Common::ActivityId const & activityId,
                ServiceModel::ClusterHealthPolicy const & healthPolicy,
                ServiceModel::ApplicationHealthPolicyMap const & applicationHealthPolicies,
                ServiceModel::NodeHealthStatesFilterUPtr const & nodesFilter,
                ServiceModel::ApplicationHealthStatesFilterUPtr const & applicationsFilter,
                ServiceModel::ClusterHealthStatisticsFilterUPtr const & healthStatsFilter,
                /* [in][out] */ ServiceModel::NodeAggregatedHealthStateList & nodeHealthStates,
                /* [in][out] */ ServiceModel::ApplicationAggregatedHealthStateList & applicationHealthStates,
                /* [in][out] */ CachedClusterHealthSPtr & partialClusterHealth,
                /* [in][out] */ bool & cached,
                /* [in][out] */ Common::TimeSpan & elapsed);

        private:
            // Flag set when the result of previous query that respects caching restrictions is cached.
            // If set, queries that respect caching restrictions can return the result immediately.
            Common::atomic_bool useCachedStats_;

            // Timer that runs periodically to get the cluster statistics.
            Common::TimerSPtr statsTimer_;

            struct CachedClusterHealth
            {
            public:
                FABRIC_HEALTH_STATE AggregatedHealthState;
                // Health evaluations without description
                ServiceModel::HealthEvaluationList UnhealthyEvaluation;
                HealthStatisticsUPtr HealthStats;
            };
            CachedClusterHealthSPtr cachedClusterHealth_;

            MUTABLE_RWLOCK(ClusterEntityStats, statsLock_);
        };
    }
}
