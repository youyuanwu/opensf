/*++

Copyright (c) Microsoft Corporation

Module Name:

    KBufferTests.cpp

Abstract:

    This file contains test case implementations.

--*/
import std;
import boost.ut;
import opensf.ktl.buffers;

using boost::ut::expect;
using boost::ut::fatal;
using ktl::status::succeeded;

namespace
{
    constexpr std::uint32_t size = 100;

    KBuffer::SPtr MakeBuffer()
    {
        KBuffer::SPtr buffer;
        expect(KBuffer::Create(size, buffer, KtlSystem::GlobalNonPagedAllocator()) == ktl::status::success) << fatal;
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
            auto* bytes = new (KTL_TAG_TEST, allocator) std::byte[151];
            KUniquePtr<std::byte> block(bytes);
            expect(bytes != nullptr && KAllocatorSupport::AllocsRemaining() == before + 1) << fatal;
            KBuffer::SPtr buffer;
            expect(KBuffer::Create(block, buffer, allocator) == ktl::status::success) << fatal;
            expect(!block && buffer->QuerySize() == 151 && buffer->GetBuffer() == bytes);
            expect(KAllocatorSupport::AllocsRemaining() > before);
            buffer.Reset();
            expect(KAllocatorSupport::AllocsRemaining() == before);
        };

        "KBuffer/SegmentedView"_test = []
        {
            auto& allocator = KtlSystem::GlobalNonPagedAllocator();
            KIoBuffer::SPtr buffer;
            void* first = nullptr;
            expect(succeeded(KIoBuffer::CreateSimple(8, buffer, first, allocator))) << fatal;
            KIoBufferElement::SPtr element;
            void* second = nullptr;
            expect(succeeded(KIoBufferElement::CreateNew(8, element, second, allocator))) << fatal;
            buffer->AddIoBufferElement(*element);

            KIoBufferView::SPtr view;
            expect(succeeded(KIoBufferView::Create(view, allocator))) << fatal;
            view->SetView(*buffer, 6, 4);
            KIoBufferStream stream(*view);
            element.Reset();
            buffer.Reset();
            view.Reset();

            std::uint32_t value = 0x12345678;
            expect(stream.Put(value)) << fatal;
            expect(std::memcmp(static_cast<std::byte*>(first) + 6, &value, 2) == 0);
            expect(std::memcmp(second, reinterpret_cast<std::byte*>(&value) + 2, 2) == 0);
            expect(stream.GetPosition() == sizeof(value) && !stream.Skip(1));
            expect(stream.PositionTo(0)) << fatal;
            std::uint32_t copy = 0;
            expect(stream.Pull(copy) && copy == value);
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
