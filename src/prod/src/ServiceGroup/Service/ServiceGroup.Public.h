// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#ifdef OPENSF_IMPORT_SERVICE_GROUP
#include <HandleValues.h>
#include <Unknwn.h>
#include <sal.h>
#include <winerror.h>

import opensf.fabrictypes.internal;
import opensf.servicegroup.contracts;
#else
#include "FabricCommon.h"
#include "FabricRuntime.h"
#include "FabricClient.h"
#endif

