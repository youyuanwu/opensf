// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#ifndef TESTCHANGEROLE_H
#define TESTCHANGEROLE_H

#include "Common/Config.h"
#include "ComTestStatefulServicePartition.h"
#include "ComTestStateProvider.h"
#include "ComTestOperation.h"

namespace ReplicationUnitTest
{
    using namespace Common;
    using namespace std;
    using namespace Reliability::ReplicationComponent;

    typedef std::shared_ptr<REConfig> REConfigSPtr;

    class TestChangeRole
    {
    public:
        static ReplicationTransportSPtr CreateAndOpen(
            FABRIC_REPLICA_ID replicaId,
            int64 numberOfCopyOps,
            int64 numberOfCopyContextOps,
            FABRIC_EPOCH const & epoch,
            FABRIC_REPLICA_ROLE role,
            bool hasPersistedState,
            ReplicatorSPtr & replicator,
            ComPointer<ComTestStateProvider> & stateProvider);

        static void ChangeRole(Replicator & repl, FABRIC_EPOCH const & epoch, FABRIC_REPLICA_ROLE newRole);

        static void Catchup(Replicator & repl);

        static void Open(Replicator & repl);

        static void Close(Replicator & repl);

    protected:        
        TestChangeRole();
        bool Setup();

        static void StartCopyOperationPump(Replicator & repl);

        static void StartReplicationOperationPump(Replicator & repl);

        static void StartGetOperation(Replicator & repl, OperationStreamSPtr const & stream);

        static bool EndGetOperation(
            Replicator & repl,
            AsyncOperationSPtr const & asyncOp,
            OperationStreamSPtr const & stream);

        static REConfigSPtr CreateGenericConfig();

        static void AddReplicaInfo(
            FABRIC_REPLICA_ID replicaId,
            wstring const & endpoint,
            FABRIC_REPLICA_ROLE role,
            vector<ReplicaInformation> & replicas,
            FABRIC_SEQUENCE_NUMBER progressLSN = Constants::InvalidLSN);

        static void Copy(Replicator & repl, vector<ReplicaInformation> const & replicas);

        static void Replicate(Replicator & repl, FABRIC_SEQUENCE_NUMBER expectedSequenceNumber);
        static void Replicate(Replicator & repl, const ErrorCode expectedErrorCode);

        static void StartReplicate(
            Replicator & repl,
            ManualResetEvent & replicateDoneEvent,
            DateTime & replicateDoneTime,
            FABRIC_SEQUENCE_NUMBER expectedSequenceNumber);

        static void EndReplicate(
            ManualResetEvent & replicateDoneEvent,
            DateTime const & replicateDoneTime,
            DateTime const & compareTime);

        static void UpdateCatchUpReplicaSetConfiguration(
            Replicator & repl,
            vector<ReplicaInformation> const & replicas);

        static void CheckProgressVector(
            ComPointer<ComTestStateProvider> & sp,
            wstring const & expectedProgressVector);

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
