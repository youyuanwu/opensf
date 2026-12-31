// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifndef TESTCHANGEROLE_H
#define TESTCHANGEROLE_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "Common/Config.h"
#include "ComTestStatefulServicePartition.h"
#include "ComTestStateProvider.h"
#include "ComTestOperation.h"

namespace ReplicationUnitTest
{
    using namespace Common;
    using namespace Reliability::ReplicationComponent;

    typedef std::shared_ptr<REConfig> REConfigSPtr;

    class TestChangeRole
    {
    public:
        static ReplicationTransportSPtr CreateAndOpen(
            FABRIC_REPLICA_ID replicaId,
            std::int64_t numberOfCopyOps,
            std::int64_t numberOfCopyContextOps,
            FABRIC_EPOCH const & epoch,
            FABRIC_REPLICA_ROLE role,
            bool hasPersistedState,
            /* [out] */ ReplicatorSPtr & replicator,
            /* [out] */ ComPointer<ComTestStateProvider> & stateProvider);

        static void ChangeRole(/* [in] */ Replicator & repl, FABRIC_EPOCH const & epoch, FABRIC_REPLICA_ROLE newRole);

        static void Catchup(/* [in] */ Replicator & repl);

        static void Open(/* [in] */ Replicator & repl);

        static void Close(/* [in] */ Replicator & repl);

    protected:        
        TestChangeRole();
        bool Setup();

        static void StartCopyOperationPump(/* [in] */ Replicator & repl);

        static void StartReplicationOperationPump(/* [in] */ Replicator & repl);

        static void StartGetOperation(/* [in] */ Replicator & repl, OperationStreamSPtr const & stream);

        static bool EndGetOperation(
            /* [in] */ Replicator & repl,
            AsyncOperationSPtr const & asyncOp,
            OperationStreamSPtr const & stream);

        static REConfigSPtr CreateGenericConfig();

        static void AddReplicaInfo(
            FABRIC_REPLICA_ID replicaId,
            std::wstring const & endpoint,
            FABRIC_REPLICA_ROLE role,
            /* [in] */ std::vector<ReplicaInformation> & replicas,
            FABRIC_SEQUENCE_NUMBER progressLSN = Constants::InvalidLSN);

        static void Copy(/* [in] */ Replicator & repl, std::vector<ReplicaInformation> const & replicas);

        static void Replicate(/* [in] */ Replicator & repl, FABRIC_SEQUENCE_NUMBER expectedSequenceNumber);
        static void Replicate(/* [in] */ Replicator & repl, const ErrorCode expectedErrorCode);

        static void StartReplicate(
            /* [in] */ Replicator & repl,
            /* [in] */ ManualResetEvent & replicateDoneEvent,
            /* [in] */ DateTime & replicateDoneTime,
            FABRIC_SEQUENCE_NUMBER expectedSequenceNumber);

        static void EndReplicate(
            /* [in] */ ManualResetEvent & replicateDoneEvent,
            DateTime const & replicateDoneTime,
            DateTime const & compareTime);

        static void UpdateCatchUpReplicaSetConfiguration(
            /* [in] */ Replicator & repl,
            std::vector<ReplicaInformation> const & replicas);

        static void CheckProgressVector(
            /* [in] */ ComPointer<ComTestStateProvider> & sp,
            std::wstring const & expectedProgressVector);

        static void ReplicatorUpdateEpoch(
            Replicator & replicator,
            FABRIC_EPOCH const & newEpoch);

        static void TestChangeRolePrimaryDown(bool hasPersistedState);
        static void TestSimpleChangeRole(bool hasPersistedState);
        static void TestReplicateCallbackNotCalledIfSynchronouslyFail(bool hasPersistedState);

        static Common::Guid PartitionId;

        class DummyRoot : public Common::ComponentRoot
        {
        };

        static Common::ComponentRoot const & GetRoot();
    };
}

#endif
