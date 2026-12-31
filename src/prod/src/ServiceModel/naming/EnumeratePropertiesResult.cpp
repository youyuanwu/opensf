// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/SizeEstimationMacros.h"
#include "Common/SizeEstimatorHelper.h"

import std;
import opensf.common.serialization;
import opensf.servicemodel.naming;

using namespace Common;

namespace Naming
{
    INITIALIZE_SIZE_ESTIMATION( EnumeratePropertiesResult )

    std::size_t EnumeratePropertiesResult::EstimateSerializedSize(NamePropertyResult const & property)
    {
        return property.EstimateSize() +
            SizeEstimatorHelper::EvaluateDynamicSize(property.Metadata.PropertyName) + // ContinuationToken.LastEnumeratedPropertyName
            SerializationOverheadEstimate;
    }

    std::size_t EnumeratePropertiesResult::EstimateSerializedSize(std::size_t uriLength, std::size_t propertyNameLength, std::size_t byteCount)
    {
        return 
            NamePropertyResult::EstimateSerializedSize(uriLength, propertyNameLength, byteCount) +
            (propertyNameLength * sizeof(wchar_t)) + // ContinuationToken.LastEnumeratedPropertyName
            SerializationOverheadEstimate;
    }
}
