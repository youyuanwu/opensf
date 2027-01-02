// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "LogicalLogOperationResults.h"
import opensf.ktl.tasks;

namespace Data
{
    namespace Log
    {
        class LogicalLogReadTask 
            : public KObject<LogicalLogReadTask>
            , public KShared<LogicalLogReadTask>
        {
            friend class KShared<LogicalLogReadTask>;
            friend void ::_delete<LogicalLogReadTask>(LogicalLogReadTask*);
            LogicalLogReadTask(LogicalLogReadTask const&) = delete;
            LogicalLogReadTask& operator=(LogicalLogReadTask const&) = delete;
            ~LogicalLogReadTask();

        public:
            static constexpr bool KIsSharedClassImp = true;
            using SPtr = KSharedPtr<LogicalLogReadTask>;
            using CSPtr = KSharedPtr<LogicalLogReadTask const>;

            static ktl::StatusCode Create(
                /* [in] */ std::uint32_t allocationTag,
                /* [in] */ KAllocator& allocator,
                /* [in] */ KtlLogStream& underlyingStream,
                /* [out] */ LogicalLogReadTask::SPtr& readTask);

            bool IsInRange(/* [in] */ std::int64_t offset) const;

            __declspec(property(get = GetOffset)) std::int64_t Offset;
            std::int64_t GetOffset() const;

            __declspec(property(get = GetLength)) std::int32_t Length;
            std::int32_t GetLength() const;

            bool IsValid() const;

            void InvalidateRead();

            bool HandleWriteThrough(/* [in] */ std::int64_t writeOffset, /* [in] */ std::int32_t writeLength);

            void StartRead(/* [in] */ std::int64_t offset, /* [in] */ std::int32_t length);

            ktl::Awaitable<ktl::StatusCode> GetReadResults(/* [out] */ PhysicalLogStreamReadResults& results);

        private:

            ktl::Task StartReadInternal();

            LogicalLogReadTask(/* [in] */ KtlLogStream& underlyingStream);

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
