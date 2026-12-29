// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include "DnsAnswerRecordBase.h"

namespace DNS
{
    using ::_delete;

    class DnsAnswerRecordTxt :
        public DnsAnswerRecordBase
    {
        K_FORCE_SHARED(DnsAnswerRecordTxt);

    public:
        static void Create(
            DnsAnswerRecordTxt::SPtr& spRecord,
            KAllocator& allocator,
            IDnsRecord& question,
            KString& strText
        );

    private:
        DnsAnswerRecordTxt(
            IDnsRecord& question,
            KString& strText
        );

    public:
        virtual PVOID ValuePtr() override { return static_cast<PVOID>(_spText.RawPtr()); }
        virtual KString::SPtr DebugString() const override { return _spText; }

        KString& Text() const { return *_spText; }

        bool Serialize(
            BinaryWriter& writer,
            ULONG ttl
        ) const;

    private:
        KString::SPtr _spText;
    };
}
