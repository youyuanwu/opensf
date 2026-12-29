// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "data/utilities/StorageDiagnostics.h"
#include "RCREventSource.h"

import std;
import opensf.common.tracing;

using namespace Data::Interop;
using namespace Common;

Common::Global<RCREventSource> RCREventSource::Events = Common::make_global<RCREventSource>();