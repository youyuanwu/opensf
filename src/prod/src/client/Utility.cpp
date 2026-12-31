// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComponentConfig.h"
#include "ServiceModel/ServiceModelConfig.h"
#include "constants.h"
#include "Utility.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace ServiceModel;

namespace Client
{
    std::size_t Utility::GetMessageContentThreshold()
    {
        return static_cast<std::size_t>(
            static_cast<double>(ServiceModelConfig::GetConfig().MaxMessageSize) * ServiceModelConfig::GetConfig().MessageContentBufferRatio);
    }

    ErrorCode Utility::CheckEstimatedSize(std::size_t estimatedSize)
    {
        return CheckEstimatedSize(estimatedSize, GetMessageContentThreshold());
    }

    ErrorCode Utility::CheckEstimatedSize(
        std::size_t estimatedSize,
        std::size_t maxAllowedSize)
    {
        // The entry must be less than the max allowed size.
        if (estimatedSize >= maxAllowedSize)
        {
            Trace.WriteInfo(
                Constants::FabricClientSource,
                "Entry size {0} is larger than allowed size {1}", 
                estimatedSize, 
                maxAllowedSize);

            return ErrorCode(ErrorCodeValue::EntryTooLarge);
        }

        return ErrorCode(ErrorCodeValue::Success);
    }
}
