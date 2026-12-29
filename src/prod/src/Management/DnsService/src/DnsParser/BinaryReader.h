// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace DNS
{
    class BinaryReader
    {
        K_NO_DYNAMIC_ALLOCATE();
        K_DENY_COPY(BinaryReader);

    public:
        BinaryReader(
            KBuffer& buffer,
            std::uint32_t size
        );

        BinaryReader(
            KBuffer& buffer,
            std::uint32_t size,
            std::uint32_t position
        );

        ~BinaryReader();

    public:
        bool PeekByte(char& value) const;
        bool ReadByte(char& value);
        bool ReadUInt16(std::uint16_t& value);
        bool ReadUInt32(std::uint32_t& value);
        bool ReadBytes(KBuffer& buffer, std::uint32_t length);
        bool Skip(std::uint32_t length);

        std::uint32_t Size() const { return _size; }
        KBuffer& GetBuffer() { return _buffer; }
        const char* GetReadBuffer() const { return static_cast<char*>(_buffer.GetBuffer()) + _readPosition; }

    private:
        bool CanRead(std::uint32_t length) const;

        template<class T>
        bool Peek(T& value) const;

        template<class T>
        bool Read(
            T& value
        )
        {
            if (!Peek(value))
            {
                return false;
            }

            IncrementReadPositionBy(sizeof(T));

            return true;
        }

        std::uint32_t GetReadPosition() const { return _readPosition; }

        void SetReadPosition(
            std::uint32_t value
        );

        void IncrementReadPositionBy(
            std::uint32_t value
        );

    private:
        KBuffer& _buffer;
        const std::uint32_t _size;
        std::uint32_t _readPosition;
    };
}
