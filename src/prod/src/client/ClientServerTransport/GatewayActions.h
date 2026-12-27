#pragma once

#include "Common/GlobalFwd.h"

// The gateway compares actions without constructing the corresponding request bodies.
namespace ClientServerTransport::GatewayActions
{
#define GATEWAY_ACTION(Message, Operation) \
    namespace Message { extern Common::GlobalWString const & Operation##Action; }
#include "GatewayActions.inc"
#undef GATEWAY_ACTION
}
