#include "Reliability/Replication/QueueTypes.h"
#include "Reliability/Replication/TransportTypes.h"

import boost.ut;
import opensf.fabrictypes;

namespace
{
    using namespace boost::ut;
    using namespace Reliability::ReplicationComponent;

    const suite<"NativeQueueTransport"> tests = []
    {
        "NativeQueueTransport/StartCopyResetsQueueAtFullSequenceNumber"_test = []
        {
            constexpr FABRIC_SEQUENCE_NUMBER first = 0x100000003LL;
            constexpr FABRIC_REPLICA_ID replica = 0x200000005LL;
            FABRIC_EPOCH epoch{0x300000007LL, 0x400000009LL, nullptr};
            auto message = ReplicationTransport::CreateStartCopyMessage(epoch, replica, first);
            FABRIC_EPOCH received{};
            FABRIC_REPLICA_ID id = 0;
            FABRIC_SEQUENCE_NUMBER start = 0;
            ReplicationTransport::GetStartCopyFromMessage(*message, received, id, start);
            expect(received.DataLossNumber == epoch.DataLossNumber);
            expect(received.ConfigurationNumber == epoch.ConfigurationNumber);
            expect(id == replica);
            expect(start == first) << fatal;

            OperationQueue queue(Common::Guid::NewGuid(), L"copy", 4, 8, 0, 0, 0, false, true, false, 1, nullptr);
            queue.Reset(start);
            expect(queue.NextToBeCompletedSequenceNumber == first);
            expect(queue.LastCommittedSequenceNumber == first - 1);
            expect(!queue.HasPendingOperations());
        };

        "NativeQueueTransport/AckPreservesCopyProgressAndOptionalError"_test = []
        {
            constexpr FABRIC_SEQUENCE_NUMBER lsn = 0x100000005LL;
            auto message = ReplicationTransport::CreateAckMessage(lsn, lsn - 1, lsn - 2, lsn - 3, -7);
            FABRIC_SEQUENCE_NUMBER received = 0, quorum = 0, copyReceived = 0, copyQuorum = 0;
            int error = 0;
            ReplicationTransport::GetAckFromMessage(*message, received, quorum, copyReceived, copyQuorum, error);
            expect(received == lsn && quorum == lsn - 1);
            expect(copyReceived == lsn - 2 && copyQuorum == lsn - 3);
            expect(error == -7);

            message = ReplicationTransport::CreateAckMessage(lsn, lsn);
            ReplicationTransport::GetAckFromMessage(*message, received, quorum, copyReceived, copyQuorum, error);
            expect(copyReceived == opensf::invalid_sequence_number);
            expect(copyQuorum == opensf::invalid_sequence_number);
            expect(error == 0);
        };
    };
}
