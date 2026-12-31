// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

import opensf.win32.scalars;

namespace DNS
{
    enum DnsRecordType : std::uint16_t
    {
        DnsRecordTypeA = 1,
        DnsRecordTypeTxt = 16,
        DnsRecordTypeSrv = 33,
        DnsRecordTypeOpt = 41,
        DnsRecordTypeAll = 255
    };

    enum DnsTextEncodingType : std::uint16_t
    {
        DnsTextEncodingTypeInvalid = 1,
        DnsTextEncodingTypeUTF8,
        DnsTextEncodingTypeIDN
    };

    struct IDnsRecord
    {
        K_SHARED_INTERFACE(IDnsRecord);

    public:
        virtual std::uint16_t Type() const = 0;
        virtual KString& Name() const = 0;
        virtual DnsTextEncodingType Encoding() const = 0;
        virtual PVOID ValuePtr() = 0;
        virtual KString::SPtr DebugString() const = 0;
    };

    struct IDnsMessage
    {
        K_SHARED_INTERFACE(IDnsMessage);

    public:
        virtual std::uint16_t Id() const = 0;
        virtual std::uint16_t Flags() const = 0;
        virtual void SetFlags(std::uint16_t flags) = 0;
        virtual KArray<IDnsRecord::SPtr>& Questions() = 0;
        virtual KArray<IDnsRecord::SPtr>& Answers() = 0;
        virtual KString::SPtr ToString() const = 0;
    };

    struct IDnsParser
    {
        K_SHARED_INTERFACE(IDnsParser);

    public:
        virtual bool Serialize(
            /* [out] */ KBuffer& buffer,
            /* [out] */ std::uint32_t& numberOfBytesWritten,
            /* [in] */ IDnsMessage& message,
            /* [in] */ std::uint32_t ttl,
            /* [in] */ DnsTextEncodingType encodingType = DnsTextEncodingTypeUTF8
        ) const = 0;

        virtual bool Deserialize(
            /* [out] */ IDnsMessage::SPtr& message,
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t numberOfBytes,
            /* [in] */ bool fIncludeUnsupportedRecords = false
        ) const = 0;

        virtual bool GetHeader(
            /* [out] */ std::uint16_t& id,
            /* [out] */ std::uint16_t& flags,
            /* [out] */ std::uint16_t& questionCount,
            /* [out] */ std::uint16_t& answerCount,
            /* [out] */ std::uint16_t& nsCount,
            /* [out] */ std::uint16_t& adCount,
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t numberOfBytes
        ) const = 0;

        virtual bool SetHeader(
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint16_t id,
            /* [in] */ std::uint16_t flags,
            /* [in] */ std::uint16_t qdCount,
            /* [in] */ std::uint16_t anCount,
            /* [in] */ std::uint16_t nsCount,
            /* [in] */ std::uint16_t adCount
        ) const = 0;

        virtual IDnsMessage::SPtr CreateQuestionMessage(
            /* [in] */ std::uint16_t id,
            /* [in] */ KString& strQuestion,
            /* [in] */ DnsRecordType type,
            /* [in] */ DnsTextEncodingType encodingType = DnsTextEncodingTypeUTF8
        ) const = 0;

        virtual IDnsRecord::SPtr CreateRecordA(
            /* [in] */ IDnsRecord& question,
            /* [in] */ std::uint32_t address
        ) const = 0;

        virtual IDnsRecord::SPtr CreateRecordTxt(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strText
        ) const = 0;

        virtual IDnsRecord::SPtr CreateRecordSrv(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strHost,
            /* [in] */ std::uint16_t port
        ) const = 0;
    };

    void CreateDnsParser(
        /* [out] */ IDnsParser::SPtr& spDnsParser,
        /* [in] */ KAllocator& allocator
    );

    namespace DnsFlags
    {
        enum DNS_FLAG : std::uint16_t
        {
            RECURSION_AVAILABLE = (1 << 7),
            RECURSION_DESIRED = (1 << 8),
            TRUNCATION = (1 << 9),
            AUTHORITY = (1 << 10),
            RESPONSE = (1 << 15),
        };

        enum DNS_RESPONSE_CODE : std::uint16_t
        {
            RC_NOERROR = 0,
            RC_FORMERR = 1,
            RC_SERVFAIL = 2,
            RC_NXDOMAIN = 3
        };

        void SetFlag(/* [out] */ std::uint16_t& flags, DNS_FLAG flag);
        void UnsetFlag(/* [out] */ std::uint16_t& flags, DNS_FLAG flag);
        bool IsFlagSet(/* [in] */ std::uint16_t flags, DNS_FLAG flag);
        void SetResponseCode(/* [out] */ std::uint16_t& flags, DNS_RESPONSE_CODE code);
        std::uint16_t GetResponseCode(/* [in] */ std::uint16_t flags);
        bool IsSuccessResponseCode(/* [in] */ std::uint16_t rc);
    };
}
