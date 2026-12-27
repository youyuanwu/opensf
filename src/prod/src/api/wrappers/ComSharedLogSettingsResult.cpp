// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComUnknownBase.h"
#include "Common/ScopedHeap.h"

import opensf.api.store;

#include "api/wrappers/ComSharedLogSettingsResult.h"

using namespace Api;
using namespace Common;

ComSharedLogSettingsResult::ComSharedLogSettingsResult(ISharedLogSettingsResultPtr const & impl)
    : impl_(impl)
{
}

ComSharedLogSettingsResult::~ComSharedLogSettingsResult()
{
}

const KTLLOGGER_SHARED_LOG_SETTINGS * STDMETHODCALLTYPE ComSharedLogSettingsResult::get_Settings()
{
    auto publicSettings = heap_.AddItem<KTLLOGGER_SHARED_LOG_SETTINGS>();
    impl_->ToPublicApi(heap_, *publicSettings);

    return publicSettings.GetRawPointer();
}
