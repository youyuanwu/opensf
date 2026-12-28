// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.formatting;
import opensf.servicemodel.failover;

using namespace Common;

void Reliability::NodeUpgradePhase::WriteToTextWriter(TextWriter & w, Enum const& value)
{
    WriteEnum(w, value);
}
