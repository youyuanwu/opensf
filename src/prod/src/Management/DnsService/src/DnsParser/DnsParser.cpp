// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsParserTypes.h"
#include "DnsParser.h"
#include "BinaryReader.h"
#include "BinaryWriter.h"
#include "DnsMessage.h"
#include "DnsQuestionRecord.h"
#include "DnsAnswerRecordA.h"
#include "DnsAnswerRecordSrv.h"
#include "DnsAnswerRecordTxt.h"
#include "DnsAnswerRecordOpt.h"

import std;
import opensf.dns.wire;

using namespace DNS;

void DNS::CreateDnsParser(
    /* [out] */ IDnsParser::SPtr& spDnsParser,
    /* [in] */ KAllocator& allocator
)
{
    DnsParser::SPtr sp;
    DnsParser::Create(/*out*/sp, allocator);

    spDnsParser = sp.RawPtr();
}

/*static*/
void DnsParser::Create(
    /* [out] */ DnsParser::SPtr& spDnsParser,
    /* [in] */ KAllocator& allocator
)
{
    spDnsParser = _new(TAG, allocator) DnsParser();
    KInvariant(spDnsParser != nullptr);
}

DnsParser::DnsParser()
{
}

DnsParser::~DnsParser()
{
}

bool DnsParser::GetHeader(
    /* [out] */ std::uint16_t& id,
    /* [out] */ std::uint16_t& flags,
    /* [out] */ std::uint16_t& questionCount,
    /* [out] */ std::uint16_t& answerCount,
    /* [out] */ std::uint16_t& nsCount,
    /* [out] */ std::uint16_t& adCount,
    /* [in] */ KBuffer& buffer,
    /* [in] */ std::uint32_t numberOfBytes
) const
{
    id = 0;
    flags = 0;
    questionCount = 0;
    answerCount = 0;
    nsCount = 0;
    adCount = 0;

    BinaryReader reader(buffer, numberOfBytes);

    if (!DnsMessageHeader::Deserialize(
        /*out*/id,
        /*out*/flags,
        /*out*/questionCount,
        /*out*/answerCount,
        /*out*/nsCount,
        /*out*/adCount,
        reader))
    {
        return false;
    }

    return true;
}

bool DnsParser::SetHeader(
    /* [in] */ KBuffer& buffer,
    /* [in] */ std::uint16_t id,
    /* [in] */ std::uint16_t flags,
    /* [in] */ std::uint16_t qdCount,
    /* [in] */ std::uint16_t anCount,
    /* [in] */ std::uint16_t nsCount,
    /* [in] */ std::uint16_t adCount
) const
{
    BinaryWriter writer(buffer);

    return DnsMessageHeader::Serialize(writer, id, flags, qdCount, anCount, nsCount, adCount);
}

bool DnsParser::Deserialize(
    /* [out] */ IDnsMessage::SPtr& spMessage,
    /* [in] */ KBuffer& buffer,
    /* [in] */ std::uint32_t numberOfBytes,
    /* [in] */ bool fIncludeUnsupportedRecords
) const
{
    BinaryReader reader(buffer, numberOfBytes);

    std::uint16_t id, flags, qdCount, anCount, nsCount, adCount;
    if (!DnsMessageHeader::Deserialize(/*out*/id, /*out*/flags, /*out*/qdCount,
        /*out*/anCount, /*out*/nsCount, /*out*/adCount, reader))
    {
        return false;
    }

    DnsMessage::SPtr spMessageInternal;
    DnsMessage::Create(/*out*/spMessageInternal, GetThisAllocator(), id, flags);

    for (std::uint16_t i = 0; i < qdCount; i++)
    {
        DnsQuestionRecord::SPtr spRecord;
        if (!DnsQuestionRecord::Deserialize(/*out*/spRecord, GetThisAllocator(), reader))
        {
            return false;
        }

        if (STATUS_SUCCESS != spMessageInternal->Questions().Append(spRecord.RawPtr()))
        {
            return false;
        }
    }

    for (std::uint16_t i = 0; i < anCount && qdCount > 0; i++)
    {
        std::uint16_t type, rdLength;
        if (!DnsAnswerRecordBase::DeserializeHeader(/*out*/type, /*out*/rdLength, reader))
        {
            return false;
        }

        IDnsRecord::SPtr spQuestionRecord = spMessageInternal->Questions()[0];

        // We care only about A records
        if (type == DnsRecordTypeA)
        {
            DnsAnswerRecordA::SPtr spRecord;
            if (!DnsAnswerRecordA::Deserialize(/*out*/spRecord, GetThisAllocator(), reader, *spQuestionRecord))
            {
                return false;
            }

            if (STATUS_SUCCESS != spMessageInternal->Answers().Append(spRecord.RawPtr()))
            {
                return false;
            }
        }
        else
        {
            // Skip
            if (!reader.Skip(rdLength))
            {
                return false;
            }

            if (fIncludeUnsupportedRecords)
            {
                DnsAnswerUnsupportedRecord::SPtr spUnsupportedRecord;
                DnsAnswerUnsupportedRecord::Create(/*out*/spUnsupportedRecord, GetThisAllocator(), *spQuestionRecord, type);
                if (STATUS_SUCCESS != spMessageInternal->Answers().Append(spUnsupportedRecord.RawPtr()))
                {
                    return false;
                }
            }
        }
    }

    spMessage = spMessageInternal.RawPtr();

    return true;
}

