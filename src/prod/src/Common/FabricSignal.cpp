// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FabricSignal.h"

#include <cerrno>
#include <signal.h>
#include "Common/AssertWF.h"
#include "Common/macro.h"
#include "Common/VariableArgument.h"

using namespace Common;

void SigUtil::BlockSignalOnCallingThread(int sig)
{
    sigset_t sset; // NOLINT(misc-include-cleaner) - POSIX provides sigset_t via <signal.h>, not a public bits header.
    sigemptyset(&sset);
    sigaddset(&sset, sig);

    auto retval = pthread_sigmask(SIG_BLOCK, &sset, nullptr);
    auto err = errno;
    ASSERT_IF(retval, "pthread_sigmask failed: retval = {0}, errno = {1}", retval, err);
}

void SigUtil::BlockAllFabricSignalsOnCallingThread()
{
    sigset_t sset;
    sigemptyset(&sset);
    sigaddset(&sset, FABRIC_SIGNO_TIMER);
    sigaddset(&sset, FABRIC_SIGNO_LEASE_TIMER);

    auto retval = pthread_sigmask(SIG_BLOCK, &sset, nullptr);
    auto err = errno;
    ASSERT_IF(retval, "pthread_sigmask failed: retval = {0}, errno = {1}", retval, err);
}
