// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

namespace DNS
{
    using ::_delete;

    class DnsMessage :
        public KShared<DnsMessage>,
        public IDnsMessage
    {
        K_FORCE_SHARED(DnsMessage);
        K_SHARED_INTERFACE_IMP(IDnsMessage);

    public:
        static void Create(
            /* [out] */ DnsMessage::SPtr& spMessage,
            /* [in] */ KAllocator& allocator,
            /* [in] */ std::uint16_t id,
            /* [in] */ std::uint16_t flags
        );

    private:
        DnsMessage(
            /* [in] */ std::uint16_t id,
            /* [in] */ std::uint16_t flags
        );

    public:
        // IDnsMessage Impl.
        virtual std::uint16_t Id() const override { return _id; }
        virtual std::uint16_t Flags() const override { return _flags; }
        virtual void SetFlags(std::uint16_t flags) override { _flags = flags; }
        virtual KArray<IDnsRecord::SPtr>& Questions() override { return _arrQuestions; }
        virtual KArray<IDnsRecord::SPtr>& Answers() override { return _arrAnswers; }
        virtual KString::SPtr ToString() const override;

    private:
        std::uint16_t _id;
        std::uint16_t _flags;
        KDateTime _time;
        KArray<IDnsRecord::SPtr> _arrQuestions;
        KArray<IDnsRecord::SPtr> _arrAnswers;
    };
}
