module;

#include <vector>
#include <FabricServiceCommunication_.h>
#include <FabricTransport_.h>
#include "Common/ComPointer.h"
#include "api/definitions/InterfacePointers.h"
#include "api/wrappers/TransportCallbacks.h"

export module opensf.api.communication;

export namespace Api
{
    IServiceCommunicationMessageHandlerPtr CreateMessageHandler(IFabricCommunicationMessageHandler * handler);
    IServiceCommunicationMessageHandlerPtr CreateMessageHandler(IFabricTransportCallbackMessageHandler * handler);
    IServiceConnectionHandlerPtr CreateConnectionHandler(IFabricServiceConnectionHandler * handler);
    IServiceConnectionHandlerPtr CreateConnectionHandler(IFabricTransportConnectionHandler * handler);
    IServiceConnectionEventHandlerPtr CreateConnectionEvents(IFabricServiceConnectionEventHandler * handler);
    IServiceConnectionEventHandlerPtr CreateConnectionEvents(IFabricTransportClientEventHandler * handler);

    HRESULT BeginSendRequest(
        ICommunicationMessageSenderPtr & sender, IFabricServiceCommunicationMessage * message,
        DWORD timeout, IFabricAsyncOperationCallback * callback, Common::ComponentRootSPtr const & root,
        IFabricAsyncOperationContext ** context);
    HRESULT EndSendRequest(IFabricAsyncOperationContext * context, IFabricServiceCommunicationMessage ** reply);

    HRESULT BeginSendRequest(
        ICommunicationMessageSenderPtr & sender, IFabricTransportMessage * message, DeleteCallback const & onDelete,
        DWORD timeout, IFabricAsyncOperationCallback * callback, Common::ComponentRootSPtr const & root,
        IFabricAsyncOperationContext ** context);
    HRESULT EndSendRequest(IFabricAsyncOperationContext * context, IFabricTransportMessage ** reply);

    HRESULT BeginTransportOpen(
        IServiceCommunicationClientPtr & client, DWORD timeout, IFabricAsyncOperationCallback * callback,
        Common::ComponentRootSPtr const & root, IFabricAsyncOperationContext ** context);
    HRESULT EndTransportOpen(IFabricAsyncOperationContext * context);
    HRESULT BeginTransportClose(
        IServiceCommunicationClientPtr & client, DWORD timeout, IFabricAsyncOperationCallback * callback,
        Common::ComponentRootSPtr const & root, IFabricAsyncOperationContext ** context);
    HRESULT EndTransportClose(IFabricAsyncOperationContext * context);

    void DisposeMessages(
        Common::ComPointer<IFabricTransportMessageDisposer> const & disposer,
        std::vector<ComFabricTransportMessageCPtr> const & items)
    {
        if (items.empty()) { return; }

        std::vector<IFabricTransportMessage *> messages;
        messages.reserve(items.size());
        for (auto const & item : items)
        {
            messages.push_back(item.GetRawPointer());
        }
        disposer->Dispose(static_cast<ULONG>(messages.size()), messages.data());
    }
}

namespace Api
{
    template<class Interface, class Proxy, class Handler>
    Common::RootedObjectPointer<Interface> CreateHandlerProxy(Handler * handler)
    {
        if (!handler) { return {}; }

        Common::ComPointer<Handler> reference;
        reference.SetAndAddRef(handler);
        auto proxy = std::make_shared<Proxy>(reference);
        return {proxy.get(), proxy->CreateComponentRoot()};
    }
}
