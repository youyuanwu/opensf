// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSignal.h"

#include <pthread.h>
#include <signal.h>
#include "Common/AssertWF.h"
#include "Common/macro.h"

import std;
import opensf.common.formatting;

using namespace Common;

void SigUtil::BlockSignalOnCallingThread(int sig)
{
    sigset_t sset; // NOLINT(misc-include-cleaner) - POSIX provides sigset_t via <signal.h>, not a public bits header.
    sigemptyset(&sset);
    sigaddset(&sset, sig);

    ZeroRetValAssert(pthread_sigmask(SIG_BLOCK, &sset, nullptr));
}
