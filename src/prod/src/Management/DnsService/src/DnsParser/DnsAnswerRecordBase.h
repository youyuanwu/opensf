// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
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
            USHORT type,
            IDnsRecord& question
        );

    public:
        static bool DeserializeHeader(
            USHORT& type,
            USHORT& rdLength,
            BinaryReader& reader
        );

    public:
        // IDnsRecord Impl.
        virtual USHORT Type() const override { return _type; }
        virtual KString& Name() const override { return _question.Name(); }
        virtual DnsTextEncodingType Encoding() const override { return _question.Encoding(); }

    protected:
        bool Serialize(
            BinaryWriter& writer,
            ULONG ttl,
            USHORT nClass = 1
        ) const;

    protected:
        const USHORT _type;
        IDnsRecord& _question;
    };

    class DnsAnswerUnsupportedRecord :
        public DnsAnswerRecordBase
    {
        K_FORCE_SHARED(DnsAnswerUnsupportedRecord);

    public:
        static void Create(
            DnsAnswerUnsupportedRecord::SPtr& spRecord,
            KAllocator& allocator,
            IDnsRecord& question,
            USHORT type
        );

    private:
        DnsAnswerUnsupportedRecord(
            IDnsRecord& question,
            USHORT type
        );

    public:
        virtual PVOID ValuePtr() { return nullptr; }
        virtual KString::SPtr DebugString() const { return nullptr; }
    };
}
