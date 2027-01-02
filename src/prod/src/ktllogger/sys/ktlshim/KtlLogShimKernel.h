// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include "minmax.h"
import opensf.ktl.instrumentation;

import opensf.ktl.logical_log;

#if defined(UDRIVER) || defined(KDRIVER)
#include "DevIoUmKm.h"
#include "KtlLogMarshal.h"
#endif

#include "MBInfoAccess.h"
#include "servicewrapper.h"
#include "GlobalObj.h"

#include "shimkm.h"
