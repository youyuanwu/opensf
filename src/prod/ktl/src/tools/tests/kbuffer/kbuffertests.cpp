/*++

Copyright (c) Microsoft Corporation

Module Name:

    KBufferTests.cpp

Abstract:

    This file contains test case implementations.

--*/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ktl.h>
#include <ktrace.h>
#include "KBufferTests.h"

import boost.ut;

using boost::ut::expect;
using boost::ut::fatal;

namespace
{
    constexpr std::uint32_t size = 100;

    KBuffer::SPtr MakeBuffer()
    {
        KBuffer::SPtr buffer;
        expect(KBuffer::Create(size, buffer, KtlSystem::GlobalNonPagedAllocator()) == STATUS_SUCCESS) << fatal;
        expect(buffer->QuerySize() == size && buffer->GetBuffer() != nullptr) << fatal;
        std::memset(buffer->GetBuffer(), 0xff, size);
        return buffer;
    }

    const boost::ut::suite<"KBuffer"> tests = []
    {
        using boost::ut::operator""_test;
        "KBuffer/TakeOwnership"_test = []
        {
            auto& allocator = KtlSystem::GlobalNonPagedAllocator();
            auto before = KAllocatorSupport::AllocsRemaining();
            auto* bytes = _new(KTL_TAG_TEST, allocator) std::byte[151];
            KUniquePtr<std::byte> block(bytes);
            expect(bytes != nullptr && KAllocatorSupport::AllocsRemaining() == before + 1) << fatal;
            KBuffer::SPtr buffer;
            expect(KBuffer::Create(block, buffer, allocator) == STATUS_SUCCESS) << fatal;
            expect(!block && buffer->QuerySize() == 151 && buffer->GetBuffer() == bytes);
            expect(KAllocatorSupport::AllocsRemaining() > before);
            buffer.Reset();
            expect(KAllocatorSupport::AllocsRemaining() == before);
        };

        "KBuffer/Zero"_test = []
        {
            auto buffer = MakeBuffer();
            auto bytes = static_cast<std::byte*>(buffer->GetBuffer());
            buffer->Zero();
            expect(std::all_of(bytes, bytes + size, [](auto b) { return b == std::byte{}; }));
        };

        "KBuffer/ZeroLastByte"_test = []
        {
            auto buffer = MakeBuffer();
            auto bytes = static_cast<std::byte*>(buffer->GetBuffer());
            buffer->Zero(size - 1, 1);
            expect(std::all_of(bytes, bytes + size - 1, [](auto b) { return b == std::byte{0xff}; }));
            expect(bytes[size - 1] == std::byte{});
        };

        "KBuffer/CopyAndMoveRanges"_test = []
        {
            auto source = MakeBuffer();
            auto target = MakeBuffer();
            auto bytes = static_cast<std::byte*>(target->GetBuffer());
            source->Zero();
            target->CopyFrom(5, *source, 0, 5);
            for (unsigned i = 0; i < size; ++i)
            {
                expect(bytes[i] == (i >= 5 && i < 10 ? std::byte{} : std::byte{0xff})) << i;
            }
            target->Move(0, 5, 5);
            for (unsigned i = 0; i < size; ++i)
            {
                expect(bytes[i] == (i < 10 ? std::byte{} : std::byte{0xff})) << i;
            }
        };
    };
}
