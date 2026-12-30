// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsParserTypes.h"
#include "DnsAnswerRecordA.h"

import std;

using namespace DNS;

/*static*/
void DnsAnswerRecordA::Create(
    /* [out] */ DnsAnswerRecordA::SPtr& spRecord,
    /* [in] */ KAllocator& allocator,
    /* [in] */ IDnsRecord& question,
    /* [in] */ ULONG address
)
{
    spRecord = _new(TAG, allocator) DnsAnswerRecordA(question, address);
    KInvariant(spRecord != nullptr);
}

DnsAnswerRecordA::DnsAnswerRecordA(
    /* [in] */ IDnsRecord& question,
    /* [in] */ ULONG address
) : DnsAnswerRecordBase(DnsRecordTypeA, question),
    _address(address)
{
}

DnsAnswerRecordA::~DnsAnswerRecordA()
{
}

bool DnsAnswerRecordA::Serialize(
    /* [in] */ BinaryWriter& writer,
    /* [in] */ ULONG ttl
) const
{
    if (!__super::Serialize(writer, ttl))
    {
        return false;
    }

    USHORT rdLength = sizeof(_address);
    if (!writer.WriteUInt16(rdLength))
    {
        return false;
    }

    if (!writer.WriteUInt32(_address))
    {
        return false;
    }

    return true;
}

/*static*/
bool DnsAnswerRecordA::Deserialize(
    /* [out] */ DnsAnswerRecordA::SPtr& spRecord,
    /* [in] */ KAllocator& allocator,
    /* [in] */ BinaryReader& reader,
    /* [in] */ IDnsRecord& question
)
{
    ULONG address;
    if (!reader.ReadUInt32(address))
    {
        return false;
    }

    DnsAnswerRecordA::Create(/*out*/spRecord, allocator, question, address);

    return true;
}

KString::SPtr DnsAnswerRecordA::DebugString() const
{
    auto text = std::format(L"{}.{}.{}.{}", _address >> 24, (_address >> 16) & 0xff,
        (_address >> 8) & 0xff, _address & 0xff);
    return KString::Create(text.c_str(), GetThisAllocator());
}
