// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include "DnsAnswerRecordBase.h"

namespace DNS
{
    using ::_delete;

    class DnsAnswerRecordSrv :
        public DnsAnswerRecordBase
    {
        K_FORCE_SHARED(DnsAnswerRecordSrv);

    public:
        static void Create(
            /* [out] */ DnsAnswerRecordSrv::SPtr& spRecord,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strHost,
            /* [in] */ std::uint16_t port
        );

    private:
        DnsAnswerRecordSrv(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strHost,
            /* [in] */ std::uint16_t port
        );

    public:
        virtual PVOID ValuePtr() override { return static_cast<PVOID>(&_port); }
        virtual KString::SPtr DebugString() const override;

        KString& Host() const { return *_spHost; }
        std::uint16_t Port() const { return _port; }

    public:
        bool Serialize(
            /* [in] */ BinaryWriter& writer,
            /* [in] */ std::uint32_t ttl
        ) const;

    private:
        std::uint16_t _port;
        KString::SPtr _spHost;
    };
}
