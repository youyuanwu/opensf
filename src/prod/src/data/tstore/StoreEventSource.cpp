// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DiagnosticTypes.h"
#include "Constants.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace Common;
using namespace Data::TStore;

Common::Global<StoreEventSource> StoreEventSource::Events = Common::make_global<StoreEventSource>();
