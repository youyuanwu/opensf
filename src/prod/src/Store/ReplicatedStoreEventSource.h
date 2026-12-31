// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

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

        DECLARE_STRUCTURED_TRACE( OperationComplete, Store::ReplicaActivityId, std::int64_t, std::int64_t )

        DECLARE_STRUCTURED_TRACE( SecondaryDummyCommit, Store::PartitionedReplicaId, std::int64_t, std::int64_t )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpOperation, Store::PartitionedReplicaId )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpedCopy, Store::PartitionedReplicaId, std::int64_t, std::uint64_t, std::uint64_t, bool, CopyType::Trace )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpedReplication, Store::PartitionedReplicaId, std::int64_t, std::int64_t, std::uint64_t, std::uint64_t, bool, Common::Guid )
        DECLARE_STRUCTURED_TRACE( SecondaryApply, Store::PartitionedReplicaId, ReplicationOperationType::Trace, std::wstring, std::wstring, std::int64_t, std::int64_t )
        DECLARE_STRUCTURED_TRACE( SecondaryCommitFast, Store::PartitionedReplicaId, std::int64_t, std::int64_t )
        DECLARE_STRUCTURED_TRACE( SecondaryCommitSlow, Store::PartitionedReplicaId, std::int64_t, std::int64_t )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpCtor, std::uint64_t )
        DECLARE_STRUCTURED_TRACE( SecondaryPumpDtor, std::uint64_t )

        DECLARE_STRUCTURED_TRACE( PrimaryComReplAsyncCtor, std::uint64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryComReplAsyncDtor, std::uint64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryReplAsyncCtor, Store::ReplicaActivityId, std::uint64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryReplAsyncDtor, Store::ReplicaActivityId, std::uint64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryDummyCommit, Store::PartitionedReplicaId, std::int64_t, std::int64_t, std::int64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryUpdateLsn, Store::PartitionedReplicaId, std::int64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryCommitFast, Store::PartitionedReplicaId, std::int64_t, std::int64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryCommitSlow, Store::PartitionedReplicaId, std::int64_t, std::int64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryCommitReadOnly, Store::ReplicaActivityId )
        DECLARE_STRUCTURED_TRACE( PrimaryReplicating, Store::ReplicaActivityId, std::uint64_t, std::uint64_t, std::uint64_t, std::uint64_t, Common::Guid, std::uint64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryReplicationComplete, Store::ReplicaActivityId, Common::ErrorCodeValue::Trace, bool )
        DECLARE_STRUCTURED_TRACE( PrimaryReplicationTimeout, Store::ReplicaActivityId, std::int64_t )
        DECLARE_STRUCTURED_TRACE( PrimarySkipFlush, Store::PartitionedReplicaId, std::int64_t )
        DECLARE_STRUCTURED_TRACE( PrimaryFlushCommits, Store::PartitionedReplicaId, std::int64_t, std::int64_t, std::int64_t )

        DECLARE_STRUCTURED_TRACE( NotifyReplication, Store::PartitionedReplicaId, std::uint64_t, std::int64_t )

        static Common::Global<ReplicatedStoreEventSource> Trace;
    };
}
