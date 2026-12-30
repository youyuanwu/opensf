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
            /* [out] */ DnsParser::SPtr& spDnsParser,
            /* [in] */ KAllocator& allocator
        );

    public:
        // IDnsParser Impl.
        virtual bool Serialize(
            /* [out] */ KBuffer& buffer,
            /* [out] */ ULONG& numberOfBytesWritten,
            /* [in] */ IDnsMessage& message,
            /* [in] */ ULONG ttl,
            /* [in] */ DnsTextEncodingType encodingType
        ) const override;

        virtual bool Deserialize(
            /* [out] */ IDnsMessage::SPtr& message,
            /* [in] */ KBuffer& buffer,
            /* [in] */ ULONG numberOfBytes,
            /* [in] */ bool fIncludeUnsupportedRecords = false
        ) const override;

        virtual bool GetHeader(
            /* [out] */ USHORT& id,
            /* [out] */ USHORT& flags,
            /* [out] */ USHORT& questionCount,
            /* [out] */ USHORT& answerCount,
            /* [out] */ USHORT& nsCount,
            /* [out] */ USHORT& adCount,
            /* [in] */ KBuffer& buffer,
            /* [in] */ ULONG numberOfBytes
        ) const override;

        virtual bool SetHeader(
            /* [in] */ KBuffer& buffer,
            /* [in] */ USHORT id,
            /* [in] */ USHORT flags,
            /* [in] */ USHORT qdCount,
            /* [in] */ USHORT anCount,
            /* [in] */ USHORT nsCount,
            /* [in] */ USHORT adCount
        ) const override;

        virtual IDnsMessage::SPtr CreateQuestionMessage(
            /* [in] */ USHORT id,
            /* [in] */ KString& strQuestion,
            /* [in] */ DnsRecordType type,
            /* [in] */ DnsTextEncodingType encodingType
        ) const override;

        virtual IDnsRecord::SPtr CreateRecordA(
            /* [in] */ IDnsRecord& question,
            /* [in] */ ULONG address
        ) const override;

        virtual IDnsRecord::SPtr CreateRecordTxt(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strText
        ) const override;

        virtual IDnsRecord::SPtr CreateRecordSrv(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strHost,
            /* [in] */ USHORT port
        ) const override;
    };
}
