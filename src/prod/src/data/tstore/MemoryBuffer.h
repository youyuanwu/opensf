// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define MEMORY_STREAM_TAG 'msTG'

namespace Data
{
    namespace TStore
    {
        //
        // Currently, this class implements the bare minimum to get StoreCopyStream to work
        //
        class MemoryBuffer
            : public KObject<MemoryBuffer>
            , public KShared<MemoryBuffer>
            , public ktl::io::KStream
        {
            K_FORCE_SHARED(MemoryBuffer)
            K_SHARED_INTERFACE_IMP(KStream)

        public:
            static ktl::StatusCode Create(KAllocator & allocator, SPtr & result);
            static ktl::StatusCode Create(std::uint32_t capacity, KAllocator & allocator, SPtr & result);
            static ktl::StatusCode Create(KBuffer & buffer, KAllocator & allocator, SPtr & result);

        public:
            __declspec(property(get = GetPosition, put = SetPosition)) std::int64_t Position;
            std::int64_t GetPosition() const override;
            void SetPosition(std::int64_t Position) override;

            __declspec(property(get = GetLength)) std::int64_t Length;
            std::int64_t GetLength() const override;
        
            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                KBuffer& buffer,
                std::uint32_t & bytesRead,
                std::uint32_t offsetIntoBuffer = 0,
                std::uint32_t count = 0) override;

            ktl::Awaitable<ktl::StatusCode> WriteAsync(
                KBuffer const & buffer,
                std::uint32_t offsetIntoBuffer = 0,
                std::uint32_t count = 0) override;

            ktl::Awaitable<ktl::StatusCode> WriteAsync(unsigned char value);
            ktl::Awaitable<ktl::StatusCode> WriteAsync(std::uint32_t value);

            ktl::Awaitable<ktl::StatusCode> FlushAsync() override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync() override;

            KBuffer::SPtr GetBuffer();

        private:
            MemoryBuffer(std::uint32_t capacity);
            MemoryBuffer(KBuffer & buffer);

            bool isResizable_;
            KBuffer::SPtr bufferSPtr_;
            SharedBinaryWriter::SPtr binaryWriterSPtr_;
            std::uint32_t position_;
        };
    }
}
