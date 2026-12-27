#include <FabricRuntime.h>
#include "Common/AsyncOperation.h"
#include "Common/ComPointer.h"
#include "Common/Guid.h"
#include "Common/TimeSpan.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/ITransactionBase.h"
#include "api/definitions/ITransaction.h"
#include <boost/test/unit_test.hpp>

import std;
import opensf.api.transactions;

namespace
{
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
            BOOST_CHECK(timeout == Common::TimeSpan::FromMilliseconds(1234));
            pending = Common::AsyncOperation::CreateAndStart<PendingCommit>(callback, parent);
            return pending;
        }

        Common::ErrorCode EndCommit(
            Common::AsyncOperationSPtr const & operation, FABRIC_SEQUENCE_NUMBER & sequence) override
        {
            ++ends;
            sequence = 0x100000007LL;
            return Common::AsyncOperation::End<PendingCommit>(operation)->Error;
        }

        void Rollback() override { ++rollbacks; }

        Common::Guid id = Common::Guid::NewGuid();
        Common::AsyncOperationSPtr pending;
        int ends = 0;
        int rollbacks = 0;
    };
}

BOOST_AUTO_TEST_CASE(ComTransactionPreservesNativeIdentityAndCommit)
{
    auto native = std::make_shared<Transaction>();
    auto transaction = Api::CreateTransaction(Api::ITransactionPtr(native.get(), native));
    Common::ComPointer<IFabricTransactionBase> base(transaction, IID_IFabricTransactionBase);
    BOOST_REQUIRE(base.GetRawPointer() != nullptr);
    auto recovered = Api::GetTransactionBase(base.GetRawPointer());
    BOOST_CHECK(recovered.get() == native.get());
    BOOST_CHECK(Common::Guid(*base->get_Id()) == native->id);
    BOOST_CHECK(base->get_IsolationLevel() == FABRIC_TRANSACTION_ISOLATION_LEVEL_SNAPSHOT);

    Common::ComPointer<IFabricAsyncOperationContext> context;
    BOOST_REQUIRE_EQUAL(transaction->BeginCommit(1234, nullptr, context.InitializationAddress()), S_OK);
    BOOST_REQUIRE_EQUAL(context->Cancel(), S_OK);
    BOOST_CHECK(!context->IsCompleted());
    BOOST_CHECK(!native->pending->IsCancelRequested);
    auto pending = std::move(native->pending);
    BOOST_REQUIRE(pending->TryComplete(pending));
    BOOST_REQUIRE(context->IsCompleted());
    FABRIC_SEQUENCE_NUMBER sequence = 0;
    BOOST_REQUIRE_EQUAL(transaction->EndCommit(context.GetRawPointer(), &sequence), S_OK);
    BOOST_CHECK_EQUAL(sequence, 0x100000007LL);
    BOOST_CHECK_EQUAL(native->ends, 1);
    BOOST_CHECK_EQUAL(native->rollbacks, 0);
}
