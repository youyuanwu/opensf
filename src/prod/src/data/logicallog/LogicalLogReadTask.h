// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "LogicalLogOperationResults.h"
#include <KTpl.h>

namespace Data
{
    namespace Log
    {
        class LogicalLogReadTask 
            : public KObject<LogicalLogReadTask>
            , public KShared<LogicalLogReadTask>
        {
            K_FORCE_SHARED(LogicalLogReadTask)

        public:

            static ktl::StatusCode Create(
                std::uint32_t allocationTag,
                KAllocator& allocator,
                KtlLogStream& underlyingStream,
                LogicalLogReadTask::SPtr& readTask);

            bool IsInRange(std::int64_t offset) const;

            __declspec(property(get = GetOffset)) std::int64_t Offset;
            std::int64_t GetOffset() const;

            __declspec(property(get = GetLength)) std::int32_t Length;
            std::int32_t GetLength() const;

            bool IsValid() const;

            void InvalidateRead();

            bool HandleWriteThrough(std::int64_t writeOffset, std::int32_t writeLength);

            void StartRead(std::int64_t offset, std::int32_t length);

            ktl::Awaitable<ktl::StatusCode> GetReadResults(PhysicalLogStreamReadResults& results);

        private:

            ktl::Task StartReadInternal();

            LogicalLogReadTask(KtlLogStream& underlyingStream);

            KtlLogStream::SPtr const underlyingStream_;

            ktl::AwaitableCompletionSource<ktl::StatusCode>::SPtr readTcs_;

            bool isValid_;
            std::int64_t endOffset_;
            std::int64_t offset_;
            std::int32_t length_;

            PhysicalLogStreamReadResults results_;
        };
    }
}
