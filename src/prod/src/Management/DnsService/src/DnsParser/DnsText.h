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
            /* [in] */ BinaryReader& reader
        );

        bool Deserialize(
            /* [out] */ KString::SPtr& spText,
            /* [out] */ DnsTextEncodingType& encodingType,
            /* [in] */ KAllocator& allocator,
            /* [in] */ BinaryReader& reader
        );

        bool Serialize(
            /* [out] */ KStringA::SPtr& spResult,
            /* [in] */ KAllocator& allocator,
            /* [in] */ const KStringView& text,
            /* [in] */ DnsTextEncodingType encodingType
        );
    }
}
