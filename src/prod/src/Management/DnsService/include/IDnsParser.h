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
            /* [out] */ KBuffer& buffer,
            /* [out] */ ULONG& numberOfBytesWritten,
            /* [in] */ IDnsMessage& message,
            /* [in] */ ULONG ttl,
            /* [in] */ DnsTextEncodingType encodingType = DnsTextEncodingTypeUTF8
        ) const = 0;

        virtual bool Deserialize(
            /* [out] */ IDnsMessage::SPtr& message,
            /* [in] */ KBuffer& buffer,
            /* [in] */ ULONG numberOfBytes,
            /* [in] */ bool fIncludeUnsupportedRecords = false
        ) const = 0;

        virtual bool GetHeader(
            /* [out] */ USHORT& id,
            /* [out] */ USHORT& flags,
            /* [out] */ USHORT& questionCount,
            /* [out] */ USHORT& answerCount,
            /* [out] */ USHORT& nsCount,
            /* [out] */ USHORT& adCount,
            /* [in] */ KBuffer& buffer,
            /* [in] */ ULONG numberOfBytes
        ) const = 0;

        virtual bool SetHeader(
            /* [in] */ KBuffer& buffer,
            /* [in] */ USHORT id,
            /* [in] */ USHORT flags,
            /* [in] */ USHORT qdCount,
            /* [in] */ USHORT anCount,
            /* [in] */ USHORT nsCount,
            /* [in] */ USHORT adCount
        ) const = 0;

        virtual IDnsMessage::SPtr CreateQuestionMessage(
            /* [in] */ USHORT id,
            /* [in] */ KString& strQuestion,
            /* [in] */ DnsRecordType type,
            /* [in] */ DnsTextEncodingType encodingType = DnsTextEncodingTypeUTF8
        ) const = 0;

        virtual IDnsRecord::SPtr CreateRecordA(
            /* [in] */ IDnsRecord& question,
            /* [in] */ ULONG address
        ) const = 0;

        virtual IDnsRecord::SPtr CreateRecordTxt(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strText
        ) const = 0;

        virtual IDnsRecord::SPtr CreateRecordSrv(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strHost,
            /* [in] */ USHORT port
        ) const = 0;
    };

    void CreateDnsParser(
        /* [out] */ IDnsParser::SPtr& spDnsParser,
        /* [in] */ KAllocator& allocator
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

        void SetFlag(/* [out] */ USHORT& flags, DNS_FLAG flag);
        void UnsetFlag(/* [out] */ USHORT& flags, DNS_FLAG flag);
        bool IsFlagSet(/* [in] */ USHORT flags, DNS_FLAG flag);
        void SetResponseCode(/* [out] */ USHORT& flags, DNS_RESPONSE_CODE code);
        USHORT GetResponseCode(/* [in] */ USHORT flags);
        bool IsSuccessResponseCode(/* [in] */ USHORT rc);
    };
}
