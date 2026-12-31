#include "Common/AsyncOperation.h"
#include "Common/Guid.h"
#include "Common/TimeSpan.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/ITransactionBase.h"
#include "api/definitions/ITransaction.h"
#include "Common/ComBaseImports.h"

import std;
import boost.ut;
import opensf.fabrictypes;
import opensf.api.transactions;

namespace
{
    using boost::ut::expect;

    class PendingCommit final : public Common::AsyncOperation
    {
    public:
        PendingCommit(Common::AsyncCallback const & callback, Common::AsyncOperationSPtr const & parent)
            : AsyncOperation(callback, parent) {}

        void OnStart(Common::AsyncOperationSPtr const &) override {}
    };

    class Transaction final : public Common::ComponentRoot, public Api::ITransaction
    {
    public:
        Common::Guid get_Id() override { return id; }
        FABRIC_TRANSACTION_ISOLATION_LEVEL get_IsolationLevel() override
        {
            return FABRIC_TRANSACTION_ISOLATION_LEVEL_SNAPSHOT;
        }

        Common::AsyncOperationSPtr BeginCommit(
            Common::TimeSpan const & timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) override
        {
            expect(timeout == Common::TimeSpan::FromMilliseconds(1234));
            pending = Common::AsyncOperation::CreateAndStart<PendingCommit>(callback, parent);
            return pending;
        }

        Common::ErrorCode EndCommit(
            Common::AsyncOperationSPtr const & operation, FABRIC_SEQUENCE_NUMBER & sequence) override
        {
            ++ends;
            sequence = 0x100000007LL;
            return Common::AsyncOperation::End<PendingCommit>(operation)->get_Error();
        }

        void Rollback() override { ++rollbacks; }

        Common::Guid id = Common::Guid::NewGuid();
        Common::AsyncOperationSPtr pending;
        int ends = 0;
        int rollbacks = 0;
    };
}

int main()
{
    using namespace boost::ut;

    "ComTransactionRejectsInvalidInterfaceRequests"_test = []
    {
        auto native = std::make_shared<Transaction>();
        auto transaction = Api::CreateTransaction(Api::ITransactionPtr(native.get(), native));
        expect(eq(transaction->QueryInterface(IID_IUnknown, nullptr), E_POINTER));
        void * result = transaction.GetRawPointer();
        expect(eq(transaction->QueryInterface(IID{}, &result), E_NOINTERFACE));
        expect(result == nullptr);
    };

    "ComTransactionPreservesNativeIdentityAndCommit"_test = []
    {
        auto native = std::make_shared<Transaction>();
        auto transaction = Api::CreateTransaction(Api::ITransactionPtr(native.get(), native));
        Common::ComPointer<IFabricTransactionBase> base(transaction, IID_IFabricTransactionBase);
        expect(base.GetRawPointer() != nullptr) << fatal;
        auto recovered = Api::GetTransactionBase(base.GetRawPointer());
        expect(recovered.get() == native.get());
        expect(Common::Guid(*base->get_Id()) == native->id);
        expect(base->get_IsolationLevel() == FABRIC_TRANSACTION_ISOLATION_LEVEL_SNAPSHOT);

        Common::ComPointer<IFabricAsyncOperationContext> context;
        expect(eq(transaction->BeginCommit(1234, nullptr, context.InitializationAddress()), S_OK)) << fatal;
        expect(eq(context->Cancel(), S_OK)) << fatal;
        expect(!context->IsCompleted());
        expect(!native->pending->get_IsCancelRequested());
        auto pending = std::move(native->pending);
        expect(pending->TryComplete(pending)) << fatal;
        expect(context->IsCompleted()) << fatal;
        FABRIC_SEQUENCE_NUMBER sequence = 0;
        expect(eq(transaction->EndCommit(context.GetRawPointer(), &sequence), S_OK)) << fatal;
        expect(eq(sequence, 0x100000007LL));
        expect(eq(native->ends, 1));
        expect(eq(native->rollbacks, 0));
    };
}
