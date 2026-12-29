// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "FakePhysicalLog.h"
#include <ktrace.h>

using namespace Data::Log;

FakePhysicalLog::FakePhysicalLog() {}
FakePhysicalLog::~FakePhysicalLog() {}

KDefineDefaultCreate(FakePhysicalLog, fakePhysicalLog);
