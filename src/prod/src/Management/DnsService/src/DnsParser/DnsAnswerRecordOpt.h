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

    class DnsAnswerRecordOpt :
        public DnsAnswerRecordBase
    {
        K_FORCE_SHARED(DnsAnswerRecordOpt);

    public:
        static void Create(
            /* [out] */ DnsAnswerRecordOpt::SPtr& spRecord,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsRecord& question,
            /* [in] */ std::uint16_t size
        );

    private:
        DnsAnswerRecordOpt(
            /* [in] */ IDnsRecord& question,
            /* [in] */ std::uint16_t size
        );

    public:
        virtual PVOID ValuePtr() override { return static_cast<PVOID>(&_size); }
        virtual KString::SPtr DebugString() const override { return nullptr; }

        std::uint16_t Size() const { return _size; }

        bool Serialize(
            /* [in] */ BinaryWriter& writer,
            /* [in] */ std::uint32_t ttl = 0
        ) const;

    private:
        std::uint16_t _size;
    };
}
