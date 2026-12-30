// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "VersionTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;
using namespace Data::Utilities;

void Diagnostics::Validate(ktl::StatusCode status)
{
    THROW_ON_FAILURE(status);
}

void Diagnostics::GetExceptionStackTrace(
    /* [in] */ ktl::Exception const & exception,
    /* [out] */ KDynStringA& stackString)
{
    auto exc = const_cast<ktl::Exception *>(&exception);

    // Not asserting on return value in case ToString is called after KTL deinitialization
    // In that case, stackString will remain empty
    exc->ToString(stackString);

}

std::uint64_t Diagnostics::GetProcessMemoryUsageBytes()
{
#if defined(PLATFORM_UNIX)
    return 0;
#else
    HANDLE hProcess;
    PROCESS_MEMORY_COUNTERS pmc;

    hProcess = OpenProcess(
        PROCESS_QUERY_INFORMATION | PROCESS_VM_READ,
        false,
        GetCurrentProcessId());

    CODING_ERROR_ASSERT(GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc)) != false);

    return static_cast<std::uint64_t>(pmc.WorkingSetSize);
#endif
}
