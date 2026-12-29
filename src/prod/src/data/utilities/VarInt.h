// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Utilities
    {
        class VarInt
        {
        public:

            static std::int32_t GetSerializedSize(std::int32_t value);

            static std::int32_t GetSerializedSize(std::uint32_t value);

            static std::uint32_t ReadUInt32(BinaryReader & reader);

            static std::int32_t ReadInt32(BinaryReader & reader);

            static void Write(BinaryWriter & writer, std::uint32_t value);

            static void Write(BinaryWriter & writer, std::int32_t value);

        private:

            static const std::uint8_t ByteMask_ = 0x7F;

            static const std::uint32_t MinFiveByteValue_ = 0x01 << 28;

            static const std::uint32_t MinFourByteValue_ = 0x01 << 21;

            static const std::uint32_t MinThreeByteValue_ = 0x01 << 14;

            static const std::uint32_t MinTwoByteValue_ = 0x01 << 7;

            static const std::uint8_t MoreBytesMask_ = 0x80;

            static const std::int32_t Chunks = 5;
        };
    }
}
