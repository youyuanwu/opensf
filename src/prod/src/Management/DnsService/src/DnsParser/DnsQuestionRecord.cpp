// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsParserTypes.h"
#include "DnsQuestionRecord.h"
#include "DnsText.h"
#include <unicode/uchar.h>

import std;

using namespace DNS;

/*static*/
void DnsQuestionRecord::Create(
    DnsQuestionRecord::SPtr& spRecord,
    KAllocator& allocator,
    DnsRecordType type,
    KString& strName,
    DnsTextEncodingType encodingType
)
{
    spRecord = _new(TAG, allocator) DnsQuestionRecord(type, strName, encodingType);
    KInvariant(spRecord != nullptr);
}

DnsQuestionRecord::DnsQuestionRecord(
    DnsRecordType type,
    KString& strName,
    DnsTextEncodingType encodingType
) : _type(type),
_spName(&strName),
_encodingType(encodingType)
{
}

DnsQuestionRecord::~DnsQuestionRecord()
{
}

bool DnsQuestionRecord::Serialize(
    BinaryWriter& writer
) const
{
    KStringA::SPtr spDnsText;
    if (!DnsText::Serialize(/*out*/spDnsText, GetThisAllocator(), Name(), Encoding()))
    {
        return false;
    }

    if (!writer.WriteBytes(
        static_cast<PVOID>(*spDnsText),
        spDnsText->LengthInBytes(),
        spDnsText->LengthInBytes())
        )
    {
        return false;
    }

    if (!writer.WriteUInt16(Type()))
    {
        return false;
    }

    USHORT qClass = 1;
    if (!writer.WriteUInt16(qClass))
    {
        return false;
    }

    return true;
}

/*static*/
bool DnsQuestionRecord::Deserialize(
    DnsQuestionRecord::SPtr& spRecord,
    KAllocator& allocator,
    BinaryReader& reader
)
{
    spRecord = nullptr;

    KString::SPtr spName;
    DnsTextEncodingType encodingType;
    if (!DnsText::Deserialize(/*out*/spName, /*out*/encodingType, allocator, reader))
    {
        return false;
    }

    auto name = static_cast<PWCHAR>(*spName);
    for (auto & ch : std::span(name, spName->Length()))
        ch = static_cast<WCHAR>(u_tolower(ch));

    USHORT qType;
    if (!reader.ReadUInt16(/*out*/qType))
    {
        return false;
    }

    USHORT qClass;
    if (!reader.ReadUInt16(/*out*/qClass))
    {
        return false;
    }

    DnsQuestionRecord::Create(
        /*out*/spRecord,
        allocator,
        static_cast<DnsRecordType>(qType),
        *spName,
        encodingType
    );

    return true;
}
