// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "retail/native/FabricCommon/TraceWrapper.Linux.h"

#include <signal.h>
#include <sys/resource.h>
#include <unistd.h>

void __attribute__((constructor)) common_ctor()
{
    // Hosting uses SIGINT as a normal shutdown request. Do not run exit handlers in a signal handler.
    struct sigaction action{};
    action.sa_handler = [](int) { ::_exit(0); };
    action.sa_flags = SA_RESTART;
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, nullptr);

    struct rlimit rl;
    getrlimit(RLIMIT_NOFILE, &rl);
    rl.rlim_cur = rl.rlim_max;
    setrlimit (RLIMIT_NOFILE, &rl);

    signal(SIGPIPE, SIG_IGN);
}

// For KTL linkage: resolve LttngTraceWrapper into TraceWrapper in ServiceFabric
extern "C" void LttngTraceWrapper(
        const char * taskName,
        const char * eventName,
        int level,
        const char * id,
        const char * data)
{
    TraceWrapper(taskName, eventName, level, id, data);
}


