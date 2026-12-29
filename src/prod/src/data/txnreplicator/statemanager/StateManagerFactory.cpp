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
    PartitionedReplicaId const & traceId,
    TxnReplicator::IRuntimeFolders & runtimeFolders,
    IStatefulPartition & partition,
    IStateProvider2Factory & stateProviderFactory,
    TxnReplicator::TRInternalSettingsSPtr const & transactionalReplicatorConfig,
    bool hasPersistedState,
    KAllocator & allocator,
    IStateManager::SPtr & stateManager)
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
