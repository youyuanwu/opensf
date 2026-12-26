// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.servicemodel.manifest;

using namespace std;
using namespace Common;
using namespace ServiceModel;

ClusterHealthPolicies::ClusterHealthPolicies()
    : ApplicationHealthPolicies()
    , ClusterHealthPolicyEntry()
{
}
