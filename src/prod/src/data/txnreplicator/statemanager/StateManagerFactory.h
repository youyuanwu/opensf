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
                /* [in] */ Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ TxnReplicator::IRuntimeFolders & runtimeFolders,
                /* [in] */ Data::Utilities::IStatefulPartition & partition,
                /* [in] */ IStateProvider2Factory & stateProviderFactory,
                /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
                /* [in] */ bool hasPersistedState,
                /* [in] */ KAllocator & allocator,
                /* [out] */ IStateManager::SPtr & stateManager);
        };
    }
}
