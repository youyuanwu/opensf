// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ComRuntimeTypes.h"

// External dependencies
// Test headers
#include "../../testcommon/TestCommon.Public.h"
#include "../../txnreplicator/testcommon/TransactionalReplicator.TestCommon.Public.h"

// Helper macro's used by the tests which need a partitioned replica id trace type
#define TEST_TRACE_BEGIN(testName) \
        Trace.WriteWarning(TraceComponent, "{0} Begin Test Case: {1}", prId_->TraceId, testName); \
        KFinally([&]() { Trace.WriteWarning(TraceComponent, "{0} Finishing Test Case {1}", prId_->TraceId, testName); }); \

namespace Data
{
    namespace Integration
    {
        using ::_delete;
    }
}

#include "../../integration/TestBackupCallbackHandler.h"
#include "ComStateProviderFactory.h"
#include "Helper.h"

#include "../../integration/Replica.h"
