#include <boost/ut.hpp>
#include <opensf/fabric_runtime.h>
#include <opensf/key_value_store.h>

namespace
{
    using namespace opensf;

    struct Partition final : implements<IFabricStatelessServicePartition>
    {
        HRESULT STDMETHODCALLTYPE GetPartitionInfo(FABRIC_SERVICE_PARTITION_INFORMATION const **) override { return E_NOTIMPL; }
        HRESULT STDMETHODCALLTYPE ReportLoad(ULONG, FABRIC_LOAD_METRIC const *) override { return E_NOTIMPL; }
        HRESULT STDMETHODCALLTYPE ReportFault(FABRIC_FAULT_TYPE) override { return E_NOTIMPL; }
    };

    struct Service
    {
        explicit Service(service_context info) : info(std::move(info)) {}

        exec::task<std::string> open(stateless_partition partition)
        {
            if (!partition || info.initialization_data.at(0) != 42) { throw hresult_error(E_INVALIDARG); }
            co_return info.service_name + "/" + std::to_string(info.id);
        }
        exec::task<void> close() { co_return; }
        void abort() noexcept {}

        service_context info;
    };

    struct ItemResult final : implements<IFabricKeyValueStoreItemResult>
    {
        FABRIC_KEY_VALUE_STORE_ITEM const * STDMETHODCALLTYPE get_Item() override { return &item; }

        BYTE bytes[3]{0, 42, 255};
        FABRIC_KEY_VALUE_STORE_ITEM_METADATA metadata{L"Key", 3, 71, {}, nullptr};
        FABRIC_KEY_VALUE_STORE_ITEM item{&metadata, bytes, nullptr};
    };

    struct Transaction final : implements<IFabricTransaction, IFabricAsyncOperationContext>
    {
        FABRIC_TRANSACTION_ID const * STDMETHODCALLTYPE get_Id() override { return nullptr; }
        FABRIC_TRANSACTION_ISOLATION_LEVEL STDMETHODCALLTYPE get_IsolationLevel() override
        {
            return FABRIC_TRANSACTION_ISOLATION_LEVEL_DEFAULT;
        }

        HRESULT STDMETHODCALLTYPE BeginCommit(DWORD timeout, IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override
        {
            ++begins;
            timeoutMs = timeout;
            if (FAILED(beginResult)) { return beginResult; }
            callback->Invoke(this);
            AddRef();
            *context = this;
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE EndCommit(IFabricAsyncOperationContext * context, FABRIC_SEQUENCE_NUMBER * result) override
        {
            ++ends;
            if (context != this) { return E_INVALIDARG; }
            *result = 71;
            return endResult;
        }
        void STDMETHODCALLTYPE Rollback() override { ++rollbacks; }

        BOOLEAN STDMETHODCALLTYPE IsCompleted() override { return true; }
        BOOLEAN STDMETHODCALLTYPE CompletedSynchronously() override { return true; }
        HRESULT STDMETHODCALLTYPE get_Callback(IFabricAsyncOperationCallback **) override { return E_NOTIMPL; }
        HRESULT STDMETHODCALLTYPE Cancel() override { return S_OK; }

        HRESULT beginResult = S_OK;
        HRESULT endResult = S_OK;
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

    "StatelessFactoryOwnsInputsAndReturnsUtf16Address"_test = []
    {
        stdexec::run_loop loop;
        using Factory = opensf::detail::stateless_factory<Service, decltype(loop.get_scheduler()),
            opensf::detail::construct_service<Service>>;
        auto factory = make<Factory>(L"Type", loop.get_scheduler(), opensf::detail::construct_service<Service>{});
        com_ptr<IFabricStatelessServiceInstance> service;
        ::byte data = 42;
        wchar_t name[] = L"fabric:/\U0001f30d";
        expect(eq(factory->CreateInstance(L"Other", name, 1, &data, {}, 7, service.put()), E_INVALIDARG));
        expect(fatal(eq(factory->CreateInstance(L"Type", name, 1, &data, {}, 7, service.put()), S_OK)));
        name[0] = L'?';
        data = 0;
        com_ptr<IFabricAsyncOperationContext> context;
        expect(fatal(eq(service->BeginOpen(make<Partition>().get(), nullptr, context.put()), S_OK)));
        expect(!context->CompletedSynchronously());
        loop.finish();
        loop.run();
        expect(eq(service->EndClose(context.get()), E_INVALIDARG));
        com_ptr<IFabricStringResult> address;
        expect(fatal(eq(service->EndOpen(context.get(), address.put()), S_OK)));
        context.reset();
        service.reset();
        constexpr wchar_t expected[] = L"fabric:/\U0001f30d/7";
        expect(std::equal(std::begin(expected), std::end(expected), address->get_String()));
    };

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
        failed->beginResult = E_FAIL;
        expect_error(transaction(failed).commit(), E_FAIL);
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
        expect_error(runtime::create(-1ms), E_INVALIDARG);
        expect_error(runtime::get_activation_context(std::chrono::milliseconds(INFINITE)), E_INVALIDARG);
        expect_error(runtime::get_node_context(std::chrono::milliseconds::max()), E_INVALIDARG);
        expect_error(runtime::get_code_package_activator(-1ms), E_INVALIDARG);
    };
}
