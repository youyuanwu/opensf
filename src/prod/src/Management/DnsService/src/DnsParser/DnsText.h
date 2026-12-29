// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include "BinaryReader.h"
#include "BinaryWriter.h"

namespace DNS
{
    namespace DnsText
    {
        bool Skip(
            BinaryReader& reader
        );

        bool Deserialize(
            KString::SPtr& spText,
            DnsTextEncodingType& encodingType,
            KAllocator& allocator,
            BinaryReader& reader
        );

        bool Serialize(
            KStringA::SPtr& spResult,
            KAllocator& allocator,
            const KStringView& text,
            DnsTextEncodingType encodingType
        );
    }
}
