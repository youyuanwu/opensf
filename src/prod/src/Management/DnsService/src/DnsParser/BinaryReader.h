// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace DNS
{
    class BinaryReader
    {
        K_NO_DYNAMIC_ALLOCATE();
        K_DENY_COPY(BinaryReader);

    public:
        BinaryReader(
            KBuffer& buffer,
            ULONG size
        );

        BinaryReader(
            KBuffer& buffer,
            ULONG size,
            ULONG position
        );

        ~BinaryReader();

    public:
        bool PeekByte(char& value) const;
        bool ReadByte(char& value);
        bool ReadUInt16(USHORT& value);
        bool ReadUInt32(ULONG& value);
        bool ReadBytes(KBuffer& buffer, ULONG length);
        bool Skip(ULONG length);

        ULONG Size() const { return _size; }
        KBuffer& GetBuffer() { return _buffer; }
        const char* GetReadBuffer() const { return static_cast<char*>(_buffer.GetBuffer()) + _readPosition; }

    private:
        bool CanRead(ULONG length) const;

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

        ULONG GetReadPosition() const { return _readPosition; }

        void SetReadPosition(
            ULONG value
        );

        void IncrementReadPositionBy(
            ULONG value
        );

    private:
        KBuffer& _buffer;
        const ULONG _size;
        ULONG _readPosition;
    };
}
