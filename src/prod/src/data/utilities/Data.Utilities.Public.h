// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#if !PLATFORM_UNIX
#include <sal.h>
#endif
#include <ktl.h>
import opensf.ktl.tasks;
import opensf.ktl.filestream;
#include "FabricRuntime_.h"
#include "Common/Common.h"
#include <KComAdapter.h>

#include "../data.public.h"

#include "FileTypes.h"
#include "ComOperationTypes.h"
#include "LockTypes.h"
