// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/ComponentConfig.h"
#include "Common/Config.h"
#include "Common/ConfigStore.h"
#include "Common/GlobalFwd.h"
#include "Common/StringLiteral.h"

namespace Common
{
    // An empty configuration that forces the load of configuration files at the entry point of Fabric DLLs
    class DllConfig : Common::ComponentConfig
    {
        DECLARE_SINGLETON_COMPONENT_CONFIG(DllConfig, "DllConfig")
    };
}
