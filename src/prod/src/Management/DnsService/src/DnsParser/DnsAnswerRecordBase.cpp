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
    /* [in] */ USHORT type,
    /* [in] */ IDnsRecord& question
) : _type(type),
_question(question)
{
}

DnsAnswerRecordBase::~DnsAnswerRecordBase()
{
}

bool DnsAnswerRecordBase::Serialize(
    /* [in] */ BinaryWriter& writer,
    /* [in] */ ULONG ttl,
    /* [in] */ USHORT nClass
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
    /* [out] */ USHORT& type,
    /* [out] */ USHORT& rdLength,
    /* [in] */ BinaryReader& reader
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
    /* [out] */ DnsAnswerUnsupportedRecord::SPtr& spRecord,
    /* [in] */ KAllocator& allocator,
    /* [in] */ IDnsRecord& question,
    /* [in] */ USHORT type
)
{
    spRecord = _new(TAG, allocator) DnsAnswerUnsupportedRecord(question, type);
    KInvariant(spRecord != nullptr);
}

DnsAnswerUnsupportedRecord::DnsAnswerUnsupportedRecord(
    /* [in] */ IDnsRecord& question,
    /* [in] */ USHORT type
) : DnsAnswerRecordBase(type, question)
{
}

DnsAnswerUnsupportedRecord::~DnsAnswerUnsupportedRecord()
{
}
