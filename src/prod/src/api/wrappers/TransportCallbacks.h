#pragma once

#include <functional>

struct IFabricTransportMessage;

namespace Api
{
    using ComFabricTransportMessageCPtr = Common::ComPointer<IFabricTransportMessage>;
    using DeleteCallback = std::function<void(ComFabricTransportMessageCPtr)>;
}
