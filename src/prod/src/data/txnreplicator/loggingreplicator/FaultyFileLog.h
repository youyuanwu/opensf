// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#pragma once

namespace Data
{
    namespace LoggingReplicator
    {
        // Test wrapper around FileLog
        // Used to override ILogicalLog APIs during testing (ex. PhysicalLogWriter.Test.cpp)
        // Included in the product solution file for use in FabricTest
        //
        // On Windows, this uses the Win32 based file APIs
        // On linux, we use the ktl based sparse log
        class FaultyFileLog
#ifdef PLATFORM_UNIX
            : public Log::FileLogicalLog
#else
            : public FileLog
#endif
        {
            K_FORCE_SHARED(FaultyFileLog);

        public:
            static ktl::StatusCode Create(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ KAllocator& allocator,
                /* [out] */ FaultyFileLog::SPtr& fileLogicalLog);

            //
            // Milliseconds to delay when appending to appending to the logical log
            //
            __declspec(property(get = get_AppendAsyncDelay, put = set_AppendAsyncDelay)) std::uint32_t AppendAsyncDelayInMs;
            std::uint32_t get_AppendAsyncDelay() const
            {
                return appendAsyncDelayInMs_;
            };
            void set_AppendAsyncDelay(std::uint32_t value)
            {
                appendAsyncDelayInMs_ = value;
            }

            //
            // Milliseconds to delay when flushing with a marker
            //
            __declspec(property(get = get_FlushWithMarkerAsyncDelay, put = set_FlushWithMarkerAsyncDelay)) std::uint32_t FlushWithMarkerAsyncDelayInMs;
            std::uint32_t get_FlushWithMarkerAsyncDelay() const
            {
                return flushWithMarkerAsyncDelayInMs_;
            };
            void set_FlushWithMarkerAsyncDelay(std::uint32_t value)
            {
                flushWithMarkerAsyncDelayInMs_ = value;
            }

            //
            // Determines if an exception status code should be returned in AppendAsync.
            // The exception type can be set through the ReturnedExceptionStatusCode property
            //
            __declspec(property(get = get_ThrowExceptionInAppendAsync, put = set_ThrowExceptionInAppendAsync)) bool ThrowExceptionInAppendAsync;
            bool get_ThrowExceptionInAppendAsync() const
            {
                return throwExceptionInAppendAsync_;
            };
            void set_ThrowExceptionInAppendAsync(bool value)
            {
                throwExceptionInAppendAsync_ = value;
            }

            //
            // Determines if an exception status code should be returned in FlushWithMarkerAsync.
            // The exception type can be set through the ReturnedExceptionStatusCode property
            //
            __declspec(property(get = get_InvalidFlushWithMarkerAsync, put = set_InvalidFlushWithMarkerAsync)) bool ThrowExceptionInFlushWithMarkerAsync;
            bool get_InvalidFlushWithMarkerAsync() const
            {
                return throwExceptionInFlushWithMarkerAsync_;
            };
            void set_InvalidFlushWithMarkerAsync(bool value)
            {
                throwExceptionInFlushWithMarkerAsync_ = value;
            }

            //
            // The exception status code to return from ILogicalLog APIs
            //
            __declspec(property(get = get_ExceptionStatusCode, put = set_ExceptionStatusCode)) ktl::StatusCode ReturnedExceptionStatusCode;
            ktl::StatusCode get_ExceptionStatusCode() const
            {
                return testExceptionStatusCode_;
            };
            void set_ExceptionStatusCode(ktl::StatusCode value)
            {
                testExceptionStatusCode_ = value;
            }

            ktl::Awaitable<ktl::StatusCode> AppendAsync(
                /* [in] */ KBuffer const& buffer,
                /* [in] */ std::int32_t offsetIntoBuffer,
                /* [in] */ std::uint32_t count,
                /* [in] */ ktl::CancellationToken const& cancellationToken
            ) override;

            ktl::Awaitable<ktl::StatusCode> FlushWithMarkerAsync(/* [in] */ ktl::CancellationToken const& cancellationToken) override;

            ktl::Awaitable<ktl::StatusCode> CloseAsync(/* [in] */ ktl::CancellationToken const & cancellationToken = ktl::CancellationToken::None) override
            {
                co_return co_await __super::CloseAsync(cancellationToken);
            }
        protected:

            FaultyFileLog(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId);

            std::uint32_t appendAsyncDelayInMs_;
            std::uint32_t flushWithMarkerAsyncDelayInMs_;
            bool throwExceptionInAppendAsync_;
            bool throwExceptionInFlushWithMarkerAsync_;
            ktl::StatusCode testExceptionStatusCode_;
        };
    }
};
