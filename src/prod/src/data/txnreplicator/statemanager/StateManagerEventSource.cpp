// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "data/utilities/UtilityBase.h"
#include "Common/EnumTrace.h"
#include "Common/EnumTraceMacros.h"
#include "TracingHeaders.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace Common;
using namespace Data::StateManager;

Common::Global<StateManagerEventSource> StateManagerEventSource::Events = Common::make_global<StateManagerEventSource>();
