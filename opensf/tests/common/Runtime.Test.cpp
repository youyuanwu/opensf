import std;
import opensf.win32.errors;
import opensf.win32.scalars;
import boost.ut;
import opensf.fabricruntime;
import opensf.runtime;

namespace
{
    using namespace opensf;

    struct ItemResult final : implements<IFabricKeyValueStoreItemResult>
    {
        FABRIC_KEY_VALUE_STORE_ITEM const * __cdecl get_Item() override { return &item; }

        BYTE bytes[3]{0, 42, 255};
        FABRIC_KEY_VALUE_STORE_ITEM_METADATA metadata{L"Key", 3, 71, {}, nullptr};
        FABRIC_KEY_VALUE_STORE_ITEM item{&metadata, bytes, nullptr};
    };

    struct Transaction final : implements<IFabricTransaction, IFabricAsyncOperationContext>
    {
        FABRIC_TRANSACTION_ID const * __cdecl get_Id() override { return nullptr; }
        FABRIC_TRANSACTION_ISOLATION_LEVEL __cdecl get_IsolationLevel() override
        {
            return FABRIC_TRANSACTION_ISOLATION_LEVEL_DEFAULT;
        }

        HRESULT __cdecl BeginCommit(DWORD timeout, IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override
        {
            ++begins;
            timeoutMs = timeout;
            if (beginResult < 0) { return beginResult; }
            callback->Invoke(this);
            AddRef();
            *context = this;
            return Common::HResultValues::Success;
        }

        HRESULT __cdecl EndCommit(IFabricAsyncOperationContext * context, FABRIC_SEQUENCE_NUMBER * result) override
        {
            ++ends;
            if (context != this) { return Common::HResultValues::InvalidArgument; }
            *result = 71;
            return endResult;
        }
        void __cdecl Rollback() override { ++rollbacks; }

        BOOLEAN __cdecl IsCompleted() override { return true; }
        BOOLEAN __cdecl CompletedSynchronously() override { return true; }
        HRESULT __cdecl get_Callback(IFabricAsyncOperationCallback **) override { return Common::HResultValues::NotImplemented; }
        HRESULT __cdecl Cancel() override { return Common::HResultValues::Success; }

        HRESULT beginResult = Common::HResultValues::Success;
        HRESULT endResult = Common::HResultValues::Success;
        DWORD timeoutMs = 0;
        int begins = 0;
        int ends = 0;
        int rollbacks = 0;
    };

    void expect_error(auto sender, HRESULT expected)
    {
        using namespace boost::ut;
        try
        {
            (void)stdexec::sync_wait(std::move(sender));
            expect(false) << "Expected a runtime error";
        }
        catch (hresult_error const & error)
        {
            expect(eq(error.code(), expected));
        }
    }
}

int main()
{
    using namespace boost::ut;
    using namespace opensf;
    using namespace std::chrono_literals;

    "StoreItemRetainsBinaryValueAndSequence"_test = []
    {
        auto result = make_self<ItemResult>();
        key_value_item item(result);
        auto bytes = item.value();
        result.reset();
        expect(fatal(eq(bytes.size(), 3u)));
        expect(bytes.front() == std::byte{0});
        expect(bytes.back() == std::byte{255});
        expect(eq(item.sequence_number(), 71));
    };

    "MalformedItemsNeverExposeAnInvalidSpan"_test = []
    {
        auto result = make_self<ItemResult>();
        result->metadata.ValueSizeInBytes = -1;
        expect(throws<hresult_error>([&] { (void)key_value_item(result); }));
        result->metadata.ValueSizeInBytes = 3;
        result->item.Value = nullptr;
        expect(throws<hresult_error>([&] { (void)key_value_item(result); }));
        result->item.Metadata = nullptr;
        expect(throws<hresult_error>([&] { (void)key_value_item(result); }));
    };

    "CommitIsLazyAndReturnsSequenceNumber"_test = []
    {
        auto tx = make_self<Transaction>();
        {
            auto commit = transaction(tx).commit(123ms);
            expect(eq(tx->begins, 0));
            auto [sequence] = stdexec::sync_wait(std::move(commit)).value();
            expect(eq(sequence, 71));
        }
        expect(eq(tx->timeoutMs, 123u));
        expect(eq(tx->begins, 1));
        expect(eq(tx->ends, 1));
        expect(eq(tx->rollbacks, 0));
    };

    "OnlyFailureBeforeCommitStartsRollsBack"_test = []
    {
        auto failed = make_self<Transaction>();
        failed->beginResult = Common::HResultValues::OperationFailed;
        expect_error(transaction(failed).commit(), Common::HResultValues::OperationFailed);
        expect(eq(failed->ends, 0));
        expect(eq(failed->rollbacks, 1));

        auto pending = make_self<Transaction>();
        pending->endResult = FABRIC_E_TIMEOUT;
        expect_error(transaction(pending).commit(), FABRIC_E_TIMEOUT);
        expect(eq(pending->ends, 1));
        expect(eq(pending->rollbacks, 0));
    };

    "AbandonedAndPreStoppedCommitsRollBack"_test = []
    {
        auto abandoned = make_self<Transaction>();
        { auto sender = transaction(abandoned).commit(); }
        expect(eq(abandoned->begins, 0));
        expect(eq(abandoned->rollbacks, 1));

        auto stopped = make_self<Transaction>();
        stdexec::inplace_stop_source source;
        source.request_stop();
        auto result = stdexec::sync_wait(transaction(stopped).commit() | stdexec::write_env(
            stdexec::prop{stdexec::get_stop_token, source.get_token()}));
        expect(!result);
        expect(eq(stopped->begins, 0));
        expect(eq(stopped->rollbacks, 1));
    };

    "InvalidTimeoutsNeverReachHosting"_test = []
    {
        expect_error(runtime::create(-1ms), Common::HResultValues::InvalidArgument);
        expect_error(runtime::get_activation_context(std::chrono::milliseconds(opensf::win32::Infinite)), Common::HResultValues::InvalidArgument);
        expect_error(runtime::get_node_context(std::chrono::milliseconds::max()), Common::HResultValues::InvalidArgument);
        expect_error(runtime::get_code_package_activator(-1ms), Common::HResultValues::InvalidArgument);
    };
}
