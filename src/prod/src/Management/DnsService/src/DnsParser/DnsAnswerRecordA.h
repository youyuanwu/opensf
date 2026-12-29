// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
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
            DnsAnswerRecordA::SPtr& spRecord,
            KAllocator& allocator,
            IDnsRecord& question,
            ULONG address
        );

    private:
        DnsAnswerRecordA(
            IDnsRecord& question,
            ULONG address
        );

    public:
        static bool Deserialize(
            DnsAnswerRecordA::SPtr& spRecord,
            KAllocator& allocator,
            BinaryReader& reader,
            IDnsRecord& question
        );

    public:
        virtual PVOID ValuePtr() override { return static_cast<PVOID>(&_address); }
        virtual KString::SPtr DebugString() const override;

        ULONG Address() const { return _address; }

        bool Serialize(
            BinaryWriter& writer,
            ULONG ttl
        ) const;

    private:
        ULONG _address;
    };
}
