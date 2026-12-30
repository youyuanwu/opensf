// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

import opensf.win32.scalars;

namespace DNS
{
    enum DnsRecordType : USHORT
    {
        DnsRecordTypeA = 1,
        DnsRecordTypeTxt = 16,
        DnsRecordTypeSrv = 33,
        DnsRecordTypeOpt = 41,
        DnsRecordTypeAll = 255
    };

    enum DnsTextEncodingType : USHORT
    {
        DnsTextEncodingTypeInvalid = 1,
        DnsTextEncodingTypeUTF8,
        DnsTextEncodingTypeIDN
    };

    struct IDnsRecord
    {
        K_SHARED_INTERFACE(IDnsRecord);

    public:
        virtual USHORT Type() const = 0;
        virtual KString& Name() const = 0;
        virtual DnsTextEncodingType Encoding() const = 0;
        virtual PVOID ValuePtr() = 0;
        virtual KString::SPtr DebugString() const = 0;
    };

    struct IDnsMessage
    {
        K_SHARED_INTERFACE(IDnsMessage);

    public:
        virtual USHORT Id() const = 0;
        virtual USHORT Flags() const = 0;
        virtual void SetFlags(USHORT flags) = 0;
        virtual KArray<IDnsRecord::SPtr>& Questions() = 0;
        virtual KArray<IDnsRecord::SPtr>& Answers() = 0;
        virtual KString::SPtr ToString() const = 0;
    };

    struct IDnsParser
    {
        K_SHARED_INTERFACE(IDnsParser);

    public:
        virtual bool Serialize(
            KBuffer& buffer,
            ULONG& numberOfBytesWritten,
            IDnsMessage& message,
            ULONG ttl,
            DnsTextEncodingType encodingType = DnsTextEncodingTypeUTF8
        ) const = 0;

        virtual bool Deserialize(
            IDnsMessage::SPtr& message,
            KBuffer& buffer,
            ULONG numberOfBytes,
            bool fIncludeUnsupportedRecords = false
        ) const = 0;

        virtual bool GetHeader(
            USHORT& id,
            USHORT& flags,
            USHORT& questionCount,
            USHORT& answerCount,
            USHORT& nsCount,
            USHORT& adCount,
            KBuffer& buffer,
            ULONG numberOfBytes
        ) const = 0;

        virtual bool SetHeader(
            KBuffer& buffer,
            USHORT id,
            USHORT flags,
            USHORT qdCount,
            USHORT anCount,
            USHORT nsCount,
            USHORT adCount
        ) const = 0;

        virtual IDnsMessage::SPtr CreateQuestionMessage(
            USHORT id,
            KString& strQuestion,
            DnsRecordType type,
            DnsTextEncodingType encodingType = DnsTextEncodingTypeUTF8
        ) const = 0;

        virtual IDnsRecord::SPtr CreateRecordA(
            IDnsRecord& question,
            ULONG address
        ) const = 0;

        virtual IDnsRecord::SPtr CreateRecordTxt(
            IDnsRecord& question,
            KString& strText
        ) const = 0;

        virtual IDnsRecord::SPtr CreateRecordSrv(
            IDnsRecord& question,
            KString& strHost,
            USHORT port
        ) const = 0;
    };

    void CreateDnsParser(
        IDnsParser::SPtr& spDnsParser,
        KAllocator& allocator
    );

    namespace DnsFlags
    {
        enum DNS_FLAG : USHORT
        {
            RECURSION_AVAILABLE = (1 << 7),
            RECURSION_DESIRED = (1 << 8),
            TRUNCATION = (1 << 9),
            AUTHORITY = (1 << 10),
            RESPONSE = (1 << 15),
        };

        enum DNS_RESPONSE_CODE : USHORT
        {
            RC_NOERROR = 0,
            RC_FORMERR = 1,
            RC_SERVFAIL = 2,
            RC_NXDOMAIN = 3
        };

        void SetFlag(USHORT& flags, DNS_FLAG flag);
        void UnsetFlag(USHORT& flags, DNS_FLAG flag);
        bool IsFlagSet(USHORT flags, DNS_FLAG flag);
        void SetResponseCode(USHORT& flags, DNS_RESPONSE_CODE code);
        USHORT GetResponseCode(USHORT flags);
        bool IsSuccessResponseCode(USHORT rc);
    };
}
