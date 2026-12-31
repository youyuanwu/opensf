// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

import opensf.win32.scalars;

namespace DNS
{
    #define WSTR(value__) KMemRef(1, (PVOID) ((((LPCWSTR)value__) != nullptr) ? ((LPCWSTR)value__) : L""))

    #define STR(value__) KMemRef(0, (PVOID) ((((LPCSTR)value__) != nullptr) ? ((LPCSTR)value__) : ""))

    enum DnsTraceLevel
    {
        DnsTraceLevel_Noise = 1,
        DnsTraceLevel_Info,
        DnsTraceLevel_Warning,
        DnsTraceLevel_Error
    };

    struct IDnsTracer
    {
        K_SHARED_INTERFACE(IDnsTracer);

    public:
        virtual void Trace(
            /* [in] */ DnsTraceLevel level,
            /* [in] */ LPCSTR szFormat,
            /* [in] */ KVariant arg1 = KVariant(),
            /* [in] */ KVariant arg2 = KVariant(),
            /* [in] */ KVariant arg3 = KVariant(),
            /* [in] */ KVariant arg4 = KVariant()
        ) = 0;

        virtual void TracesDnsServiceStartingOpen(
            /* [in] */ std::uint32_t port
        ) = 0;

        virtual void TraceDnsExchangeOpRemoteResolve(
            /* [in] */ std::uint32_t count
        ) = 0;

        virtual void TraceDnsExchangeOpReadQuestion(
            /* [in] */ std::uint32_t count
        ) = 0;

        virtual void TraceDnsExchangeOpFabricResolve(
            /* [in] */ std::uint32_t count
        ) = 0;
    };
}


