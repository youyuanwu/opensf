// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>

namespace DNS
{
    class BinaryReader
    {
        K_NO_DYNAMIC_ALLOCATE();
        K_DENY_COPY(BinaryReader);

    public:
        BinaryReader(
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t size
        );

        BinaryReader(
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t size,
            /* [in] */ std::uint32_t position
        );

        ~BinaryReader();

    public:
        bool PeekByte(/* [out] */ char& value) const;
        bool ReadByte(/* [out] */ char& value);
        bool ReadUInt16(/* [out] */ std::uint16_t& value);
        bool ReadUInt32(/* [out] */ std::uint32_t& value);
        bool ReadBytes(/* [out] */ KBuffer& buffer, /* [in] */ std::uint32_t length);
        bool Skip(/* [in] */ std::uint32_t length);

        std::uint32_t Size() const { return _size; }
        KBuffer& GetBuffer() { return _buffer; }
        std::byte const* GetReadBuffer() const { return static_cast<std::byte const*>(_buffer.GetBuffer()) + _readPosition; }

    private:
        bool CanRead(std::uint32_t length) const;

        template<class T>
        bool Peek(/* [out] */ T& value) const;

        template<class T>
        bool Read(
            /* [out] */ T& value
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
            /* [in] */ std::uint32_t value
        );

        void IncrementReadPositionBy(
            /* [in] */ std::uint32_t value
        );

    private:
        KBuffer& _buffer;
        const std::uint32_t _size;
        std::uint32_t _readPosition;
    };
}
