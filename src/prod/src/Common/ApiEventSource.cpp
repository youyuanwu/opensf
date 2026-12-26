// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ApiEventSource.h"
#include "Common/Global.h"

using namespace std;
using namespace Common;

Global<ApiEventSource> ApiEventSource::Events = make_global<ApiEventSource>();
