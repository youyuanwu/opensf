// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    //
    // Entry point to the replicator from failover subsystem and user service
    //
    class ComTransactionalReplicatorFactory
        : public Common::RootedObject
        , public ITransactionalReplicatorFactory
    {
    public:

        ComTransactionalReplicatorFactory(Common::ComponentRoot const & root);
        ComTransactionalReplicatorFactory(TransactionalReplicatorFactoryConstructorParameters & parameters);
        virtual ~ComTransactionalReplicatorFactory();

        HRESULT CreateReplicator(
            FABRIC_REPLICA_ID replicaId,
            Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            IFabricStatefulServicePartition * partition,
            FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            IFabricCodePackageActivationContext & codePackage,
            BOOLEAN hasPersistedState,
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            IFabricStateProvider2Factory * factory,
            IFabricDataLossHandler * userDataLossHandler,
            IFabricPrimaryReplicator ** primaryReplicator,
            PHANDLE transactionalReplicatorHandle) override;

        HRESULT CreateReplicator(
            FABRIC_REPLICA_ID replicaId,
            Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            IFabricStatefulServicePartition * partition,
            FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            IFabricTransactionalReplicatorRuntimeConfigurations * runtimeConfigurations,
            BOOLEAN hasPersistedState,
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            IFabricStateProvider2Factory * factory,
            IFabricDataLossHandler * userDataLossHandler,
            IFabricPrimaryReplicator ** primaryReplicator,
            PHANDLE transactionalReplicatorHandle) override;

        Common::ErrorCode Open(
            KtlSystem & ktlSystem,
            Data::Log::LogManager & logManager) override;
 
    protected:
        virtual Common::ErrorCode OnOpen();
        virtual Common::ErrorCode OnClose();
        virtual void OnAbort();

    private:

        HRESULT CreateReplicatorPrivate(
            FABRIC_REPLICA_ID replicaId,
            Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            IFabricStatefulServicePartition * partition,
            FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            IRuntimeFolders & runtimeFolders,
            BOOLEAN hasPersistedState,
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            IFabricStateProvider2Factory * factory,
            IFabricDataLossHandler * userDataLossHandler,
            TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            IFabricPrimaryReplicator ** primaryReplicator,
            PHANDLE transactionalReplicatorHandle);

        KtlSystem * ktlSystem_;
        Data::Log::LogManager::SPtr logManager_;
    };
}
