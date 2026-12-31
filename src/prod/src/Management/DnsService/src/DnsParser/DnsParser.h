// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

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
            /* [out] */ std::uint32_t& numberOfBytesWritten,
            /* [in] */ IDnsMessage& message,
            /* [in] */ std::uint32_t ttl,
            /* [in] */ DnsTextEncodingType encodingType
        ) const override;

        virtual bool Deserialize(
            /* [out] */ IDnsMessage::SPtr& message,
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t numberOfBytes,
            /* [in] */ bool fIncludeUnsupportedRecords = false
        ) const override;

        virtual bool GetHeader(
            /* [out] */ std::uint16_t& id,
            /* [out] */ std::uint16_t& flags,
            /* [out] */ std::uint16_t& questionCount,
            /* [out] */ std::uint16_t& answerCount,
            /* [out] */ std::uint16_t& nsCount,
            /* [out] */ std::uint16_t& adCount,
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t numberOfBytes
        ) const override;

        virtual bool SetHeader(
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint16_t id,
            /* [in] */ std::uint16_t flags,
            /* [in] */ std::uint16_t qdCount,
            /* [in] */ std::uint16_t anCount,
            /* [in] */ std::uint16_t nsCount,
            /* [in] */ std::uint16_t adCount
        ) const override;

        virtual IDnsMessage::SPtr CreateQuestionMessage(
            /* [in] */ std::uint16_t id,
            /* [in] */ KString& strQuestion,
            /* [in] */ DnsRecordType type,
            /* [in] */ DnsTextEncodingType encodingType
        ) const override;

        virtual IDnsRecord::SPtr CreateRecordA(
            /* [in] */ IDnsRecord& question,
            /* [in] */ std::uint32_t address
        ) const override;

        virtual IDnsRecord::SPtr CreateRecordTxt(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strText
        ) const override;

        virtual IDnsRecord::SPtr CreateRecordSrv(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strHost,
            /* [in] */ std::uint16_t port
        ) const override;
    };
}
