// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>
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
            /* [out] */ DnsAnswerRecordTxt::SPtr& spRecord,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strText
        );

    private:
        DnsAnswerRecordTxt(
            /* [in] */ IDnsRecord& question,
            /* [in] */ KString& strText
        );

    public:
        virtual PVOID ValuePtr() override { return static_cast<PVOID>(_spText.RawPtr()); }
        virtual KString::SPtr DebugString() const override { return _spText; }

        KString& Text() const { return *_spText; }

        bool Serialize(
            /* [in] */ BinaryWriter& writer,
            /* [in] */ std::uint32_t ttl
        ) const;

    private:
        KString::SPtr _spText;
    };
}
