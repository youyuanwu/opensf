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
                /* [in] */ KBuffer const & buffer,
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result) noexcept;

        public: // KStream APIS.
            ktl::Awaitable<ktl::StatusCode> CloseAsync() override;

            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                /* [in] */ KBuffer & Buffer,
                /* [out] */ std::uint32_t& BytesRead,
                /* [in] */ std::uint32_t OffsetIntoBuffer = 0,
                /* [in] */ std::uint32_t Count = 0) override;

            ktl::Awaitable<ktl::StatusCode> WriteAsync(
                /* [in] */ KBuffer const & Buffer,
                /* [in] */ std::uint32_t OffsetIntoBuffer = 0,
                /* [in] */ std::uint32_t Count = 0) override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync() override;

            std::int64_t GetPosition() const override;

            void SetPosition(/* [in] */ std::int64_t Position) override;

            std::int64_t GetLength() const override;

        private:
            NOFAIL MemoryStream(/* [in] */ KBuffer const & buffer) noexcept;

        private: // Initialize in the initializer list.
            const KBuffer::CSPtr buffer_;
            std::int64_t position_;
        };
    }
}
