// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

namespace DNS
{
#if !defined(PLATFORM_UNIX)
    struct HandleSPtr
    {
        HANDLE InvalidValue;
        HANDLE Handle;

        void Cleanup()
        {
            if (Handle != InvalidValue)
            {
                CloseHandle(Handle);
                Handle = InvalidValue;
            }
        }

        HandleSPtr(/* [in] */ HANDLE handle, /* [in][optional] */ HANDLE invalidValue) :
            Handle(handle), InvalidValue(invalidValue)
        {}

        ~HandleSPtr()
        {
            Cleanup();
        }
    };
#endif

    void ExecuteCommandLine(
        /* [in] */ std::string const & cmdline,
        /* [out] */ std::string & output,
        /* [in] */ std::uint32_t timeoutInSec,
        /* [in] */ IDnsTracer & tracer);
}
