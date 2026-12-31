// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringLiteral.h"

import std;
import opensf.common.tracing;
import opensf.servicemodel.query;

using namespace Common;
using namespace ServiceModel;

StringLiteral const TraceContext("ReplicasResourceQueryDescription");

ReplicasResourceQueryDescription::ReplicasResourceQueryDescription(
    NamingUri && applicationUri,
    NamingUri && serviceName)
    : applicationUri_(std::move(applicationUri))
    , serviceName_(std::move(serviceName))
    , replicaId_(-1)
    , queryPagingDescription_()
{
}

ReplicasResourceQueryDescription::ReplicasResourceQueryDescription(
    NamingUri && applicationUri,
    NamingUri && serviceName,
    std::int64_t replicaId)
    : applicationUri_(std::move(applicationUri))
    , serviceName_(std::move(serviceName))
    , replicaId_(replicaId)
    , queryPagingDescription_()
{
}
