// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import opensf.fabrictypes;
#include "Common/ComponentRoot.h"
#include "Common/ScopedHeap.h"
#include "api/definitions/IStatefulServiceReplicaStatusResult.h"

import std;
import opensf.servicemodel.query;

#include "KeyValueStoreQueryResultWrapper.h"

using namespace std;
using namespace Common;
using namespace ServiceModel;
using namespace Store;

KeyValueStoreQueryResultWrapper::KeyValueStoreQueryResultWrapper(
    shared_ptr<KeyValueStoreQueryResult> && queryResult)
    : queryResult_(queryResult)
{
}

void KeyValueStoreQueryResultWrapper::GetResult(
    /* [in][out] */ ScopedHeap & heap,
    /* [out] */ FABRIC_REPLICA_STATUS_QUERY_RESULT & result)
{
    queryResult_->ToPublicApi(heap, result);
}
