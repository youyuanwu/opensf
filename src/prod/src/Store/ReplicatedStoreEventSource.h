// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Store
{
    class PartitionedReplicaId;
    class ReplicaActivityId;
    namespace CopyType { class Trace; }
    namespace ReplicatedStoreEvent { class Trace; }
    namespace ReplicatedStoreState { class Trace; }
    namespace ReplicationOperationType { class Trace; }

    class ReplicatedStoreEventSource
    {
    public:
        ReplicatedStoreEventSource();
        bool dummyMember;

        DECLARE_STRUCTURED_TRACE( QueueEvent, Store::PartitionedReplicaId, ReplicatedStoreEvent::Trace )
        DECLARE_STRUCTURED_TRACE( ProcessEvent, Store::PartitionedReplicaId, ReplicatedStoreEvent::Trace )
        DECLARE_STRUCTURED_TRACE( StateChangeInfo, Store::PartitionedReplicaId, ReplicatedStoreState::Trace, ReplicatedStoreState::Trace )
        DECLARE_STRUCTURED_TRACE( StateChangeNoise, Store::PartitionedReplicaId, ReplicatedStoreState::Trace, ReplicatedStoreState::Trace )
        DECLARE_STRUCTURED_TRACE( IncrementTransaction, Store::PartitionedReplicaId, int )
        DECLARE_STRUCTURED_TRACE( DecrementTransaction, Store::PartitionedReplicaId, int )

        DECLARE_STRUCTURED_TRACE( OperationComplete, Store::ReplicaActivityId, LONGLONG, LONGLONG )

        DECLARE_STRUCTURED_TRACE( SecondaryDummyCommit, Store::PartitionedReplicaId, LONGLONG, LONGLONG )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpOperation, Store::PartitionedReplicaId )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpedCopy, Store::PartitionedReplicaId, LONGLONG, uint64, uint64, bool, CopyType::Trace )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpedReplication, Store::PartitionedReplicaId, LONGLONG, LONGLONG, uint64, uint64, bool, Common::Guid )
        DECLARE_STRUCTURED_TRACE( SecondaryApply, Store::PartitionedReplicaId, ReplicationOperationType::Trace, std::wstring, std::wstring, LONGLONG, LONGLONG )
        DECLARE_STRUCTURED_TRACE( SecondaryCommitFast, Store::PartitionedReplicaId, LONGLONG, int64 )
        DECLARE_STRUCTURED_TRACE( SecondaryCommitSlow, Store::PartitionedReplicaId, LONGLONG, int64 )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpCtor, uint64 )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpDtor, uint64 )

        DECLARE_STRUCTURED_TRACE( PrimaryComReplAsyncCtor, uint64 )
        DECLARE_STRUCTURED_TRACE( PrimaryComReplAsyncDtor, uint64 )
        DECLARE_STRUCTURED_TRACE( PrimaryReplAsyncCtor, Store::ReplicaActivityId, uint64 )
        DECLARE_STRUCTURED_TRACE( PrimaryReplAsyncDtor, Store::ReplicaActivityId, uint64 )
        DECLARE_STRUCTURED_TRACE( PrimaryDummyCommit, Store::PartitionedReplicaId, LONGLONG, LONGLONG, LONGLONG )
        DECLARE_STRUCTURED_TRACE( PrimaryUpdateLsn, Store::PartitionedReplicaId, LONGLONG )
        DECLARE_STRUCTURED_TRACE( PrimaryCommitFast, Store::PartitionedReplicaId, LONGLONG, int64 )
        DECLARE_STRUCTURED_TRACE( PrimaryCommitSlow, Store::PartitionedReplicaId, LONGLONG, int64 )
        DECLARE_STRUCTURED_TRACE( PrimaryCommitReadOnly, Store::ReplicaActivityId )
        DECLARE_STRUCTURED_TRACE( PrimaryReplicating, Store::ReplicaActivityId, uint64, uint64, uint64, uint64, Common::Guid, uint64 )
        DECLARE_STRUCTURED_TRACE( PrimaryReplicationComplete, Store::ReplicaActivityId, Common::ErrorCodeValue::Trace, bool )
        DECLARE_STRUCTURED_TRACE( PrimaryReplicationTimeout, Store::ReplicaActivityId, LONGLONG )
        DECLARE_STRUCTURED_TRACE( PrimarySkipFlush, Store::PartitionedReplicaId, LONGLONG )
        DECLARE_STRUCTURED_TRACE( PrimaryFlushCommits, Store::PartitionedReplicaId, LONGLONG, LONGLONG, LONGLONG )

        DECLARE_STRUCTURED_TRACE( NotifyReplication, Store::PartitionedReplicaId, uint64, LONGLONG )

        static Common::Global<ReplicatedStoreEventSource> Trace;
    };
}
