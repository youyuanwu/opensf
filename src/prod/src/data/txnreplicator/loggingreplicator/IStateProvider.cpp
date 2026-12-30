// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ComBaseImports.h"
import opensf.win32.scalars;
#include "Common/ErrorCode.h"
#include "data/utilities/UtilityBase.h"
#include "data/utilities/OperationData.h"
#include "../common/OperationDataStream.h"
#include "StateProviderContexts.h"

import std;
import opensf.fabricruntime;
import opensf.common.tracing;

using namespace ktl;
using namespace Data;
using namespace Data::LoggingReplicator;
using namespace TxnReplicator;

IStateProvider::AsyncOnDataLossContext::AsyncOnDataLossContext()
{
}

IStateProvider::AsyncOnDataLossContext::~AsyncOnDataLossContext()
{
}

IStateProvider::AsyncUpdateEpochContext::AsyncUpdateEpochContext()
{
}

IStateProvider::AsyncUpdateEpochContext::~AsyncUpdateEpochContext()
{
}
