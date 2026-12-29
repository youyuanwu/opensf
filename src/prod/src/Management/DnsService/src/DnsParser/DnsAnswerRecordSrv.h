// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include "DnsAnswerRecordBase.h"

namespace DNS
{
    using ::_delete;

    class DnsAnswerRecordSrv :
        public DnsAnswerRecordBase
    {
        K_FORCE_SHARED(DnsAnswerRecordSrv);

    public:
        static void Create(
            DnsAnswerRecordSrv::SPtr& spRecord,
            KAllocator& allocator,
            IDnsRecord& question,
            KString& strHost,
            USHORT port
        );

    private:
        DnsAnswerRecordSrv(
            IDnsRecord& question,
            KString& strHost,
            USHORT port
        );

    public:
        virtual PVOID ValuePtr() override { return static_cast<PVOID>(&_port); }
        virtual KString::SPtr DebugString() const override;

        KString& Host() const { return *_spHost; }
        USHORT Port() const { return _port; }

    public:
        bool Serialize(
            BinaryWriter& writer,
            ULONG ttl
        ) const;

    private:
        USHORT _port;
        KString::SPtr _spHost;
    };
}
