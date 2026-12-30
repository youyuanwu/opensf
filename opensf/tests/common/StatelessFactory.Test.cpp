#include <opensf/stateless_service.h>

import boost.ut;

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

    const boost::ut::suite<"StatelessFactory"> tests = []
    {
        using namespace boost::ut;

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
    };
}
