// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>

namespace DNS
{
    class BinaryWriter
    {
        K_NO_DYNAMIC_ALLOCATE();
        K_DENY_COPY(BinaryWriter);

    public:
        BinaryWriter(
            /* [in] */ KBuffer& buffer
        );

        ~BinaryWriter();

    public:
        bool WriteByte(/* [in] */ char value);
        bool WriteUInt16(/* [in] */ std::uint16_t value);
        bool WriteUInt32(/* [in] */ std::uint32_t value);
        bool WriteBytes(
            /* [in][byte_count(bufferSize)] */ void* pBuffer,
            /* [in] */ std::uint32_t bufferSize,
            /* [in] */ std::uint32_t writeLength
        );

        std::uint32_t GetWritePosition() const { return _writePosition; }

    private:
        template<class T>
        bool Write(/* [in] */ T value);

        std::byte* GetBuffer() { return static_cast<std::byte*>(_buffer.GetBuffer()); }

        std::byte* GetWriteBuffer() { return GetBuffer() + _writePosition; }

        std::uint32_t Size() const { return _buffer.QuerySize(); }

        std::uint32_t FreeSpace() const { return Size() - GetWritePosition(); }

        void IncrementWritePositionBy(
            /* [in] */ std::uint32_t value
        );

    private:
        KBuffer& _buffer;
        std::uint32_t _writePosition;
    };
}

