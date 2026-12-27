// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComUnknownBase.h"
#include "Common/ScopedHeap.h"

import opensf.api.store;

#include "api/wrappers/ComEseLocalStoreSettingsResult.h"

using namespace Api;
using namespace Common;

ComEseLocalStoreSettingsResult::ComEseLocalStoreSettingsResult(IEseLocalStoreSettingsResultPtr const & impl)
    : impl_(impl)
{
}

ComEseLocalStoreSettingsResult::~ComEseLocalStoreSettingsResult()
{
}

const FABRIC_ESE_LOCAL_STORE_SETTINGS * STDMETHODCALLTYPE ComEseLocalStoreSettingsResult::get_Settings()
{
    auto publicSettings = heap_.AddItem<FABRIC_ESE_LOCAL_STORE_SETTINGS>();
    impl_->ToPublicApi(heap_, *publicSettings);

    return publicSettings.GetRawPointer();
}
