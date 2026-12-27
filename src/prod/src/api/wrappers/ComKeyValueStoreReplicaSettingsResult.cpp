// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <FabricRuntime.h>
#include <FabricRuntime_.h>
#include "Common/ComUnknownBase.h"
#include "Common/ScopedHeap.h"

import opensf.api.store;

#include "api/wrappers/ComKeyValueStoreReplicaSettingsResult.h"

using namespace Api;
using namespace Common;

ComKeyValueStoreReplicaSettingsResult::ComKeyValueStoreReplicaSettingsResult(IKeyValueStoreReplicaSettingsResultPtr const & impl)
    : impl_(impl)
{
}

ComKeyValueStoreReplicaSettingsResult::~ComKeyValueStoreReplicaSettingsResult()
{
}

const FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS * STDMETHODCALLTYPE ComKeyValueStoreReplicaSettingsResult::get_Settings()
{
    auto publicSettings = heap_.AddItem<FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS>();
    impl_->ToPublicApi(heap_, *publicSettings);

    return publicSettings.GetRawPointer();
}
