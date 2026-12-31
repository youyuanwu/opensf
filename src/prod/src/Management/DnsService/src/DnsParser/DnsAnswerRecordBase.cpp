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
    /* [in] */ std::uint16_t type,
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
    /* [in] */ std::uint32_t ttl,
    /* [in] */ std::uint16_t nClass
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
    /* [out] */ std::uint16_t& type,
    /* [out] */ std::uint16_t& rdLength,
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

    std::uint16_t nClass;
    if (!reader.ReadUInt16(/*out*/nClass))
    {
        return false;
    }

    std::uint32_t ttl;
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
    /* [in] */ std::uint16_t type
)
{
    spRecord = _new(TAG, allocator) DnsAnswerUnsupportedRecord(question, type);
    KInvariant(spRecord != nullptr);
}

DnsAnswerUnsupportedRecord::DnsAnswerUnsupportedRecord(
    /* [in] */ IDnsRecord& question,
    /* [in] */ std::uint16_t type
) : DnsAnswerRecordBase(type, question)
{
}

DnsAnswerUnsupportedRecord::~DnsAnswerUnsupportedRecord()
{
}
