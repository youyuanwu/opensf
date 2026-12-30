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
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            /* [in] */ IFabricStatefulServicePartition * partition,
            /* [in][optional] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            /* [in][optional] */ TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            /* [in][optional] */ KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            /* [in] */ IFabricCodePackageActivationContext & codePackage,
            /* [in] */ BOOLEAN hasPersistedState,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            /* [in] */ IFabricStateProvider2Factory * factory,
            /* [in] */ IFabricDataLossHandler * userDataLossHandler,
            /* [out] */ IFabricPrimaryReplicator ** primaryReplicator,
            /* [out] */ PHANDLE transactionalReplicatorHandle) override;

        HRESULT CreateReplicator(
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            /* [in] */ IFabricStatefulServicePartition * partition,
            /* [in][optional] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            /* [in][optional] */ TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            /* [in][optional] */ KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            /* [in] */ IFabricTransactionalReplicatorRuntimeConfigurations * runtimeConfigurations,
            /* [in] */ BOOLEAN hasPersistedState,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            /* [in] */ IFabricStateProvider2Factory * factory,
            /* [in] */ IFabricDataLossHandler * userDataLossHandler,
            /* [out] */ IFabricPrimaryReplicator ** primaryReplicator,
            /* [out] */ PHANDLE transactionalReplicatorHandle) override;

        Common::ErrorCode Open(
            /* [in] */ KtlSystem & ktlSystem,
            /* [in] */ Data::Log::LogManager & logManager) override;
 
    protected:
        virtual Common::ErrorCode OnOpen();
        virtual Common::ErrorCode OnClose();
        virtual void OnAbort();

    private:

        HRESULT CreateReplicatorPrivate(
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            /* [in] */ IFabricStatefulServicePartition * partition,
            /* [in][optional] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            /* [in] */ IRuntimeFolders & runtimeFolders,
            /* [in] */ BOOLEAN hasPersistedState,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            /* [in] */ IFabricStateProvider2Factory * factory,
            /* [in] */ IFabricDataLossHandler * userDataLossHandler,
            /* [in][optional] */ TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            /* [in][optional] */ KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            /* [out] */ IFabricPrimaryReplicator ** primaryReplicator,
            /* [out] */ PHANDLE transactionalReplicatorHandle);

        KtlSystem * ktlSystem_;
        Data::Log::LogManager::SPtr logManager_;
    };
}
