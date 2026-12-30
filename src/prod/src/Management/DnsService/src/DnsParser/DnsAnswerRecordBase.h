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
            /* [in] */ USHORT type,
            /* [in] */ IDnsRecord& question
        );

    public:
        static bool DeserializeHeader(
            /* [out] */ USHORT& type,
            /* [out] */ USHORT& rdLength,
            /* [in] */ BinaryReader& reader
        );

    public:
        // IDnsRecord Impl.
        virtual USHORT Type() const override { return _type; }
        virtual KString& Name() const override { return _question.Name(); }
        virtual DnsTextEncodingType Encoding() const override { return _question.Encoding(); }

    protected:
        bool Serialize(
            /* [in] */ BinaryWriter& writer,
            /* [in] */ ULONG ttl,
            /* [in] */ USHORT nClass = 1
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
            /* [out] */ DnsAnswerUnsupportedRecord::SPtr& spRecord,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsRecord& question,
            /* [in] */ USHORT type
        );

    private:
        DnsAnswerUnsupportedRecord(
            /* [in] */ IDnsRecord& question,
            /* [in] */ USHORT type
        );

    public:
        virtual PVOID ValuePtr() { return nullptr; }
        virtual KString::SPtr DebugString() const { return nullptr; }
    };
}
