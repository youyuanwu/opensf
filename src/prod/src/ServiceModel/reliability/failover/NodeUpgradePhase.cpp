// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/reliability/failover/NodeUpgradePhase.h"

import opensf.common.formatting;

using namespace Common;

void Reliability::NodeUpgradePhase::WriteToTextWriter(TextWriter & w, Enum const& value)
{
    WriteEnum(w, value);
}
