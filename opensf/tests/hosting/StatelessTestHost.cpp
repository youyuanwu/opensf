#include "Common/ComCompletedAsyncOperationContext.h"
#include "Common/ComStringResult.h"
#include "Common/File.h"
#include "Common/Path.h"
#include "Common/WaitHandle.h"
#include "Transport/MessageTypes.h"
#include "Transport/DatagramTypes.h"
#include <winerror.h>

import std;
import opensf.fabricruntime;
import opensf.common.tracing;

namespace
{
    using namespace Common;
    using namespace Transport;

    constexpr wchar_t ServiceType[] = L"OpenSfEchoType";

    HRESULT Complete(HRESULT result, IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context)
    {
        auto operation = make_com<ComCompletedAsyncOperationContext>();
        auto hr = operation->Initialize(result, nullptr, callback);
        if (FAILED(hr)) { return hr; }
        return ComAsyncOperationContext::StartAndDetach(std::move(operation), context);
    }

    class EchoService : public IFabricStatelessServiceInstance, protected ComUnknownBase
    {
        COM_INTERFACE_LIST1(EchoService, IID_IFabricStatelessServiceInstance, IFabricStatelessServiceInstance)

    public:
        explicit EchoService(std::shared_ptr<ManualResetEvent> const & closed) : closed_(closed) {}

        HRESULT BeginOpen(IFabricStatelessServicePartition *, IFabricAsyncOperationCallback * callback,
            IFabricAsyncOperationContext ** context) override
        {
            listener_ = DatagramTransportFactory::CreateTcp(L"127.0.0.1:0");
            listener_->SetMessageHandler([weak = std::weak_ptr(listener_)](MessageUPtr & request, ISendTarget::SPtr const & sender)
            {
                auto listener = weak.lock();
                if (!listener || request->Action != L"Echo") { return; }
                auto reply = std::make_unique<Message>();
                reply->Headers.Add(ActionHeader(L"EchoReply"));
                reply->Headers.Add(RelatesToHeader(request->MessageId));
                auto error = listener->SendOneWay(sender, std::move(reply));
                if (!error.IsSuccess()) { fprintf(stderr, "Echo reply failed: %x\n", error.ToHResult()); }
            });
            return Complete(listener_->Start().ToHResult(), callback, context);
        }

        HRESULT EndOpen(IFabricAsyncOperationContext * context, IFabricStringResult ** address) override
        {
            auto hr = ComCompletedAsyncOperationContext::End(context);
            if (FAILED(hr)) { return hr; }
            return ComStringResult::ReturnStringResult(listener_->ListenAddress(), address);
        }

        HRESULT BeginClose(IFabricAsyncOperationCallback * callback, IFabricAsyncOperationContext ** context) override
        {
            listener_->Stop();
            return Complete(S_OK, callback, context);
        }

        HRESULT EndClose(IFabricAsyncOperationContext * context) override
        {
            auto hr = ComCompletedAsyncOperationContext::End(context);
            if (SUCCEEDED(hr)) { closed_->Set(); }
            return hr;
        }

        void Abort() override
        {
            if (listener_) { listener_->Stop(); }
        }

    private:
        IDatagramTransportSPtr listener_;
        std::shared_ptr<ManualResetEvent> closed_;
    };

    class EchoFactory : public IFabricStatelessServiceFactory, protected ComUnknownBase
    {
        COM_INTERFACE_LIST1(EchoFactory, IID_IFabricStatelessServiceFactory, IFabricStatelessServiceFactory)

    public:
        HRESULT CreateInstance(LPCWSTR type, FABRIC_URI name, ULONG, ::byte const *, FABRIC_PARTITION_ID,
            FABRIC_INSTANCE_ID, IFabricStatelessServiceInstance ** instance) override
        {
            if (std::wstring(type) != ServiceType || std::wstring(name) != L"fabric:/OpenSfEcho") { return E_INVALIDARG; }
            *instance = make_com<EchoService, IFabricStatelessServiceInstance>(closed).DetachNoRelease();
            return S_OK;
        }

        std::shared_ptr<ManualResetEvent> const closed = std::make_shared<ManualResetEvent>();
    };
}

int main()
{
    Common::ComPointer<IFabricRuntime> runtime;
    auto hr = FabricCreateRuntime(IID_IFabricRuntime, runtime.VoidInitializationAddress());
    if (FAILED(hr)) { fprintf(stderr, "FabricCreateRuntime failed: %x\n", hr); return 1; }
    auto factory = Common::make_com<EchoFactory>();
    hr = runtime->RegisterStatelessServiceFactory(ServiceType, factory.GetRawPointer());
    if (FAILED(hr)) { fprintf(stderr, "RegisterStatelessServiceFactory failed: %x\n", hr); return 1; }
    auto error = Common::File::Touch(L"Registered");
    if (!error.IsSuccess()) { fprintf(stderr, "Registration marker failed: %x\n", error.ToHResult()); return 1; }
    if (!factory->closed->WaitOne(Common::TimeSpan::FromSeconds(100)))
    {
        fprintf(stderr, "Timed out waiting for service close\n");
        return 1;
    }
    return 0;
}
