// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsHostTypes.h"
#include "FabricTracer.h"

import std;
import opensf.common.tracing;

using namespace DNS;

Common::StringLiteral const ServiceName("Trace");

/*static*/
void FabricTracer::Create(
    /* [out] */ FabricTracer::SPtr& spTracer,
    /* [in] */ KAllocator& allocator
)
{
    spTracer = _new(TAG, allocator) FabricTracer();
    KInvariant(spTracer != nullptr);
}

FabricTracer::FabricTracer(
)
{
}

FabricTracer::~FabricTracer()
{
}

void FabricTracer::Trace(
    /* [in] */ DnsTraceLevel level,
    /* [in] */ LPCSTR szFormat,
    /* [in] */ KVariant arg1,
    /* [in] */ KVariant arg2,
    /* [in] */ KVariant arg3,
    /* [in] */ KVariant arg4
)
{
    size_t size = strlen(szFormat);
    if (size == 0)
    {
        return;
    }

    Common::StringLiteral format(szFormat, &szFormat[size - 1]);

    switch (level)
    {
    case DnsTraceLevel_Noise:
        _trace.WriteNoise(ServiceName, format, ToVA(arg1), ToVA(arg2), ToVA(arg3), ToVA(arg4));
        break;

    case DnsTraceLevel_Info:
        _trace.WriteInfo(ServiceName, format, ToVA(arg1), ToVA(arg2), ToVA(arg3), ToVA(arg4));
        break;

    case DnsTraceLevel_Warning:
        _trace.WriteWarning(ServiceName, format, ToVA(arg1), ToVA(arg2), ToVA(arg3), ToVA(arg4));
        break;

    case DnsTraceLevel_Error:
        _trace.WriteError(ServiceName, format, ToVA(arg1), ToVA(arg2), ToVA(arg3), ToVA(arg4));
        break;
    }
}

void FabricTracer::TracesDnsServiceStartingOpen(
    /* [in] */ std::uint32_t port
)
{
    _eventSource.DnsServiceStartingOpen(port);
}

void FabricTracer::TraceDnsExchangeOpRemoteResolve(
    /* [in] */ std::uint32_t count
)
{
    _eventSource.DnsExchangeOpRemoteResolve(count);
}

void FabricTracer::TraceDnsExchangeOpReadQuestion(
    /* [in] */ std::uint32_t count
)
{
    _eventSource.DnsExchangeOpReadQuestion(count);
}


void FabricTracer::TraceDnsExchangeOpFabricResolve(
    /* [in] */ std::uint32_t count
)
{
    _eventSource.DnsExchangeOpFabricResolve(count);
}

/*static*/
Common::VariableArgument FabricTracer::ToVA(
    /* [in] */ KVariant& arg
)
{
    switch (arg.Type())
    {
    case KVariant::Type_KMemRef:
    {
        KMemRef ref = static_cast<KMemRef>(arg);
        if (ref._Size == 0)
        {
            return Common::VariableArgument(static_cast<LPCSTR>(ref._Address));
        }
        else
        {
            return Common::VariableArgument(static_cast<LPCWSTR>(ref._Address));
        }
    }

    case KVariant::Type_BOOLEAN:
        return Common::VariableArgument(static_cast<std::uint8_t>(arg));

    case KVariant::Type_LONG:
        return Common::VariableArgument(static_cast<std::int32_t>(arg));

    case KVariant::Type_ULONG:
        return Common::VariableArgument(static_cast<std::uint32_t>(arg));

    case KVariant::Type_LONGLONG:
        return Common::VariableArgument(static_cast<std::int64_t>(arg));

    case KVariant::Type_ULONGLONG:
        return Common::VariableArgument(static_cast<std::uint64_t>(arg));

    case KVariant::Type_GUID:
        return Common::VariableArgument(Common::Guid(static_cast<GUID>(arg)));
    }

    return Common::VariableArgument();
}
