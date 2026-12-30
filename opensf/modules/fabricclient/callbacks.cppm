module;

import opensf.fabricclient;
#include "Common/ComponentRoot.h"
#include "Common/ErrorCode.h"
#include "Common/ScopedHeap.h"
#include "api/definitions/InterfacePointers.h"

namespace Naming { class GatewayDescription; }
namespace Transport { class ClaimsRetrievalMetadata; }

#include "api/definitions/IClientConnectionEventHandler.h"
#include "api/definitions/IServiceNotificationEventHandler.h"
import opensf.common.com;
#include "api/wrappers/ComProxyClientConnectionEventHandler.h"
#include "api/wrappers/ComProxyServiceNotificationEventHandler.h"

export module opensf.fabricclient.callbacks;

import opensf.api.proxies;

export namespace Api
{
    IServiceNotificationEventHandlerPtr CreateNotificationHandler(IFabricServiceNotificationEventHandler * handler)
    {
        return CreateRootedProxy<IServiceNotificationEventHandler, ComProxyServiceNotificationEventHandler>(handler);
    }

    IClientConnectionEventHandlerPtr CreateConnectionHandler(IFabricClientConnectionEventHandler * handler)
    {
        return CreateRootedProxy<IClientConnectionEventHandler, ComProxyClientConnectionEventHandler>(handler);
    }
}
