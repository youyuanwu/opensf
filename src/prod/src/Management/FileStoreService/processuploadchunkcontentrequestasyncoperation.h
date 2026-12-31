// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace FileStoreService
    {
        class RequestManager;
        class ProcessUploadChunkContentRequestAsyncOperation : public ProcessRequestAsyncOperation
        {
            DENY_COPY(ProcessUploadChunkContentRequestAsyncOperation)

        public:
            ProcessUploadChunkContentRequestAsyncOperation(
                /* [in] */ RequestManager & requestManager,
                UploadChunkContentRequest && uploadChunkContentRequest,
                Transport::IpcReceiverContextUPtr && receiverContext,
                Common::ActivityId const & activityId,
                Common::TimeSpan const & timeout,
                Common::AsyncCallback const &,
                Common::AsyncOperationSPtr const &);

            virtual ~ProcessUploadChunkContentRequestAsyncOperation();

            virtual void WriteTrace(Common::ErrorCode const &error) override;

            __declspec(property(get = get_UploadChunkContentRequest)) Management::FileStoreService::UploadChunkContentRequest const & UploadChunkContentRequest;
            inline Management::FileStoreService::UploadChunkContentRequest const & get_UploadChunkContentRequest() const { return uploadChunkContentRequest_; }

            __declspec(property(get = get_StartPosition)) std::uint64_t StartPosition;
            std::uint64_t const get_StartPosition() const { return startPosition_; }

            __declspec(property(get = get_EndPosition)) std::uint64_t EndPosition;
            std::uint64_t const get_EndPosition() const { return endPosition_; }

            __declspec(property(get = get_SessionId)) Common::Guid const & SessionId;
            Common::Guid const & get_SessionId() const { return sessionId_; }

            __declspec(property(get = get_StagingFullPath)) std::wstring const & StagingFullPath;
            std::wstring const & get_StagingFullPath() const { return stagingFullPath_; }

        protected:

            Common::AsyncOperationSPtr BeginOperation(
                Common::AsyncCallback const & callback,
                Common::AsyncOperationSPtr const & parent);

            Common::ErrorCode EndOperation(
                /* [out] */ Transport::MessageUPtr & reply,
                Common::AsyncOperationSPtr const & asyncOperation);

            Common::ErrorCode ValidateRequest();

            void OnRequestCompleted(/* [in][out] */ Common::ErrorCode & error) override;
        private:

            class UploadChunkContentAsyncOperation;
            Common::Guid sessionId_;
            std::uint64_t startPosition_;
            std::uint64_t endPosition_;
            Management::FileStoreService::UploadChunkContentRequest uploadChunkContentRequest_;
            std::wstring stagingFullPath_;
        };
    }
}
