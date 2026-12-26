module;

#include "Common/Endpoint.h"
#include "Common/EventLoop.h"
#include "Common/FabricComponent.h"
#include "Common/Socket.h"
#include "Common/TextTraceComponent.h"
#include "Transport/IListenSocket.h"
#include "Transport/ListenSocket.h"
#include "Transport/TcpTransportUtility.h"

export module opensf.transport.endpoints;

export namespace Common
{
    using ::Common::Endpoint;
    using ::Common::IPv4AnyAddress;
    using ::Common::IPv6AnyAddress;
    using ::Common::Socket;
}

export namespace Transport
{
    using ::Transport::IListenSocket;
    using ::Transport::ListenSocket;
    using ::Transport::TcpTransportUtility;
}

export namespace Transport::ResolveOptions
{
    using ::Transport::ResolveOptions::Enum;
    using enum ::Transport::ResolveOptions::Enum;
    using ::Transport::ResolveOptions::TryParse;
    using ::Transport::ResolveOptions::WriteToTextWriter;
}
