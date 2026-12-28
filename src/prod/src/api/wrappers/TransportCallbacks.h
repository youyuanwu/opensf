#pragma once

#include <functional>
#ifndef OPENSF_IMPORT_COMPONENTS
#include "Common/ComPointer.h"
#endif

struct IFabricTransportMessage;

namespace Api
{
    using ComFabricTransportMessageCPtr = Common::ComPointer<IFabricTransportMessage>;
    using DeleteCallback = std::function<void(ComFabricTransportMessageCPtr)>;
}
