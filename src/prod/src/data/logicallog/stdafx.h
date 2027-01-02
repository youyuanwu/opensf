// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "AllocationTags.h"

#if defined(UDRIVER)
import opensf.ktl.logger.shim;
#endif

// Public headers and their dependencies.
#include "LogicalLog.Public.h"

// Internal headers.
#include "LogManagerHandle.h"
#include "LogicalLogKIoBufferStream.h"
#include "LogicalLogBuffer.h"
#include "LogicalLogOperationResults.h"
#include "LogicalLogReadTask.h"
#include "LogicalLogReadContext.h"
#include "ReadAsyncResults.h"
#include "LogicalLogStream.h"
#include "LogicalLog.h"
#include "LogicalLogInfo.h"
#include "PhysicalLog.h"
#include "PhysicalLogHandle.h"
