// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Utilities
    {
        class MemoryStream 
            : public KObject<MemoryStream>
            , public KShared<MemoryStream>
            , public ktl::io::KStream
        {
            K_FORCE_SHARED(MemoryStream);
            K_SHARED_INTERFACE_IMP(KStream);

        public: // public static.
            static ktl::StatusCode Create(
                KBuffer const & buffer,
                KAllocator & allocator,
                SPtr & result) noexcept;

        public: // KStream APIS.
            ktl::Awaitable<ktl::StatusCode> CloseAsync() override;

            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                KBuffer & Buffer,
                std::uint32_t& BytesRead,
                std::uint32_t OffsetIntoBuffer = 0,
                std::uint32_t Count = 0) override;

            ktl::Awaitable<ktl::StatusCode> WriteAsync(
                KBuffer const & Buffer,
                std::uint32_t OffsetIntoBuffer = 0,
                std::uint32_t Count = 0) override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync() override;

            std::int64_t GetPosition() const override;

            void SetPosition(std::int64_t Position) override;

            std::int64_t GetLength() const override;

        private:
            NOFAIL MemoryStream(KBuffer const & buffer) noexcept;

        private: // Initialize in the initializer list.
            const KBuffer::CSPtr buffer_;
            std::int64_t position_;
        };
    }
}
