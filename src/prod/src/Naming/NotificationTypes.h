#pragma once

#include <queue>
#include "MessageTypes.h"
#include "Common/ComponentRoot.h"
#include "Common/FabricComponent.h"
#include "Common/ReaderQueue.h"
#include "Common/RootedObject.h"
#include "Common/TimedAsyncOperation.h"
#include "Common/Timer.h"
#include "Common/TraceEventWriter.h"
#include "Federation/NodeTraceComponent.h"
#include "Reliability/Failover/NotificationTypes.h"
#include "Transport/SendTargetTypes.h"
#include "ClientIdentityHeader.h"
#include "BroadcastRequestEntry.h"
#include "GatewayEventSource.h"

namespace Common { template <typename R> class CommonTimedJobQueue; }
namespace Transport
{
    class RequestReply;
    using RequestReplyUPtr = std::unique_ptr<RequestReply>;
}
namespace Naming
{
    using Common::AsyncOperationSPtr;
    using Transport::TimeoutHeader;
    class EntreeServiceTransport;
    using EntreeServiceTransportSPtr = std::shared_ptr<EntreeServiceTransport>;
}

#include "EntreeServiceIpcChannelBase.h"
#include "EntreeServiceToProxyIpcChannel.h"
#include "EntreeServiceTransport.h"
#include "ServiceNotificationSender.h"
#include "ClientRegistrationTable.h"
#include "ServiceNotificationManager.h"
