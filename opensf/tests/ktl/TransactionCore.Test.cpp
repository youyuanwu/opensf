#include "data/txnreplicator/common/TransactionCore.h"
#include "data/txnreplicator/common/AbortReason.h"
#include "data/txnreplicator/common/TransactionStateMachine.h"
import opensf.win32.scalars;
#include "prebuilt/internal/SfStatus.h"

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;
    using namespace TxnReplicator;

    const suite<"TransactionCore"> tests = []
    {
        "TransactionCore/OnlyTransientReplicationFailuresAreRetriable"_test = []
        {
            for (auto status : {SF_STATUS_NO_WRITE_QUORUM, SF_STATUS_RECONFIGURATION_PENDING,
                                SF_STATUS_REPLICATION_QUEUE_FULL, SF_STATUS_SERVICE_TOO_BUSY})
            {
                expect(TransactionBase::IsRetriableNTSTATUS(status));
            }
            for (auto status : {SF_STATUS_TRANSACTION_ABORTED, SF_STATUS_TRANSACTION_NOT_ACTIVE,
                                SF_STATUS_OBJECT_CLOSED, SF_STATUS_TIMEOUT, SF_STATUS_NOT_PRIMARY})
            {
                expect(!TransactionBase::IsRetriableNTSTATUS(status));
            }
        };

        "TransactionCore/RecoveredAtomicOperationRequiresPrimaryAndLiveManager"_test = []
        {
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            constexpr std::int64_t id = -(1LL << 40) - 1;
            for (bool primary : {false, true})
            {
                auto op = AtomicOperation::CreateAtomicOperation(id, primary, system->NonPagedAllocator());
                KFinally([&] { op->Dispose(); });
                expect(op->TransactionId == id);
                expect(op->IsAtomicOperation);
                auto status = ktl::SyncAwait(op->AddOperationAsync(nullptr, nullptr, nullptr, 1, nullptr));
                expect(status == (primary ? SF_STATUS_OBJECT_CLOSED : SF_STATUS_TRANSACTION_NOT_ACTIVE));
            }
        };

        "TransactionCore/ReadCommitAndAbortReturnFabricStatuses"_test = []
        {
            KtlSystem* system = nullptr;
            expect(ktl::status::succeeded(KtlSystem::Initialize(false, &system))) << fatal;
            KFinally([&] { system->Shutdown(); });
            auto& allocator = system->NonPagedAllocator();
            auto tx = TransactionStateMachine::Create(1, allocator);
            expect(tx->OnBeginRead() == STATUS_SUCCESS) << fatal;
            expect(tx->OnBeginCommit() == SF_STATUS_MULTITHREADED_TRANSACTIONS_NOT_ALLOWED);
            tx->OnEndRead();
            expect(tx->OnBeginCommit() == STATUS_SUCCESS) << fatal;
            expect(tx->OnBeginRead() == SF_STATUS_TRANSACTION_NOT_ACTIVE);
            tx->OnCommitTimedoutOrCancelled();
            expect(tx->OnUserBeginAbort() == STATUS_SUCCESS) << fatal;
            tx->OnAbortSuccessful();
            expect(tx->OnBeginCommit() == SF_STATUS_TRANSACTION_NOT_ACTIVE);

            auto aborted = TransactionStateMachine::Create(2, allocator);
            expect(aborted->OnSystemInternallyAbort() == STATUS_SUCCESS) << fatal;
            expect(aborted->OnBeginCommit() == SF_STATUS_TRANSACTION_ABORTED);
            aborted->OnAbortSuccessful();
            expect(aborted->OnBeginRead() == SF_STATUS_TRANSACTION_ABORTED);
        };
    };
}
