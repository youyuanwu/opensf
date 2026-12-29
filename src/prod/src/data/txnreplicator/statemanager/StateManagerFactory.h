// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        class Factory
        {
        public:
            static ktl::StatusCode Create(
                Utilities::PartitionedReplicaId const & traceId,
                TxnReplicator::IRuntimeFolders & runtimeFolders,
                Data::Utilities::IStatefulPartition & partition,
                IStateProvider2Factory & stateProviderFactory,
                TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                bool hasPersistedState,
                KAllocator & allocator,
                IStateManager::SPtr & stateManager);
        };
    }
}
