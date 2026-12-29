// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "AllocationTags.h"
#include "TransactionTypes.h"
#include "OperationDataStreamContext.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace TxnReplicator;

IOperationDataStream::AsyncGetNextContext::AsyncGetNextContext()
{
}

IOperationDataStream::AsyncGetNextContext::~AsyncGetNextContext()
{
}
