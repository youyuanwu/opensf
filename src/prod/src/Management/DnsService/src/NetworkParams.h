// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

namespace DNS
{
    using ::_delete;

    class NetworkParams :
        public KShared<NetworkParams>,
        public INetworkParams
    {
        K_FORCE_SHARED(NetworkParams);
        K_SHARED_INTERFACE_IMP(INetworkParams);

    public:
        static void Create(
            /* [out] */ NetworkParams::SPtr& spParams,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsTracer& tracer
        );

    private:
        NetworkParams(
            /* [in] */ IDnsTracer& tracer
        );

    public:
        // INetworkParams Impl.
        virtual const KArray<std::uint32_t>& DnsServers() const override { return _arrDnsServers; }
        virtual const KArray<KString::SPtr> DnsSearchList() const override { return _arrDnsSearchList; }

    public:
        void Initialize();

        static void GetSearchList(
            /* [out] */ KArray<KString::SPtr>& arrSearchList,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsTracer& tracer
        );

        static void GetDnsServerList(
            /* [out] */ KArray<std::uint32_t>& arrDnsServers,
            /* [in] */ KAllocator& allocator
        );

    private:
        KArray<std::uint32_t> _arrDnsServers;
        KArray<KString::SPtr> _arrDnsSearchList;
        IDnsTracer& _tracer;
    };
}
