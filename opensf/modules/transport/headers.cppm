module;

#include "Transport/ComponentImports.h"
#include "Transport/MessageHeader.h"
#include "Transport/Actor.h"
#include "Transport/ActorHeader.h"
#include "Transport/ActionHeader.h"
#include "Transport/IdempotentHeader.h"
#include "Transport/IpcHeader.h"
#include "Transport/MessageId.h"
#include "Transport/MessageIdHeader.h"
#include "Transport/RequestInstanceHeader.h"
#include "Transport/ListenInstance.h"
#include "Transport/SecurityNegotiationHeader.h"
#include "Transport/ClientAuthHeader.h"
#include "Transport/ClientRoleHeader.h"
#include "Transport/ServerAuthHeader.h"

export module opensf.transport.headers;

export namespace Transport
{
    using ::Transport::ActionHeader;
    using ::Transport::ActorHeader;
    using ::Transport::ClientAuthHeader;
    using ::Transport::ClientRoleHeader;
    using ::Transport::IdempotentHeader;
    using ::Transport::IpcHeader;
    using ::Transport::ListenInstance;
    using ::Transport::MessageHeader;
    using ::Transport::MessageId;
    using ::Transport::MessageIdHeader;
    using ::Transport::RequestInstanceHeader;
    using ::Transport::SecurityNegotiationHeader;
    using ::Transport::ServerAuthHeader;
}
