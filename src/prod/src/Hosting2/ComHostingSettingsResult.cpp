// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"

import opensf.fabrictypes.internal;
import opensf.hosting.config;

using namespace Hosting2;

ComHostingSettingsResult::ComHostingSettingsResult()
    : settings_(heap_.AddItem<FABRIC_HOSTING_SETTINGS>())
{
    HostingConfig::GetConfig().ToPublicApi(heap_, *settings_);
}

ComHostingSettingsResult::~ComHostingSettingsResult() = default;
