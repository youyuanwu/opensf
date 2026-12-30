// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ComReplicatorTypes.h"
#include "ReplicaInformation.h"
#include "ComReplicator.BuildIdleReplicaOperation.h"

import std;
import opensf.common.tracing;
import opensf.replication.engine;

namespace Reliability
{
    namespace ReplicationComponent 
    {

    using namespace Common;

    ComReplicator::BuildIdleReplicaOperation::BuildIdleReplicaOperation(
        Replicator & replicator, 
        FABRIC_REPLICA_INFORMATION const * idleReplica)
        : ComReplicator::BaseOperation(replicator),
          replica_(idleReplica)
    {
    }

    HRESULT ComReplicator::BuildIdleReplicaOperation::End(
        /* [in] */ IFabricAsyncOperationContext * context)
    {
        if (context == NULL) { return E_POINTER; }
        ComPointer<BuildIdleReplicaOperation> asyncOperation(
            context, CLSID_ComReplicator_BuildIdleReplicaOperation);
        HRESULT hr = asyncOperation->ComReplicator::BaseOperation::End();
        if (FAILED(hr)) { return hr; }

        return asyncOperation->Result;
    }

    void ComReplicator::BuildIdleReplicaOperation::OnStart(
        Common::AsyncOperationSPtr const & proxySPtr)
    {
        auto inner = this->ReplicatorEngine.BeginBuildReplica(
            replica_,
            [this](AsyncOperationSPtr const & asyncOperation) { this->BuildIdleReplicaCallback(asyncOperation); },
            proxySPtr);

        if (inner->get_CompletedSynchronously())
        {
            this->FinishBuildIdleReplica(inner);
        }
    }

    void ComReplicator::BuildIdleReplicaOperation::BuildIdleReplicaCallback(
        AsyncOperationSPtr const & asyncOperation)
    {
        if (!asyncOperation->get_CompletedSynchronously())
        {
            this->FinishBuildIdleReplica(asyncOperation);
        }
    }

    void ComReplicator::BuildIdleReplicaOperation::FinishBuildIdleReplica(
        AsyncOperationSPtr const & asyncOperation)
    {
        auto error = this->ReplicatorEngine.EndBuildReplica(asyncOperation);
        this->TryComplete(asyncOperation->get_State(), error.ToHResult());
    }

    } // end namespace ReplicationComponent
} // end namespace Reliability
