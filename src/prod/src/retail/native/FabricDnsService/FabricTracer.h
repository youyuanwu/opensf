// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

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
            /* [out] */ FabricTracer::SPtr& spTracer,
            /* [in] */ KAllocator& allocator
        );

    public:
        virtual void Trace(
            /* [in] */ DnsTraceLevel level,
            /* [in] */ LPCSTR szFormat,
            /* [in] */ KVariant arg1 = KVariant(),
            /* [in] */ KVariant arg2 = KVariant(),
            /* [in] */ KVariant arg3 = KVariant(),
            /* [in] */ KVariant arg4 = KVariant()
        ) override;

        virtual void TracesDnsServiceStartingOpen(
            /* [in] */ std::uint32_t port
        ) override;

        virtual void TraceDnsExchangeOpRemoteResolve(
            /* [in] */ std::uint32_t count
        ) override;

        virtual void TraceDnsExchangeOpReadQuestion(
            /* [in] */ std::uint32_t count
        ) override;

        virtual void TraceDnsExchangeOpFabricResolve(
            /* [in] */ std::uint32_t count
        ) override;

    private:
        static Common::VariableArgument ToVA(
            /* [in] */ KVariant& arg
        );

    private:
        Common::TextTraceComponent<Common::TraceTaskCodes::DNS> _trace;
        DnsEventSource _eventSource;
    };
}
