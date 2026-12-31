// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "DnsParserTypes.h"
#include "DnsMessage.h"
#include "DnsQuestionRecord.h"

import std;

using namespace DNS;

/*static*/
void DnsMessage::Create(
    /* [out] */ DnsMessage::SPtr& spMessage,
    /* [in] */ KAllocator& allocator,
    /* [in] */ std::uint16_t id,
    /* [in] */ std::uint16_t flags
)
{
    spMessage = _new(TAG, allocator) DnsMessage(id, flags);
    KInvariant(spMessage != nullptr);
}

DnsMessage::DnsMessage(
    /* [in] */ std::uint16_t id,
    /* [in] */ std::uint16_t flags
) : _id(id),
_flags(flags),
_arrQuestions(GetThisAllocator()),
_arrAnswers(GetThisAllocator())
{
    _time = KDateTime::Now();
}

DnsMessage::~DnsMessage()
{
}

class AnswersForSingleQuestion :
    public KShared<AnswersForSingleQuestion>
{
    K_FORCE_SHARED(AnswersForSingleQuestion);

public:
    static void Create(
        /* [out] */ AnswersForSingleQuestion::SPtr& spAnswers,
        /* [in] */ KAllocator& allocator,
        /* [in] */ IDnsRecord& question
    )
    {
        spAnswers = _new(TAG, allocator) AnswersForSingleQuestion(question);
        KInvariant(spAnswers != nullptr);
    }

private:
    AnswersForSingleQuestion(
        /* [in] */ IDnsRecord& question
    );

public:
    IDnsRecord& Question;
    KDynString A;
    KDynString Srv;
    KDynString Txt;
};

AnswersForSingleQuestion::AnswersForSingleQuestion(
    /* [in] */ IDnsRecord& question
) : Question(question),
    A(GetThisAllocator()),
    Srv(GetThisAllocator()),
    Txt(GetThisAllocator())
{
}

AnswersForSingleQuestion::~AnswersForSingleQuestion()
{
}

KString::SPtr DnsMessage::ToString() const
{
    KString::SPtr spOutStr = KString::Create(GetThisAllocator(), 2048);
    KInvariant(spOutStr != nullptr);

    KString& strOut = *spOutStr;

    KDuration duration = KDateTime::Now() - _time;
    strOut.Concat(std::format(L"ID( 0x{:x} ) RC( {} ) Flags ( {:x} ) Duration ( {} ms ) ",
        _id, DnsFlags::GetResponseCode(_flags), _flags, duration.Milliseconds()).c_str());

    KHashTable<KString::SPtr, AnswersForSingleQuestion::SPtr> ht(256, K_DefaultHashFunction, CompareKString, GetThisAllocator());
    for (std::uint32_t i = 0; i < _arrQuestions.Count(); i++)
    {
        DnsQuestionRecord& record = static_cast<DnsQuestionRecord&>(*_arrQuestions[i]);
        KString::SPtr spNameStr(&record.Name());
        AnswersForSingleQuestion::SPtr spAnswers;
        AnswersForSingleQuestion::Create(/*out*/spAnswers, GetThisAllocator(), record);
        NTSTATUS status = ht.Put(spNameStr, spAnswers);
        if (status != STATUS_SUCCESS && status != STATUS_OBJECT_NAME_EXISTS)
        {
            KInvariant(false);
        }
    }

    for (std::uint32_t i = 0; i < _arrAnswers.Count(); i++)
    {
        IDnsRecord& record = *_arrAnswers[i];

        KString::SPtr spNameStr(&record.Name());
        AnswersForSingleQuestion::SPtr spAnswers;
        if (STATUS_SUCCESS != ht.Get(spNameStr, /*out*/spAnswers))
        {
            continue;
        }

        AnswersForSingleQuestion& answers = *spAnswers;
        switch (record.Type())
        {
        case DnsRecordTypeA:
        {
            answers.A.Concat(L" ");
            answers.A.Concat(*record.DebugString());
            break;
        }

        case DnsRecordTypeSrv:
        {
            answers.Srv.Concat(L" ");
            answers.Srv.Concat(*record.DebugString());
            break;
        }

        case DnsRecordTypeTxt:
        {
            answers.Txt.Concat(L" ");
            answers.Txt.Concat(*record.DebugString());
            break;
        }
        }
    }

    KString::SPtr spQuestionStr;
    AnswersForSingleQuestion::SPtr spAnswers;
    ht.Reset();
    while (ht.Next(/*out*/spQuestionStr, /*out*/spAnswers) == STATUS_SUCCESS)
    {
        AnswersForSingleQuestion& answers = *spAnswers;
        strOut.Concat(*spQuestionStr);
        strOut.Concat(std::format(L" Type ( {} )", answers.Question.Type()).c_str());
        strOut.Concat(L" A(");
        strOut.Concat(answers.A);
        strOut.Concat(L" ) SRV(");
        strOut.Concat(answers.Srv);
        strOut.Concat(L" ) TXT(");
        strOut.Concat(answers.Txt);
        strOut.Concat(L" ) ");
    }

    return spOutStr;
}
