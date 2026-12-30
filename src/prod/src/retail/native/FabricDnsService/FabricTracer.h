// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/TextTraceComponent.h"
#include "DnsEventSource.h"

namespace DNS
{
    using ::_delete;

    class FabricTracer :
        public KShared<FabricTracer>,
        public IDnsTracer
    {
        K_FORCE_SHARED(FabricTracer);
        K_SHARED_INTERFACE_IMP(IDnsTracer);

    public:
        static void Create(
            FabricTracer::SPtr& spTracer,
            KAllocator& allocator
        );

    public:
        virtual void Trace(
            DnsTraceLevel level,
            LPCSTR szFormat,
            KVariant arg1 = KVariant(),
            KVariant arg2 = KVariant(),
            KVariant arg3 = KVariant(),
            KVariant arg4 = KVariant()
        ) override;

        virtual void TracesDnsServiceStartingOpen(
            ULONG port
        ) override;

        virtual void TraceDnsExchangeOpRemoteResolve(
            ULONG count
        ) override;

        virtual void TraceDnsExchangeOpReadQuestion(
            ULONG count
        ) override;

        virtual void TraceDnsExchangeOpFabricResolve(
            ULONG count
        ) override;

    private:
        static Common::VariableArgument ToVA(
            KVariant& arg
        );

    private:
        Common::TextTraceComponent<Common::TraceTaskCodes::DNS> _trace;
        DnsEventSource _eventSource;
    };
}
