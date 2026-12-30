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
            FABRIC_REPLICA_ID replicaId,
            Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            IFabricStatefulServicePartition * partition,
            FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            IFabricCodePackageActivationContext & codePackage,
            std::uint8_t hasPersistedState,
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            IFabricStateProvider2Factory * factory,
            IFabricDataLossHandler * userDataLossHandler,
            IFabricPrimaryReplicator ** primaryReplicator,
            void ** transactionalReplicatorHandle) = 0;

        virtual Common::SfResult CreateReplicator(
            FABRIC_REPLICA_ID replicaId,
            Reliability::ReplicationComponent::IReplicatorFactory & replicatorFactory,
            IFabricStatefulServicePartition * partition,
            FABRIC_REPLICATOR_SETTINGS const * replicatorSettings,
            TRANSACTIONAL_REPLICATOR_SETTINGS const * transactionalReplicatorSettings,
            KTLLOGGER_SHARED_LOG_SETTINGS const * ktlloggerSharedSettings,
            IFabricTransactionalReplicatorRuntimeConfigurations * runtimeConfigurations,
            std::uint8_t hasPersistedState,
            Reliability::ReplicationComponent::IReplicatorHealthClientSPtr && healthClient,
            IFabricStateProvider2Factory * factory,
            IFabricDataLossHandler * userDataLossHandler,
            IFabricPrimaryReplicator ** primaryReplicator,
            void ** transactionalReplicatorHandle) = 0;

        virtual Common::ErrorCode Open(KtlSystem & ktlSystem, Data::Log::LogManager & logManager) = 0;

        virtual ~ITransactionalReplicatorFactory();
    };
}
