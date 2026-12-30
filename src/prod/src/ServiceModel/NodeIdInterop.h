#pragma once

#include "Common/LargeInteger.h"
import opensf.fabrictypes;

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
