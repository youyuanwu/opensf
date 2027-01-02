// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "FakePhysicalLog.h"
import opensf.ktl.trace;

using namespace Data::Log;

FakePhysicalLog::FakePhysicalLog() {}
FakePhysicalLog::~FakePhysicalLog() {}

KDefineDefaultCreate(FakePhysicalLog, fakePhysicalLog);
