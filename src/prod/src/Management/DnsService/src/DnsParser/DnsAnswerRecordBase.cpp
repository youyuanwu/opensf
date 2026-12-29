// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsParserTypes.h"
#include "DnsAnswerRecordBase.h"
#include "DnsText.h"

import std;

using namespace DNS;

DnsAnswerRecordBase::DnsAnswerRecordBase(
    USHORT type,
    IDnsRecord& question
) : _type(type),
_question(question)
{
}

DnsAnswerRecordBase::~DnsAnswerRecordBase()
{
}

bool DnsAnswerRecordBase::Serialize(
    BinaryWriter& writer,
    ULONG ttl,
    USHORT nClass
) const
{
    KStringA::SPtr spDnsText;
    if (!DnsText::Serialize(/*out*/spDnsText, GetThisAllocator(), _question.Name(), _question.Encoding()))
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

    if (!writer.WriteUInt16(nClass))
    {
        return false;
    }

    if (!writer.WriteUInt32(ttl))
    {
        return false;
    }

    return true;
}

/*static*/
bool DnsAnswerRecordBase::DeserializeHeader(
    USHORT& type,
    USHORT& rdLength,
    BinaryReader& reader
)
{
    // Skip text
    if (!DnsText::Skip(reader))
    {
        return false;
    }

    if (!reader.ReadUInt16(/*out*/type))
    {
        return false;
    }

    USHORT nClass;
    if (!reader.ReadUInt16(/*out*/nClass))
    {
        return false;
    }

    ULONG ttl;
    if (!reader.ReadUInt32(/*out*/ttl))
    {
        return false;
    }

    if (!reader.ReadUInt16(/*out*/rdLength))
    {
        return false;
    }

    return true;
}

void DnsAnswerUnsupportedRecord::Create(
    DnsAnswerUnsupportedRecord::SPtr& spRecord,
    KAllocator& allocator,
    IDnsRecord& question,
    USHORT type
)
{
    spRecord = _new(TAG, allocator) DnsAnswerUnsupportedRecord(question, type);
    KInvariant(spRecord != nullptr);
}

DnsAnswerUnsupportedRecord::DnsAnswerUnsupportedRecord(
    IDnsRecord& question,
    USHORT type
) : DnsAnswerRecordBase(type, question)
{
}

DnsAnswerUnsupportedRecord::~DnsAnswerUnsupportedRecord()
{
}
