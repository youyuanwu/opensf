// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/Win32Types.h"

struct IFabricCodePackageActivationContext;
struct IFabricDataLossHandler;
struct IFabricPrimaryReplicator;
struct IFabricStatefulServicePartition;
struct IFabricStateProvider2Factory;
struct IFabricTransactionalReplicatorRuntimeConfigurations;

namespace TxnReplicator
{
    class ITransactionalReplicatorFactory
        : public Common::FabricComponent
    {
        DENY_COPY(ITransactionalReplicatorFactory)

    public:

        ITransactionalReplicatorFactory();

        virtual Common::SfResult CreateReplicator(
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            /* [in] */ IFabricStatefulServicePartition * partition,
            /* [in][optional] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            /* [in][optional] */ TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            /* [in][optional] */ KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            /* [in] */ IFabricCodePackageActivationContext & codePackage,
            /* [in] */ std::uint8_t hasPersistedState,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            /* [in] */ IFabricStateProvider2Factory * factory,
            /* [in] */ IFabricDataLossHandler * userDataLossHandler,
            /* [out] */ IFabricPrimaryReplicator ** primaryReplicator,
            /* [out] */ void ** transactionalReplicatorHandle) = 0;

        virtual Common::SfResult CreateReplicator(
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            /* [in] */ IFabricStatefulServicePartition * partition,
            /* [in][optional] */ FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            /* [in][optional] */ TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            /* [in][optional] */ KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            /* [in] */ IFabricTransactionalReplicatorRuntimeConfigurations * runtimeConfigurations,
            /* [in] */ std::uint8_t hasPersistedState,
            /* [in] */ Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            /* [in] */ IFabricStateProvider2Factory * factory,
            /* [in] */ IFabricDataLossHandler * userDataLossHandler,
            /* [out] */ IFabricPrimaryReplicator ** primaryReplicator,
            /* [out] */ void ** transactionalReplicatorHandle) = 0;

        virtual Common::ErrorCode Open(/* [in] */ KtlSystem & ktlSystem, /* [in] */ Data::Log::LogManager & logManager) = 0;

        virtual ~ITransactionalReplicatorFactory();
    };
}
