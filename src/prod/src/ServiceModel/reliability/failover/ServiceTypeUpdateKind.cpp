// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/reliability/failover/ServiceTypeUpdateKind.h"
#include "Common/AssertWF.h"
#include "Common/EnumTraceMacros.h"

import std;
import opensf.common.tracing;

using namespace Common;

namespace Reliability
{
    namespace ServiceTypeUpdateKind
    {
        void WriteToTextWriter(TextWriter & w, Enum const& value)
        {
            switch (value)
            {
                case Disabled:
                    w << "Disabled";
                    return;
                case Enabled:
                    w << "Enabled";
                    return;
                case PartitionDisabled:
                    w << "PartitionDisabled";
                    return;
                case PartitionEnabled:
                    w << "PartitionEnabled";
                    return;
                default:
                    Assert::CodingError("unknown value for enum {0}", static_cast<int>(value));
                    return;
            }
        }

        ENUM_STRUCTURED_TRACE(ServiceTypeUpdateKind, Disabled, LastValidEnum);
    }
}
