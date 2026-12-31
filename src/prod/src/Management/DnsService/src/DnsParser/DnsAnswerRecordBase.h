// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
#include "BinaryReader.h"
#include "BinaryWriter.h"

namespace DNS
{
    using ::_delete;

    class DnsAnswerRecordBase :
        public KShared<DnsAnswerRecordBase>,
        public IDnsRecord
    {
        K_FORCE_SHARED_WITH_INHERITANCE(DnsAnswerRecordBase);
        K_SHARED_INTERFACE_IMP(IDnsRecord);

    protected:
        DnsAnswerRecordBase(
            /* [in] */ std::uint16_t type,
            /* [in] */ IDnsRecord& question
        );

    public:
        static bool DeserializeHeader(
            /* [out] */ std::uint16_t& type,
            /* [out] */ std::uint16_t& rdLength,
            /* [in] */ BinaryReader& reader
        );

    public:
        // IDnsRecord Impl.
        virtual std::uint16_t Type() const override { return _type; }
        virtual KString& Name() const override { return _question.Name(); }
        virtual DnsTextEncodingType Encoding() const override { return _question.Encoding(); }

    protected:
        bool Serialize(
            /* [in] */ BinaryWriter& writer,
            /* [in] */ std::uint32_t ttl,
            /* [in] */ std::uint16_t nClass = 1
        ) const;

    protected:
        const std::uint16_t _type;
        IDnsRecord& _question;
    };

    class DnsAnswerUnsupportedRecord :
        public DnsAnswerRecordBase
    {
        K_FORCE_SHARED(DnsAnswerUnsupportedRecord);

    public:
        static void Create(
            /* [out] */ DnsAnswerUnsupportedRecord::SPtr& spRecord,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsRecord& question,
            /* [in] */ std::uint16_t type
        );

    private:
        DnsAnswerUnsupportedRecord(
            /* [in] */ IDnsRecord& question,
            /* [in] */ std::uint16_t type
        );

    public:
        virtual PVOID ValuePtr() { return nullptr; }
        virtual KString::SPtr DebugString() const { return nullptr; }
    };
}
