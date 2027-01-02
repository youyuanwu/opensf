// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>
#include <ktl.h>
import opensf.ktl.tasks;
#include "ThreadSafeSPtrCache.h"

#define READER_WRITER_LOCK_TAG 'lwrA'

namespace Data 
{
    namespace Utilities
    {
        static const std::uint64_t ReaderWriterAsyncLockTypeName = K_MAKE_TYPE_TAG('  re', 'lwrA');

        class ReaderWriterAsyncLock : public KShared<ReaderWriterAsyncLock>, KObject<ReaderWriterAsyncLock>
        {
            K_FORCE_SHARED(ReaderWriterAsyncLock)

        public:
            typedef KDelegate<void()> SignalOwnersTestFunctionType;

            static ktl::StatusCode
                Create(
                    /* [in] */ KAllocator& Allocator,
                    /* [in] */ std::uint32_t Tag,
                    /* [out] */ ReaderWriterAsyncLock::SPtr& Result);

            // For testing purposes only!
            static ktl::StatusCode
                Create(
                    /* [in] */ SignalOwnersTestFunctionType TestSignalOwnersAction,
                    /* [in] */ KAllocator& Allocator,
                    /* [in] */ std::uint32_t Tag,
                    /* [out] */ ReaderWriterAsyncLock::SPtr& Result);

            __declspec(property(get = get_IsClosed)) bool IsClosed;
            bool get_IsClosed() const
            {
                return isClosed_;
            }

            __declspec(property(get = get_IsActiveWriter)) bool IsActiveWriter;
            bool get_IsActiveWriter() const 
            {
                return activeWriterAcs_.Get() != nullptr;
            }

            __declspec(property(get = get_ActiveReaderCount)) int ActiveReaderCount;
            int get_ActiveReaderCount() const
            {
                return activeReaderCount_;
            }

            __declspec(property(get = get_WaitingReaderCount)) int WaitingReaderCount;
            int get_WaitingReaderCount() const
            {
                return waitingReaderCount_;
            }

            __declspec(property(get = get_WaitingWriterCount)) int WaitingWriterCount;
            int get_WaitingWriterCount() const
            {
                int count = waitingWritersList_.Count();
                return count;
            }

            void Close();
            ktl::Awaitable<bool> WaitForLock(
                /* [in] */ ktl::AwaitableCompletionSource<bool> & waitingCompletionSource,
                /* [in] */ bool writer,
                /* [in] */ int timeoutInMilliSeconds); //TODO: Make this private
            ktl::Awaitable<bool> ReaderWriterAsyncLock::AcquireReadLockAsync(/* [in] */ int timeoutInMilliSeconds);
            ktl::Awaitable<bool> ReaderWriterAsyncLock::AcquireWriteLockAsync(/* [in] */ int timeoutInMilliSeconds);
            void ReleaseReadLock();
            void ReleaseWriteLock();

        private:
            ReaderWriterAsyncLock(/* [in] */ SignalOwnersTestFunctionType TestSignalOwnersAction);

            int ReaderWriterAsyncLock::GetIndex(/* [in] */ KSharedPtr<ktl::AwaitableCompletionSource<bool>> waitingTcs);

            KArray<KSharedPtr<ktl::AwaitableCompletionSource<bool>>> waitingWritersList_;
            KSharedPtr<ktl::AwaitableCompletionSource<bool>> lastSignaledReaderAcs_ = nullptr;
            ThreadSafeSPtrCache<ktl::AwaitableCompletionSource<bool>> waitingReadersAcs_ = { nullptr };
            ThreadSafeSPtrCache<ktl::AwaitableCompletionSource<bool>> activeWriterAcs_ = { nullptr };

            int waitingReaderCount_ = 0;
            int activeReaderCount_ = 0;
            bool isClosed_ = false;
            std::mutex readerWriterLock_;

            SignalOwnersTestFunctionType signalOwnersTestAction_;
            void SignalCompletionSource(/* [in] */ ktl::AwaitableCompletionSource<bool> & tcs);
        };
    }
}
