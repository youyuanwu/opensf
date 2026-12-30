// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <ktl.h>

namespace Data
{
    namespace Log
    {
        class LogicalLogKIoBufferStream 
            : public KIoBufferStream
        {

        public:

            LogicalLogKIoBufferStream();

            LogicalLogKIoBufferStream(/* [in] */ KIoBuffer& underlyingIoBuffer, /* [in] */ std::uint32_t initialOffset);

            bool
            Reuse(KIoBuffer& IoBuffer, std::uint32_t InitialOffset);

            __declspec(property(get = get_Length)) std::uint32_t Length;
            std::uint32_t get_Length() const { return underlyingIoBuffer_->QuerySize(); }

            __declspec(property(get = GetPosition)) std::uint32_t Position;
            std::uint32_t get_Position() const { return GetPosition(); }

        private:

            KIoBuffer::SPtr underlyingIoBuffer_;
        };
    }
}
