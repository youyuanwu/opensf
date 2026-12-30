// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Management
{
    namespace ClusterManager
    {
        class ClusterManagerReplica;

        class RolloutManager : public Store::PartitionedReplicaTraceComponent<Common::TraceTaskCodes::ClusterManager>
        {
            DENY_COPY(RolloutManager);

        public:
            RolloutManager(ClusterManagerReplica const &);

            virtual ~RolloutManager();

            __declspec(property(get=get_Replica)) ClusterManagerReplica const & Replica;
            ClusterManagerReplica const & get_Replica() const { return replica_; }

            __declspec(property(get=get_IsActive)) bool IsActive;
            bool get_IsActive() const { Common::AcquireReadLock lock(stateLock_); return (state_ == RolloutManagerState::Active); }

            __declspec(property(get=get_PerfCounters)) ClusterManagerPerformanceCounters const & PerfCounters;
            ClusterManagerPerformanceCounters const & get_PerfCounters() const { return *perfCounters_; }

            Common::ErrorCode Start();
            void Stop();
            void Close();

            Common::ErrorCode Enqueue(std::shared_ptr<RolloutContext> &&);

            bool IsReconfiguration(Common::ErrorCode const &);
            static bool IsRetryable(Common::ErrorCode const &);
            static Common::TimeSpan GetOperationTimeout(RolloutContext const &);
            static Common::TimeSpan GetOperationRetry(RolloutContext const &, Common::ErrorCode const &);

            Common::ErrorCode Refresh(RolloutContext &) const;

            // Forcefully failing upgrade. It is used by application and compose now.
            void ExternallyFailUpgrade(RolloutContext const &);

        private:
            void SchedulePendingContextCheck(Common::TimeSpan const delay);
            void PendingContextCheckCallback();
            void ScheduleRecovery(Common::ErrorCode const &);
            void RecoveryCallback();
            void OnMigrateDataComplete(Common::ActivityId const &, Common::AsyncOperationSPtr const &, bool expectedCompletedSynchronously);
            void OnBaselineComplete(Common::AsyncOperationSPtr const &, bool expectedCompletedSynchronously);
            void RecoveryComplete();
            
            template <class T>
            Common::ErrorCode RecoverRolloutContexts(
                Store::StoreTransaction const &, 
                std::wstring const & type, 
                Common::ActivityId &,
                size_t & recoveryCount);

            template <class T>
            Common::ErrorCode RecoverRolloutContexts(
                Store::StoreTransaction const &, 
                std::wstring const & type, 
                Common::ActivityId &,
                size_t & recoveryCount,
                std::vector<T> & allContexts);

            void ScheduleRolloutContextProcessing(RolloutContext &, Common::TimeSpan const retryDelay);
            void PostRolloutContextProcessing(RolloutContext &);
            void ProcessRolloutContext(RolloutContext &);
            void FinishProcessingRolloutContext(RolloutContext &, Common::AsyncOperationSPtr const &, bool expectedCompletedSynchronously);

            void ProcessPendingApplicationType(ApplicationTypeContext &);
            void ProcessPendingApplication(ApplicationContext &);
            void ProcessPendingApplicationUpdate(ApplicationUpdateContext &, bool);

            void ProcessPendingComposeDeployment(ComposeDeploymentContext &);
            void ProcessPendingComposeDeploymentUpgrade(ComposeDeploymentUpgradeContext &);

            void ProcessPendingSingleInstanceDeployment(SingleInstanceDeploymentContext &);
            void ProcessPendingSingleInstanceDeploymentUpgrade(SingleInstanceDeploymentUpgradeContext &);

            void ProcessPendingService(ServiceContext &);
            void ProcessPendingApplicationUpgrade(ApplicationUpgradeContext &);
            void ProcessPendingFabricProvision(FabricProvisionContext &);
            void ProcessPendingFabricUpgrade(FabricUpgradeContext &);
            void ProcessPendingInfrastructureTask(InfrastructureTaskContext &);

            void DeletePendingApplicationType(ApplicationTypeContext &);
            void DeletePendingApplication(ApplicationContext &);
            void DeletePendingService(ServiceContext &);
            void DeletePendingComposeDeployment(ComposeDeploymentContext &);
            void DeletePendingSingleInstanceDeployment(SingleInstanceDeploymentContext &);
            void ClearPendingApplicationUpgrade(ApplicationUpgradeContext &);
            void ClearPendingComposeDeploymentUpgrade(ComposeDeploymentUpgradeContext &);
            void ClearPendingSingleInstanceDeploymentUpgrade(SingleInstanceDeploymentUpgradeContext &);

            void ProcessFailedComposeDeployment(ComposeDeploymentContext &);
            void OnProcessFailedComposeDeploymentComplete(RolloutContext &, Common::AsyncOperationSPtr const &, bool);

            void ProcessFailedSingleInstanceDeployment(SingleInstanceDeploymentContext & context);
            void OnProcessFailedSingleInstanceDeploymentComplete(RolloutContext &, Common::AsyncOperationSPtr const &, bool);
            
            void ProcessReplacingSingleInstanceDeployment(SingleInstanceDeploymentContext &);

            void ProcessUnknown(RolloutContext &);
            void ProcessCompleted(RolloutContext &);
            void ProcessFailed(RolloutContext &, RolloutStatus::Enum);
            void OnProcessFailedCommitComplete(RolloutContext &, RolloutStatus::Enum, Common::AsyncOperationSPtr const &, bool expectedCompletedSynchronously);

            void OnProcessingError(RolloutContext &, Common::ErrorCode const &);
            void OnRetryTimeoutCommitComplete(RolloutContext &, Common::AsyncOperationSPtr const &, bool expectedCompletedSynchronously);
            
            void OnUnknownContextType(RolloutContext &);

        private:
            bool TryAddActiveContextCallerHoldsLock(std::shared_ptr<RolloutContext> const &, std::shared_ptr<RolloutContext> & activeContext);
            void RemoveActiveContext(RolloutContext &);

            Common::TimerSPtr recoveryTimer_;
            Common::ExclusiveLock timerLock_;
            Common::ComponentRootSPtr replicaSPtr_;
            ClusterManagerReplica const & replica_;
            ClusterManagerPerformanceCountersSPtr perfCounters_;

            // The following is a state transition diagram for the RolloutManager.
            //
            // The Stop(), Start(), and Close() events correspond to calls on the 
            // public member functions on RolloutManager of the same name.
            //
            // [done] corresponds to completion of recovery, which occurs in the
            // private member function RecoveryCallback().
            //
            // Client requests are only accepted in the Active state.
            // 
            //             
            // ==============+===========+==========+========+========+
            // Current \ New | NotActive | Recovery | Active | Closed |
            // ==============+===========+==========+========+========+
            // NotActive     | Stop()    |  Start() |        | Close()|
            // --------------+-----------+----------+--------+--------+
            // Recovery      | Stop()    |  Start() | [done] | Close()|
            // --------------+-----------+----------+--------+--------+
            // Active        | Stop()    |  Start() |        | Close()|
            // --------------+-----------+----------+--------+--------+
            // Closed        |           |          |        | Close()|
            // --------------+-----------+----------+--------+--------+
            //
            RolloutManagerState::Enum state_;
            mutable Common::RwLock stateLock_;

            // Active contexts will keep the ClusterManagerReplica alive
            std::map<std::wstring, std::shared_ptr<RolloutContext>> activeContexts_;
            Common::ExclusiveLock contextsLock_;
        };
    }
}
