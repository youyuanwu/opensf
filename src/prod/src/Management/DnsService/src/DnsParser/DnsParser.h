// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace DNS
{
    using ::_delete;

    class DnsParser :
        public KShared<DnsParser>,
        public IDnsParser
    {
        K_FORCE_SHARED(DnsParser);
        K_SHARED_INTERFACE_IMP(IDnsParser);

    public:
        static void Create(
            DnsParser::SPtr& spDnsParser,
            KAllocator& allocator
        );

    public:
        // IDnsParser Impl.
        virtual bool Serialize(
            KBuffer& buffer,
            ULONG& numberOfBytesWritten,
            IDnsMessage& message,
            ULONG ttl,
            DnsTextEncodingType encodingType
        ) const override;

        virtual bool Deserialize(
            IDnsMessage::SPtr& message,
            KBuffer& buffer,
            ULONG numberOfBytes,
            bool fIncludeUnsupportedRecords = false
        ) const override;

        virtual bool GetHeader(
            USHORT& id,
            USHORT& flags,
            USHORT& questionCount,
            USHORT& answerCount,
            USHORT& nsCount,
            USHORT& adCount,
            KBuffer& buffer,
            ULONG numberOfBytes
        ) const override;

        virtual bool SetHeader(
            KBuffer& buffer,
            USHORT id,
            USHORT flags,
            USHORT qdCount,
            USHORT anCount,
            USHORT nsCount,
            USHORT adCount
        ) const override;

        virtual IDnsMessage::SPtr CreateQuestionMessage(
            USHORT id,
            KString& strQuestion,
            DnsRecordType type,
            DnsTextEncodingType encodingType
        ) const override;

        virtual IDnsRecord::SPtr CreateRecordA(
            IDnsRecord& question,
            ULONG address
        ) const override;

        virtual IDnsRecord::SPtr CreateRecordTxt(
            IDnsRecord& question,
            KString& strText
        ) const override;

        virtual IDnsRecord::SPtr CreateRecordSrv(
            IDnsRecord& question,
            KString& strHost,
            USHORT port
        ) const override;
    };
}
