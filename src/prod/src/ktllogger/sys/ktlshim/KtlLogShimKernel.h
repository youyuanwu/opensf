// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <ktl.h>
#include <ktrace.h>
#include "minmax.h"
import opensf.ktl.instrumentation;

#include "KtlPhysicalLog.h"
#include <KtlLogPath.h>
#include "../inc/ktllogger.h"
#include "../inc/KLogicalLog.h"

#if defined(UDRIVER) || defined(KDRIVER)
#include "DevIoUmKm.h"
#include "KtlLogMarshal.h"
#endif

#include "MBInfoAccess.h"
#include "servicewrapper.h"
#include "GlobalObj.h"

#include "shimkm.h"
