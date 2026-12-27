// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LogTypes.h"
#include "FakePhysicalLog.h"

import std;
import opensf.common.tracing;

using namespace Data::Log;

FakePhysicalLog::FakePhysicalLog() {}
FakePhysicalLog::~FakePhysicalLog() {}

KDefineDefaultCreate(FakePhysicalLog, fakePhysicalLog);
