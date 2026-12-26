#pragma once

#include <functional>
#include "Common/ComPointer.h"

struct IFabricTransportMessage;

namespace Api
{
    using ComFabricTransportMessageCPtr = Common::ComPointer<IFabricTransportMessage>;
    using DeleteCallback = std::function<void(ComFabricTransportMessageCPtr)>;
}