bool DnsParser::Serialize(
    /* [out] */ KBuffer& buffer,
    /* [out] */ std::uint32_t& numberOfBytesWritten,
    /* [in] */ IDnsMessage& message,
    /* [in] */ std::uint32_t ttl,
    /* [in] */ DnsTextEncodingType encodingType
) const
{
    numberOfBytesWritten = 0;

    BinaryWriter writer(buffer);

    KArray<IDnsRecord::SPtr>& arrQuestions = message.Questions();
    auto const qdCount = arrQuestions.Count();

    KArray<IDnsRecord::SPtr>& arrAnswers = message.Answers();
    auto const anCount = arrAnswers.Count();
    if (qdCount > UINT16_MAX || anCount > UINT16_MAX)
    {
        return false;
    }

    //
    // OPT record is always there to ensure UDP package larger than 512 bytes
    //
    const std::uint16_t adCount = 1;

    if (!DnsMessageHeader::Serialize(writer, message.Id(), message.Flags(),
        static_cast<std::uint16_t>(qdCount), static_cast<std::uint16_t>(anCount), 0, adCount))
    {
        return false;
    }

    for (std::uint32_t i = 0; i < qdCount; i++)
    {
        DnsQuestionRecord& record = *(arrQuestions[i].DownCast<DnsQuestionRecord>());

        if (!record.Serialize(writer))
        {
            return false;
        }
    }

    for (std::uint32_t i = 0; i < anCount; i++)
    {
        IDnsRecord::SPtr spRecord = arrAnswers[i];

        switch (spRecord->Type())
        {
        case DnsRecordTypeA:
        {
            DnsAnswerRecordA& arec = *spRecord.DownCast<DnsAnswerRecordA>();
            if (!arec.Serialize(writer, ttl))
            {
                return false;
            }
        }
        break;

        case DnsRecordTypeSrv:
        {
            DnsAnswerRecordSrv& srvrec = *spRecord.DownCast<DnsAnswerRecordSrv>();
            if (!srvrec.Serialize(writer, ttl))
            {
                return false;
            }
        }
        break;

        case DnsRecordTypeTxt:
        {
            DnsAnswerRecordTxt& txtrec = *spRecord.DownCast<DnsAnswerRecordTxt>();
            if (!txtrec.Serialize(writer, ttl))
            {
                return false;
            }
        }
        break;
        }
    }

    //
    // Additional OPT record to increase the UDP message size
    //
    KString::SPtr spEmptyString;
    KString::Create(/*out*/spEmptyString, GetThisAllocator());
    DnsQuestionRecord::SPtr spEmptyQuestion;
    DnsQuestionRecord::Create(/*out*/spEmptyQuestion, GetThisAllocator(), DnsRecordTypeOpt, *spEmptyString, encodingType);

    DnsAnswerRecordOpt::SPtr spRecordOpt;
    auto const payloadSize = (std::min<std::uint32_t>)(buffer.QuerySize(), UINT16_MAX);
    DnsAnswerRecordOpt::Create(/*out*/spRecordOpt, GetThisAllocator(), *spEmptyQuestion, static_cast<std::uint16_t>(payloadSize));
    if (!spRecordOpt->Serialize(writer))
    {
        return false;
    }

    numberOfBytesWritten = writer.GetWritePosition();

    return true;
}

IDnsMessage::SPtr DnsParser::CreateQuestionMessage(
    /* [in] */ std::uint16_t id,
    /* [in] */ KString& strQuestion,
    /* [in] */ DnsRecordType type,
    /* [in] */ DnsTextEncodingType encodingType
) const
{
    std::uint16_t flags = 0;
    DnsFlags::SetFlag(/*out*/flags, DnsFlags::RECURSION_DESIRED);

    DnsMessage::SPtr spInternal;
    DnsMessage::Create(/*out*/spInternal, GetThisAllocator(), id, flags);

    DnsQuestionRecord::SPtr spRecord;
    DnsQuestionRecord::Create(/*out*/spRecord, GetThisAllocator(), type, strQuestion, encodingType);
    spInternal->Questions().Append(spRecord.RawPtr());

    IDnsMessage::SPtr spMessage = spInternal.RawPtr();

    return spMessage;
}

IDnsRecord::SPtr DnsParser::CreateRecordA(
    /* [in] */ IDnsRecord& question,
    /* [in] */ std::uint32_t address
) const
{
    DnsAnswerRecordA::SPtr spRecordInternal;
    DnsAnswerRecordA::Create(/*out*/spRecordInternal, GetThisAllocator(), question, address);
    IDnsRecord::SPtr spRecord = spRecordInternal.RawPtr();

    return spRecord;
}

IDnsRecord::SPtr DnsParser::CreateRecordTxt(
    /* [in] */ IDnsRecord& question,
    /* [in] */ KString& strText
) const
{
    DnsAnswerRecordTxt::SPtr spInternal;
    DnsAnswerRecordTxt::Create(/*out*/spInternal, GetThisAllocator(), question, strText);
    IDnsRecord::SPtr spRecord = spInternal.RawPtr();

    return spRecord;
}

IDnsRecord::SPtr DnsParser::CreateRecordSrv(
    /* [in] */ IDnsRecord& question,
    /* [in] */ KString& strHost,
    /* [in] */ std::uint16_t port
) const
{
    DnsAnswerRecordSrv::SPtr spInternal;
    DnsAnswerRecordSrv::Create(/*out*/spInternal, GetThisAllocator(), question, strHost, port);
    IDnsRecord::SPtr spRecord = spInternal.RawPtr();

    return spRecord;
}
