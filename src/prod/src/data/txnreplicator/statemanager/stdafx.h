// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include "AllocationTags.h"

// External dependencies
#if defined(PLATFORM_UNIX)
#include "Common/Common.h"
#endif
#include "ktl.h" // SFStatus.h requires
#include <SfStatus.h>
#include "../../data.public.h"
#include "../../utilities/Data.Utilities.Public.h"
#include "../common/TransactionalReplicator.Common.Public.h"
#include "../common/TransactionalReplicator.Common.Internal.h"

// Test external dependencies
#include "../../testcommon/TestCommon.Public.h"

// StateManager public
#include "StateManager.Public.h"

// Internal usage
#include "StateManager.Internal.h"
#include "ManagerTypes.h"


// The following are test headers
#include "FaultStateProviderType.h"
#include "TestOperationContext.h"
#include "TestOperation.h"
#include "TestLockContext.h"
#include "TestOperationDataStream.h"
#include "TestReplicatedOperation.h"
#include "TestTransaction.h"
#include "TestStateProviderFactory.h"
#include "TestStateProviderProperties.h"
#include "TestStateProvider.h"
#include "TestHelper.h"
#include "MockLoggingReplicator.h"
#include "TestTransactionManager.h"
#include "TestCheckpointFileReadWrite.h"
#include "StateManagerTestBase.h"
#include "TestStateManagerChangeHandler.h"
