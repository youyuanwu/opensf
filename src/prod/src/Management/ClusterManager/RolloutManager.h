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

            Common::ErrorCode Refresh(/* [in] */ RolloutContext &) const;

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
                /* [in][out] */ Common::ActivityId &,
                /* [out] */ size_t & recoveryCount);

            template <class T>
            Common::ErrorCode RecoverRolloutContexts(
                Store::StoreTransaction const &, 
                std::wstring const & type, 
                /* [in][out] */ Common::ActivityId &,
                /* [out] */ size_t & recoveryCount,
                /* [out] */ std::vector<T> & allContexts);

            void ScheduleRolloutContextProcessing(/* [in] */ RolloutContext &, Common::TimeSpan const retryDelay);
            void PostRolloutContextProcessing(/* [in] */ RolloutContext &);
            void ProcessRolloutContext(/* [in] */ RolloutContext &);
            void FinishProcessingRolloutContext(/* [in] */ RolloutContext &, Common::AsyncOperationSPtr const &, bool expectedCompletedSynchronously);

            void ProcessPendingApplicationType(/* [in] */ ApplicationTypeContext &);
            void ProcessPendingApplication(/* [in] */ ApplicationContext &);
            void ProcessPendingApplicationUpdate(/* [in] */ ApplicationUpdateContext &, bool);

            void ProcessPendingComposeDeployment(/* [in] */ ComposeDeploymentContext &);
            void ProcessPendingComposeDeploymentUpgrade(/* [in] */ ComposeDeploymentUpgradeContext &);

            void ProcessPendingSingleInstanceDeployment(/* [in] */ SingleInstanceDeploymentContext &);
            void ProcessPendingSingleInstanceDeploymentUpgrade(/* [in] */ SingleInstanceDeploymentUpgradeContext &);

            void ProcessPendingService(/* [in] */ ServiceContext &);
            void ProcessPendingApplicationUpgrade(/* [in] */ ApplicationUpgradeContext &);
            void ProcessPendingFabricProvision(/* [in] */ FabricProvisionContext &);
            void ProcessPendingFabricUpgrade(/* [in] */ FabricUpgradeContext &);
            void ProcessPendingInfrastructureTask(/* [in] */ InfrastructureTaskContext &);

            void DeletePendingApplicationType(/* [in] */ ApplicationTypeContext &);
            void DeletePendingApplication(/* [in] */ ApplicationContext &);
            void DeletePendingService(/* [in] */ ServiceContext &);
            void DeletePendingComposeDeployment(/* [in] */ ComposeDeploymentContext &);
            void DeletePendingSingleInstanceDeployment(/* [in] */ SingleInstanceDeploymentContext &);
            void ClearPendingApplicationUpgrade(/* [in] */ ApplicationUpgradeContext &);
            void ClearPendingComposeDeploymentUpgrade(/* [in] */ ComposeDeploymentUpgradeContext &);
            void ClearPendingSingleInstanceDeploymentUpgrade(/* [in] */ SingleInstanceDeploymentUpgradeContext &);

            void ProcessFailedComposeDeployment(/* [in] */ ComposeDeploymentContext &);
            void OnProcessFailedComposeDeploymentComplete(/* [in] */ RolloutContext &, Common::AsyncOperationSPtr const &, bool);

            void ProcessFailedSingleInstanceDeployment(/* [in] */ SingleInstanceDeploymentContext & context);
            void OnProcessFailedSingleInstanceDeploymentComplete(/* [in] */ RolloutContext &, Common::AsyncOperationSPtr const &, bool);
            
            void ProcessReplacingSingleInstanceDeployment(/* [in] */ SingleInstanceDeploymentContext &);

            void ProcessUnknown(/* [in] */ RolloutContext &);
            void ProcessCompleted(/* [in] */ RolloutContext &);
            void ProcessFailed(/* [in] */ RolloutContext &, RolloutStatus::Enum);
            void OnProcessFailedCommitComplete(/* [in] */ RolloutContext &, RolloutStatus::Enum, Common::AsyncOperationSPtr const &, bool expectedCompletedSynchronously);

            void OnProcessingError(/* [in] */ RolloutContext &, Common::ErrorCode const &);
            void OnRetryTimeoutCommitComplete(/* [in] */ RolloutContext &, Common::AsyncOperationSPtr const &, bool expectedCompletedSynchronously);
            
            void OnUnknownContextType(/* [in] */ RolloutContext &);

        private:
            bool TryAddActiveContextCallerHoldsLock(std::shared_ptr<RolloutContext> const &, /* [out] */ std::shared_ptr<RolloutContext> & activeContext);
            void RemoveActiveContext(/* [in] */ RolloutContext &);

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
