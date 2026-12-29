// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace DNS
{
    class BinaryWriter
    {
        K_NO_DYNAMIC_ALLOCATE();
        K_DENY_COPY(BinaryWriter);

    public:
        BinaryWriter(
            KBuffer& buffer
        );

        ~BinaryWriter();

    public:
        bool WriteByte(char value);
        bool WriteUInt16(std::uint16_t value);
        bool WriteUInt32(std::uint32_t value);
        bool WriteBytes(
            /* bufferSize bytes */ void* pBuffer,
            std::uint32_t bufferSize,
            std::uint32_t writeLength
        );

        std::uint32_t GetWritePosition() const { return _writePosition; }

    private:
        template<class T>
        bool Write(T value);

        char* GetBuffer() { return static_cast<char*>(_buffer.GetBuffer()); }

        char* GetWriteBuffer() { return static_cast<char*>(GetBuffer() + _writePosition); }

        std::uint32_t Size() const { return _buffer.QuerySize(); }

        std::uint32_t FreeSpace() const { return Size() - GetWritePosition(); }

        void IncrementWritePositionBy(
            std::uint32_t value
        );

    private:
        KBuffer& _buffer;
        std::uint32_t _writePosition;
    };
}

