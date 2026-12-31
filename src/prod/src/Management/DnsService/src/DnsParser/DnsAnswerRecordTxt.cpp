// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsParserTypes.h"
#include "DnsAnswerRecordTxt.h"

import std;
import opensf.dns.text;

using namespace DNS;

/*static*/
void DnsAnswerRecordTxt::Create(
    /* [out] */ DnsAnswerRecordTxt::SPtr& spRecord,
    /* [in] */ KAllocator& allocator,
    /* [in] */ IDnsRecord& question,
    /* [in] */ KString& strText
)
{
    spRecord = _new(TAG, allocator) DnsAnswerRecordTxt(question, strText);
    KInvariant(spRecord != nullptr);
}

DnsAnswerRecordTxt::DnsAnswerRecordTxt(
    /* [in] */ IDnsRecord& question,
    /* [in] */ KString& strText
) : DnsAnswerRecordBase(DnsRecordTypeTxt, question),
_spText(&strText)
{
}

DnsAnswerRecordTxt::~DnsAnswerRecordTxt()
{
}

bool DnsAnswerRecordTxt::Serialize(
    /* [in] */ BinaryWriter& writer,
    /* [in] */ std::uint32_t ttl
) const
{
    if (!__super::Serialize(writer, ttl))
    {
        return false;
    }

    constexpr auto maxLength = (std::numeric_limits<std::uint16_t>::max)();
    auto bytes = opensf::dns::to_utf8({static_cast<LPCWSTR>(Text()), Text().Length()}, maxLength);
    if (!bytes || bytes->empty()) return false;

    // Each character-string has a one-byte length followed by up to 255 octets.
    constexpr std::size_t chunkSize = 255;
    auto chunks = (bytes->size() + chunkSize - 1) / chunkSize;
    auto rdLength = bytes->size() + chunks;
    if (rdLength > maxLength || !writer.WriteUInt16(static_cast<std::uint16_t>(rdLength))) return false;
    for (std::size_t offset = 0; offset < bytes->size(); offset += chunkSize)
    {
        auto count = static_cast<std::uint32_t>((std::min)(chunkSize, bytes->size() - offset));
        if (!writer.WriteByte(static_cast<char>(count)) ||
            !writer.WriteBytes(bytes->data() + offset, count, count)) return false;
    }

    return true;
}
