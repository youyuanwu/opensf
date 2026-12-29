// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "AllocationTags.h"

#include "TransactionalReplicator.Public.h"
#include "../logicallog/LogicalLog.Public.h" // SFStatus.h requires ktl.h

#include <SfStatus.h>

// External dependencies
#include "./common/TransactionalReplicator.Common.Internal.h"
#include "./statemanager/StateManager.Internal.h"
#include "./loggingreplicator/LoggingReplicator.Internal.h"

#include "RuntimeFolders.h"
#include "TransactionalReplicatorContexts.h"
#include "ComProxyDataLossHandler.h"
#include "ComOperationDataStream.h"
#include "ComProxyOperation.h"
#include "ComProxyOperationDataStream.h"
#include "ComProxyOperationStream.h"
#include "ComStateProvider.h"
#include "ComProxyStateReplicator.h"
#include "ComTransactionalReplicator.h"
#include "ComTransactionalReplicatorFactory.h"
#include "ComProxyStateProvider2Factory.h"

