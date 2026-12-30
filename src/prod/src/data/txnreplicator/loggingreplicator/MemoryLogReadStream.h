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
                /* [in] */ MemoryLog& parent,
                /* [in] */ KAllocator& allocator,
                /* [out] */ ReadStream::SPtr & result);

            std::int64_t GetPosition() const override
            {
                return readPosition_;
            }

            void SetPosition(/* [in] */ std::int64_t position) override
            {
                readPosition_ = position;
            }

            std::int64_t GetLength() const override
            {
                return log_->GetLength();
            }

            ktl::Awaitable<ktl::StatusCode> ReadAsync(
                /* [in] */ KBuffer& Buffer,
                /* [out] */ std::uint32_t& BytesRead,
                /* [in] */ std::uint32_t OffsetIntoBuffer,
                /* [in] */ std::uint32_t Count) override;

            ktl::Awaitable<ktl::StatusCode> WriteAsync(
                /* [in] */ KBuffer const & Buffer,
                /* [in] */ std::uint32_t OffsetIntoBuffer,
                /* [in] */ std::uint32_t Count) override;

            ktl::Awaitable<ktl::StatusCode> FlushAsync() override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync() override;

            void Dispose() override;

        private:
            ReadStream(/* [in] */ MemoryLog & parent);

            MemoryLog::SPtr log_;
            std::int64_t readPosition_;
        };
    }
}
