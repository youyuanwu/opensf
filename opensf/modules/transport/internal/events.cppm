module;

#include <cstdint>
#include "Common/ComponentImports.h"
#include "Common/TraceEventMacros.h"
#include "Transport/Actor.h"

namespace Transport { class MessageId; }

export module opensf.transport.internal.events;
import std;

export namespace Transport
{
    class IpcEventSource
    {
    public:
        DECLARE_STRUCTURED_TRACE(ServerFailedToSend, std::wstring, std::wstring, std::uint32_t);
        DECLARE_STRUCTURED_TRACE(ServerCannotSendToUnknownClient, std::wstring, std::wstring, MessageId, Actor::Trace, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServerCreated, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServerReceivedReconnect, std::wstring, std::wstring, std::uint32_t, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServerReceivedBadReconnect, std::wstring, MessageId, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServerFailedToRemoveClient, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ServerRemovedClient, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ClientCreated, std::wstring, std::wstring);
        DECLARE_STRUCTURED_TRACE(ClientReconnect, std::wstring, MessageId);

        IpcEventSource();
    };

    class UnreliableTransportEventSource
    {
    public:
        DECLARE_STRUCTURED_TRACE(Drop, std::wstring, std::wstring, MessageId);
        DECLARE_STRUCTURED_TRACE(Delay, std::wstring, std::wstring, MessageId, Common::TimeSpan);

        static UnreliableTransportEventSource const Trace;
        UnreliableTransportEventSource();
    };
}
