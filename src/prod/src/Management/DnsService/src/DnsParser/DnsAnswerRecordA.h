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

    class DnsAnswerRecordA :
        public DnsAnswerRecordBase
    {
        K_FORCE_SHARED(DnsAnswerRecordA);

    public:
        static void Create(
            /* [out] */ DnsAnswerRecordA::SPtr& spRecord,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsRecord& question,
            /* [in] */ std::uint32_t address
        );

    private:
        DnsAnswerRecordA(
            /* [in] */ IDnsRecord& question,
            /* [in] */ std::uint32_t address
        );

    public:
        static bool Deserialize(
            /* [out] */ DnsAnswerRecordA::SPtr& spRecord,
            /* [in] */ KAllocator& allocator,
            /* [in] */ BinaryReader& reader,
            /* [in] */ IDnsRecord& question
        );

    public:
        virtual PVOID ValuePtr() override { return static_cast<PVOID>(&_address); }
        virtual KString::SPtr DebugString() const override;

        std::uint32_t Address() const { return _address; }

        bool Serialize(
            /* [in] */ BinaryWriter& writer,
            /* [in] */ std::uint32_t ttl
        ) const;

    private:
        std::uint32_t _address;
    };
}
