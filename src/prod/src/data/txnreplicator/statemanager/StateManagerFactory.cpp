// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ManagerTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::Utilities;
using namespace Data::StateManager;

ktl::StatusCode Factory::Create(
    /* [in] */ PartitionedReplicaId const & traceId,
    /* [in] */ TxnReplicator::IRuntimeFolders & runtimeFolders,
    /* [in] */ IStatefulPartition & partition,
    /* [in] */ IStateProvider2Factory & stateProviderFactory,
    /* [in] */ TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
    /* [in] */ bool hasPersistedState,
    /* [in] */ KAllocator & allocator,
    /* [out] */ IStateManager::SPtr & stateManager)
{
    StateManager::SPtr tmpStateManager = nullptr;
    ktl::StatusCode status = StateManager::Create(
        traceId, 
        runtimeFolders, 
        partition, 
        stateProviderFactory, 
        transactionalReplicatorConfig,
        hasPersistedState,
        allocator, 
        tmpStateManager);

    if (ktl::status::succeeded(status))
    {
        stateManager = tmpStateManager.RawPtr();
    }

    return status;
}
