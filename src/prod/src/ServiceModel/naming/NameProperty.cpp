// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/SizeEstimationMacros.h"

import std;
import opensf.common.serialization;
import opensf.servicemodel.naming;

using namespace Common;

namespace Naming
{
    INITIALIZE_TEMPLATED_SIZE_ESTIMATION(NamePropertyResult)
    INITIALIZE_TEMPLATED_SIZE_ESTIMATION(NamePropertyStoreData)
    
    template<>
    std::size_t NamePropertyResult::EstimateSerializedSize(std::size_t uriLength, std::size_t propertyNameLength, std::size_t byteCount)
    {
        return
            (uriLength * sizeof(wchar_t) * 2) +
            (propertyNameLength * sizeof(wchar_t)) +
            byteCount +
            SerializationOverheadEstimate;
    }
}
