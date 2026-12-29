// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        class MemoryLog::ReadStream
            : public KObject<ReadStream>
            , public KShared<ReadStream>
            , public Data::Log::ILogicalLogReadStream
        {
            K_FORCE_SHARED(ReadStream)
            K_SHARED_INTERFACE_IMP(KStream)
            K_SHARED_INTERFACE_IMP(ILogicalLogReadStream)
            K_SHARED_INTERFACE_IMP(IDisposable)

        public:
            static ktl::StatusCode Create(
                MemoryLog& parent,
                KAllocator& allocator,
                ReadStream::SPtr & result);

            std::int64_t GetPosition() const override
            {
                return readPosition_;
            }

            void SetPosition(std::int64_t position) override
            {
                readPosition_ = position;
            }

            std::int64_t GetLength() const override
            {
                return log_->GetLength();
            }

            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                KBuffer& Buffer,
                std::uint32_t& BytesRead,
                std::uint32_t OffsetIntoBuffer,
                std::uint32_t Count) override;

            ktl::Awaitable<ktl::StatusCode> WriteAsync(
                KBuffer const & Buffer,
                std::uint32_t OffsetIntoBuffer,
                std::uint32_t Count) override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync() override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync() override;

            void Dispose() override;

        private:
            ReadStream(MemoryLog & parent);

            MemoryLog::SPtr log_;
            std::int64_t readPosition_;
        };
    }
}
