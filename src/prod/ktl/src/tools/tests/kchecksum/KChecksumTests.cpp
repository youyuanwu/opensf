/*++

Copyright (c) Microsoft Corporation

Module Name:

    KChecksumTests.cpp

Abstract:

    This file contains test case implementations.

--*/
import std;
import boost.ut;
import opensf.ktl.buffers;

using boost::ut::expect;
using boost::ut::fatal;

namespace
{
    template <class T>
    T SlowCrc(std::span<std::byte const> bytes, T polynomial)
    {
        auto& allocator = KtlSystem::GlobalNonPagedAllocator();
        KUniquePtr<T, ArrayDeleter<T>> table(_newArray<T>(KTL_TAG_TEST, allocator, 256));
        expect(table != nullptr) << fatal;
        for (unsigned i = 0; i < 256; ++i)
        {
            T crc = i;
            for (unsigned j = 0; j < 8; ++j)
            {
                crc = (crc & 1) ? polynomial ^ (crc >> 1) : crc >> 1;
            }
            table.get()[i] = crc;
        }
        T crc = std::numeric_limits<T>::max();
        for (auto byte : bytes)
        {
            crc = table.get()[(crc ^ std::to_integer<unsigned>(byte)) & 0xff] ^ (crc >> 8);
        }
        return ~crc;
    }

    constexpr std::uint32_t size = 0x1000;
    constexpr std::uint32_t half = size / 2;

    KBuffer::SPtr MakeInput()
    {
        KBuffer::SPtr buffer;
        expect(KBuffer::Create(size, buffer, KtlSystem::GlobalNonPagedAllocator()) == ktl::status::success) << fatal;
        auto data = static_cast<std::byte*>(buffer->GetBuffer());
        for (std::uint32_t i = 0; i < size; ++i) { data[i] = static_cast<std::byte>(i + 9); }
        return buffer;
    }

    const boost::ut::suite<"KChecksum"> tests = []
    {
        using boost::ut::operator""_test;
        "KChecksum/Crc32"_test = []
        {
            auto buffer = MakeInput();
            auto data = static_cast<std::byte*>(buffer->GetBuffer());
            auto crc = KChecksum::Crc32(data, size);
            expect(KChecksum::Crc32(data + half, size - half, KChecksum::Crc32(data, half)) == crc);
            expect(SlowCrc<std::uint32_t>({data, size}, 0x82F63B78) == crc);
        };

        "KChecksum/Crc64"_test = []
        {
            auto buffer = MakeInput();
            auto data = static_cast<std::byte*>(buffer->GetBuffer());
            auto crc = KChecksum::Crc64(data, size);
            expect(KChecksum::Crc64(data + half, size - half, KChecksum::Crc64(data, half)) == crc);
            expect(SlowCrc<std::uint64_t>({data, size}, 0x9a6c9329ac4bc9b5) == crc);
        };

        "KChecksum/IncrementalHash64"_test = []
        {
            auto buffer = MakeInput();
            auto data = static_cast<std::byte*>(buffer->GetBuffer());
            auto first = KChecksum::Hash64(data, half);
            expect(KChecksum::Hash64(data + half, size - half, first) == KChecksum::Hash64(data, size));
        };
    };
}
