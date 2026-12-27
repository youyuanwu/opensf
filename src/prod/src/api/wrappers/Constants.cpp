// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "api/wrappers/Constants.h"

import std;

namespace Api
{
    Common::GlobalWString Constants::FabricClientTrace = Common::make_global<std::wstring>(L"FabricClient");
}
