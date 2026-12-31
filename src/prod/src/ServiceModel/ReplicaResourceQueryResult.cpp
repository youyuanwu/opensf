// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.servicemodel.modelv2;

using namespace Common;
using namespace ServiceModel;

std::wstring ReplicaResourceQueryResult::CreateContinuationToken() const
{
    return replicaName_;
}
