#pragma once

#include "Common/LargeInteger.h"
#if defined(OPENSF_IMPORT_FABRIC_TYPES)
import opensf.fabrictypes;
#else
#include <FabricTypes.h>
#endif

namespace ServiceModel::NodeIdInterop
{
    inline FABRIC_NODE_ID ToPublicApi(Common::LargeInteger const & value)
    {
        return {value.Low, value.High, nullptr};
    }

    inline Common::LargeInteger FromPublicApi(FABRIC_NODE_ID const & value)
    {
        return Common::LargeInteger(value.High, value.Low);
    }
}
