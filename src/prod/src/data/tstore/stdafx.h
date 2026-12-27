// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#if !defined(PLATFORM_UNIX)
#include <sal.h>
#endif
#include "Common/Common.h"
#include <ktl.h>
#include <KTpl.h>
#include <kPriorityQueue.h>

// External dependencies
#include "../data.public.h"
#include "../utilities/Data.Utilities.Public.h"
#include "../txnreplicator/common/TransactionalReplicator.Common.Public.h"
#include "../txnreplicator/statemanager/StateManager.Public.h"
#include "../txnreplicator/TransactionalReplicator.Public.h"
#include "../txnreplicator/loggingreplicator/VersionManager.Public.h"
#include <SfStatus.h>
#include "../common/DataCommon.h"

#include "StoreTestTypes.h"

#include "SharedLong.h"
#include "DataStructures.Perf.h"
#include "TStorePerfTestBase.h"
