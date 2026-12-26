// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include "Common/ComponentConfig.h"
#include "Common/Config.h"
#include "Common/ConfigEntry.h"
#include "Common/ConfigEntryUpgradePolicy.h"
#include "Common/ConfigStore.h"
#include "Common/GlobalFwd.h"
#include "Common/RwLock.h"
#include "Common/StringLiteral.h"
#include "Common/TypeTraits.h"

namespace Common
{
    class PaasConfig : ComponentConfig
    {
        DECLARE_SINGLETON_COMPONENT_CONFIG(PaasConfig, "Paas")

        /* -------------- Configuration Security -------------- */

        // X509 certificate store used by fabric for configuration protection
        PUBLIC_CONFIG_ENTRY(std::wstring, L"Paas", ClusterId, L"", ConfigEntryUpgradePolicy::NotAllowed);
    };
}
